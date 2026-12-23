/*
 * MOTO Edge S (nio / XT2125-4) power and volume keys.
 *
 * Hardware contract (from the phone's dtbo fragments 56/57 and
 * E:/nio-unixnu-port/nio-config/DT-CONSTANTS.md section 9):
 *   power + volume-down  PM8150 PON, PPID 0x0008, RT_STATUS 0x0810
 *   volume-up            PM8150 GPIO6, PPID 0x00c5, RT_STATUS 0xc110 (active low)
 *   assist (optional)    TLMM NORTH GPIO14 @0x0f90e000, not posted yet
 *
 * This is the same PM8150 key topology as the HakiOS Mi 10S (thyme) reference
 * in devices/thyme/drivers/input/hakios.thyme_keys.c; the register window,
 * observer read and bit mapping are taken from that verified driver. Only the
 * button path lives here (no CDSP/QRNG/RTC/watchdog probes from thyme).
 *
 * PMIC access is read-only: the observer channel issues an extended read under
 * hakios_spmi_lock(). Only with boot-arg buttons=1, on the "nio" board.
 *
 * Status: written, not yet run on hardware.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <kern/clock.h>
#include <kern/sched_prim.h>
#include <kern/thread.h>
#include <mach/mach_time.h>
#include <pexpert/device_tree.h>
#include <pexpert/pexpert.h>
#include <sys/hakios.input.h>

extern void hakios_tl(const char *, ...) __printflike(1, 2);
#define printf hakios_tl
extern vm_offset_t ml_io_map(vm_offset_t, vm_size_t);
extern void hakios_spmi_lock(void);
extern void hakios_spmi_unlock(void);

#define NIO_ARB_CORE_PA       0x0c440000UL
#define NIO_ARB_CNFG_PA       0x0c40a000UL
#define NIO_ARB_OBSERVER_PA   0x0e600000UL
#define NIO_PON_PPID          0x0008u
#define NIO_GPIO6_PPID        0x00c5u
#define NIO_PON_RT_STATUS     0x0810u
#define NIO_GPIO_RT_STATUS    0xc110u
#define NIO_KEY_POLL_MS       20u
#define NIO_NO_APID           0xffffu

#define ARB_CHANNEL(n)        (0x900u + 4u * (n))
#define ARB_OWNER(n)          (0x700u + 4u * (n))
#define OBS_COMMAND           0x00u
#define OBS_STATUS            0x08u
#define OBS_DATA0             0x18u
#define OBS_DONE              0x1u
#define OBS_DROPPED           0x4u
#define OBS_ERRORS            0x0eu
#define OBS_READ_LONG         (1u << 27)

static vm_offset_t arb_core, arb_cnfg, arb_observer;
static uint16_t pon_apid = NIO_NO_APID, gpio_apid = NIO_NO_APID;
static int keys_wait_chan;

static uint32_t
keys_reg(vm_offset_t base, uint32_t offset)
{
	uint32_t v = *(volatile uint32_t *)(base + offset);
	__asm__ volatile("dmb oshld" ::: "memory");
	return v;
}

static void
keys_write(vm_offset_t base, uint32_t offset, uint32_t value)
{
	*(volatile uint32_t *)(base + offset) = value;
	__asm__ volatile("dsb osh" ::: "memory");
}

static uint16_t
keys_find_apid(uint16_t ppid, uint32_t channels)
{
	uint16_t found = NIO_NO_APID;

	for (uint32_t channel = 0; channel < channels; channel++) {
		uint32_t map = keys_reg(arb_core, ARB_CHANNEL(channel));
		if (map == 0 || ((map >> 8) & 0xfffu) != ppid)
			continue;
		uint32_t owner = keys_reg(arb_cnfg, ARB_OWNER(channel)) & 7u;
		if (found == NIO_NO_APID || owner == 0)
			found = (uint16_t)channel;
	}
	return found;
}

/* One byte through this EE's SPMI arbiter observer channel. */
static bool
keys_read(uint16_t apid, uint16_t address, uint8_t *value)
{
	if (apid == NIO_NO_APID)
		return false;
	uint32_t offset = 0x80u * apid; /* EE 0 observer, 0x80-byte window per APID */
	for (unsigned attempt = 0; attempt < 3; attempt++) {
		uint64_t deadline, now;
		clock_interval_to_deadline(2, NSEC_PER_MSEC, &deadline);
		hakios_spmi_lock();
		__asm__ volatile("dmb oshst" ::: "memory");
		keys_write(arb_observer, offset + OBS_COMMAND,
		    OBS_READ_LONG | ((uint32_t)(address & 0xffu) << 4));
		bool dropped = false;
		do {
			uint32_t status = keys_reg(arb_observer, offset + OBS_STATUS);
			if (status & OBS_DONE) {
				bool okay = !(status & OBS_ERRORS);
				if (okay) {
					*value = (uint8_t)keys_reg(arb_observer, offset + OBS_DATA0);
					hakios_spmi_unlock();
					return true;
				}
				dropped = (status & OBS_DROPPED) != 0;
				hakios_spmi_unlock();
				if (!dropped)
					return false;
				break;
			}
			now = mach_absolute_time();
		} while (now < deadline);
		if (!dropped) {
			hakios_spmi_unlock();
			return false;
		}
		clock_interval_to_deadline(50, NSEC_PER_USEC, &deadline);
		while (mach_absolute_time() < deadline) {
		}
	}
	return false;
}

static void
keys_post(unsigned key, bool down)
{
	static const uint32_t button[] = {
	    HAKIOS_BUTTON_LOCK, HAKIOS_BUTTON_VOLUME_UP, HAKIOS_BUTTON_VOLUME_DOWN
	};
	printf("nio_keys: %s %s\n", key == 0 ? "power" : key == 1 ? "volume-up" : "volume-down",
	       down ? "pressed" : "released");
	hakios_touch_post(down ? HAKIOS_BUTTON_DOWN : HAKIOS_BUTTON_UP, button[key], 0, 0);
}

static void
keys_wait(void)
{
	uint64_t deadline;
	clock_interval_to_deadline(NIO_KEY_POLL_MS, NSEC_PER_MSEC, &deadline);
	(void)assert_wait_deadline(&keys_wait_chan, THREAD_UNINT, deadline);
	thread_block(THREAD_CONTINUE_NULL);
}

static void
nio_keys_thread(void *arg, wait_result_t result)
{
	(void)arg; (void)result;
	int state[3] = { -1, -1, -1 };
	bool live[3] = { false, false, false };
	unsigned errors = 0;

	for (;;) {
		uint8_t pon = 0, gpio = 0;
		bool pon_ok = keys_read(pon_apid, NIO_PON_RT_STATUS, &pon);
		bool gpio_ok = keys_read(gpio_apid, NIO_GPIO_RT_STATUS, &gpio);
		/* Same bit mapping as thyme: PON.0 power, GPIO6.0 (active low) vol+, PON.1 vol-. */
		int current[3] = { !!(pon & 1u), !(gpio & 1u), !!(pon & 2u) };
		if (!pon_ok || !gpio_ok) {
			if ((errors++ % 250u) == 0)
				printf("nio_keys: PMIC read error (PON=%d GPIO6=%d)\n", pon_ok, gpio_ok);
		} else {
			errors = 0;
		}
		for (unsigned key = 0; key < 3; key++) {
			bool okay = key == 1 ? gpio_ok : pon_ok;
			if (!okay)
				continue;
			if (state[key] < 0) {
				state[key] = current[key];
				live[key] = current[key] == 0;
			} else if (!live[key]) {
				state[key] = current[key];
				if (!current[key])
					live[key] = true;
			} else if (state[key] != current[key]) {
				state[key] = current[key];
				keys_post(key, current[key] != 0);
			}
		}
		keys_wait();
	}
	return;
}

/* Called by the common input core (hakios.input.c) when HAKIOS_BUTTONS is off
 * and HAKIOS_NIO_KEYS is on; see drivers/core/hakios.stubs.c. */
void
hakios_buttons_init(void)
{
	uint32_t enabled = 0;
	DTEntry chosen;
	const void *board;
	unsigned size;

	if (!PE_parse_boot_argn("buttons", &enabled, sizeof(enabled)) || enabled != 1)
		return;
	if (SecureDTLookupEntry(NULL, "/chosen", &chosen) != kSuccess ||
	    SecureDTGetProperty(chosen, "hakios-board", &board, &size) != kSuccess ||
	    size != 4 || memcmp(board, "nio", 3)) {
		printf("nio_keys: board mismatch; staying inert\n");
		return;
	}
	arb_core = ml_io_map(NIO_ARB_CORE_PA, 0x4000);
	arb_cnfg = ml_io_map(NIO_ARB_CNFG_PA, 0x4000);
	arb_observer = ml_io_map(NIO_ARB_OBSERVER_PA, 0x100000);
	if (!arb_core || !arb_cnfg || !arb_observer) {
		printf("nio_keys: PMIC arbiter map failed\n");
		return;
	}
	pon_apid = keys_find_apid(NIO_PON_PPID, 128);
	gpio_apid = keys_find_apid(NIO_GPIO6_PPID, 128);
	if (pon_apid == NIO_NO_APID || gpio_apid == NIO_NO_APID) {
		printf("nio_keys: APID not found (PON=%u GPIO6=%u)\n", pon_apid, gpio_apid);
		return;
	}
	printf("nio_keys: ready (PON apid=%u GPIO6 apid=%u)\n", pon_apid, gpio_apid);
	thread_t thread;
	kern_return_t kr = kernel_thread_start(nio_keys_thread, NULL, &thread);
	if (kr == KERN_SUCCESS)
		thread_deallocate(thread);
	else
		printf("nio_keys: kernel_thread_start failed %d\n", kr);
}
