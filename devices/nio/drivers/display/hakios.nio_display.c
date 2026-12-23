/*
 * MOTO Edge S (nio / XT2125-4) inherited framebuffer and backlight brightness.
 *
 * The bootloader's GOP leaves a 1080x2520 framebuffer at 0x9c000000 (36.5 MB,
 * cont_splash_region in the phone's device tree). This driver does not touch
 * the DSI video-mode panel or its DSC setup; it only provides the brightness
 * sysctl that CoreBrightness/backboardd uses, through the PM8150L WLED5 block.
 *
 * Hardware contract (from the phone's /proc/device-tree, saved in
 * E:/nio-unixnu-port/out/android-evidence/dts/key-nodes.txt):
 *   /soc/qcom,spmi@c440000/qcom,pm8150l@5/qcom,wled@d800
 *     compatible        "qcom,pm8150l-spmi-wled"  (WLED5)
 *     label             "backlight"
 *     reg               <0xd8 0x01 0xd9 0x01>  (ctrl base 0xd8, sink base 0xd9)
 *     qcom,cabc-sel     <1>  (CABC 1 -> 12-bit brightness, max 0x0fff)
 *     mmi,low-bl-threshold 200, mmi,low-bl-remap-percent 80
 *
 * WLED5 sink registers (Linux drivers/video/backlight/qcom-wled.c, WLED5 patch):
 *   0x53 MOD_A_BRIGHTNESS_LSB, 0x54 MOD_A_BRIGHTNESS_MSB (12-bit: LSB + 4 bits)
 *   0x65 MOD_SYNC_BIT (bit 0 = MOD_A): write 1 then 0 to latch
 * The panel is already powered and configured by the firmware: this driver
 * only writes the brightness pair and the sync toggle under hakios_spmi_lock().
 *
 * Interface: kern.hakios.brightness, 0..1000 permille, same as thyme's
 * devices/thyme/drivers/display/hakios.thyme_display.c.
 *
 * Status: written, not yet run on hardware.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <kern/clock.h>
#include <libkern/libkern.h>
#include <mach/mach_time.h>
#include <pexpert/device_tree.h>
#include <pexpert/pexpert.h>
#include <sys/sysctl.h>

extern void hakios_tl(const char *, ...) __printflike(1, 2);
#define printf hakios_tl
extern vm_offset_t ml_io_map(vm_offset_t, vm_size_t);
extern void hakios_spmi_lock(void);
extern void hakios_spmi_unlock(void);

#define NIO_ARB_CNFG_PA       0x0c40a000UL
#define NIO_ARB_OBSERVER_PA   0x0e600000UL
#define ARB_CHANNEL(n)        (0x900u + 4u * (n))
#define ARB_OWNER(n)          (0x700u + 4u * (n))
#define ARB_MAX_CHANNELS      512u
#define ARB_SYSTEM            0u
#define ARB_OBSERVER          0x00u
#define OBSERVER_COMMAND      0x00u
#define OBSERVER_STATUS       0x08u
#define OBSERVER_WDATA0       0x10u
#define OBSERVER_DATA0        0x18u
#define STATUS_DONE           0x1u
#define STATUS_DENIED         0x4u
#define STATUS_FAILURE        0x2u
#define STATUS_DROPPED        0x8u
#define COMMAND_READ          (1u << 27)
#define SPMI_TIMEOUT_US       2000u

#define WLED_CTRL_PPID        0x0d8u   /* PM8150L SID 5 + 0xd8 */
#define WLED_SINK_PPID        0x0d9u   /* PM8150L SID 5 + 0xd9 */
#define WLED_SID              0x5u
#define WLED5_MOD_A_BRT_LSB   0x53u
#define WLED5_MOD_A_BRT_MSB   0x54u
#define WLED5_MOD_SYNC_BIT    0x65u
#define WLED5_SYNC_MOD_A      0x01u
#define WLED5_BRIGHT_MAX_12B  0x0fffu
#define WLED5_LOW_LIMIT       4u       /* 0.1% of 0x0fff */

static vm_offset_t arb_cnfg, arb_observer;
static uint32_t sink_channel = 0xffffffffu;
static int brightness_permille = 500;

SYSCTL_DECL(_kern_hakios);

static uint32_t
rd(vm_offset_t address)
{
	uint32_t v = *(volatile uint32_t *)address;
	__asm__ volatile("dmb oshld" ::: "memory");
	return v;
}

static void
wr(vm_offset_t address, uint32_t value)
{
	*(volatile uint32_t *)address = value;
	__asm__ volatile("dsb osh" ::: "memory");
}

static uint32_t
find_channel(uint16_t ppid)
{
	uint16_t want = (uint16_t)((WLED_SID << 8) | ppid);
	for (uint32_t n = 0; n < ARB_MAX_CHANNELS; n++) {
		uint32_t map = rd(arb_cnfg + ARB_CHANNEL(n));
		if (map != 0 && ((map >> 8) & 0xfffu) == want)
			return n;
	}
	return 0xffffffffu;
}

/* One SPMI transfer of 1..4 bytes through EE 0's observer window. */
static const char *
spmi_xfer(uint32_t channel, uint8_t reg, const uint8_t *out, uint8_t *in, uint32_t count)
{
	if (count == 0 || count > 4)
		return "bad count";
	vm_offset_t ch = arb_observer + 0x10000u * ARB_SYSTEM + 0x80u * channel;
	uint32_t data = 0, status;

	if (out) {
		for (uint32_t i = 0; i < count; i++)
			data |= (uint32_t)out[i] << (8 * i);
	}
	uint64_t start = mach_absolute_time(), now, interval;
	nanoseconds_to_absolutetime(SPMI_TIMEOUT_US * (uint64_t)NSEC_PER_USEC, &interval);
	hakios_spmi_lock();
	__asm__ volatile("dmb oshst" ::: "memory");
	if (out)
		wr(ch + OBSERVER_WDATA0, data);
	wr(ch + OBSERVER_COMMAND,
	    (in ? COMMAND_READ : 0u) | ((uint32_t)reg << 4) | (count - 1u));
	do {
		status = rd(ch + OBSERVER_STATUS);
		now = mach_absolute_time();
	} while (!(status & STATUS_DONE) && now - start < interval);
	if (in) {
		data = rd(ch + OBSERVER_DATA0);
		for (uint32_t i = 0; i < count; i++)
			in[i] = (uint8_t)(data >> (8 * i));
	}
	hakios_spmi_unlock();
	if (!(status & STATUS_DONE))
		return "no answer";
	if (status & STATUS_DENIED)
		return "denied";
	if (status & STATUS_FAILURE)
		return "failed";
	if (status & STATUS_DROPPED)
		return "dropped";
	return NULL;
}

static void
apply_brightness(int permille)
{
	if (sink_channel == 0xffffffffu)
		return;
	uint32_t level = (uint32_t)(permille * (int)WLED5_BRIGHT_MAX_12B + 500) / 1000u;
	if (level > WLED5_BRIGHT_MAX_12B)
		level = WLED5_BRIGHT_MAX_12B;
	if (level > 0 && level < WLED5_LOW_LIMIT)
		level = WLED5_LOW_LIMIT;

	uint8_t pair[2] = { (uint8_t)(level & 0xffu), (uint8_t)((level >> 8) & 0x0fu) };
	const char *err = spmi_xfer(sink_channel, WLED5_MOD_A_BRT_LSB, pair, NULL, 2);
	if (err) {
		printf("nio_display: WLED5 brightness write failed (%s)\n", err);
		return;
	}
	uint8_t sync_set = WLED5_SYNC_MOD_A, sync_clr = 0;
	(void)spmi_xfer(sink_channel, WLED5_MOD_SYNC_BIT, &sync_set, NULL, 1);
	(void)spmi_xfer(sink_channel, WLED5_MOD_SYNC_BIT, &sync_clr, NULL, 1);
	printf("nio_display: WLED5 brightness %d permille -> 0x%03x\n", permille, level);
}

static int
sysctl_brightness(__unused struct sysctl_oid *oidp, __unused void *arg1, __unused int arg2,
    struct sysctl_req *req)
{
	int value = brightness_permille, error;

	error = sysctl_io_number(req, value, sizeof(value), &value, NULL);
	if (error != 0 || req->newptr == 0)
		return error;
	if (value < 0)
		value = 0;
	if (value > 1000)
		value = 1000;
	brightness_permille = value;
	apply_brightness(value);
	return 0;
}

SYSCTL_PROC(_kern_hakios, OID_AUTO, brightness,
    CTLTYPE_INT | CTLFLAG_RW | CTLFLAG_ANYBODY | CTLFLAG_LOCKED, NULL, 0,
    sysctl_brightness, "I", "display brightness in permille (0..1000)");

void
hakios_nio_brightness_init(void)
{
	DTEntry chosen;
	const void *board;
	unsigned size;
	uint32_t ctrl_channel;
	uint8_t lsb = 0, msb = 0;

	if (sink_channel != 0xffffffffu)
		return;
	if (SecureDTLookupEntry(NULL, "/chosen", &chosen) != kSuccess ||
	    SecureDTGetProperty(chosen, "hakios-board", &board, &size) != kSuccess ||
	    size != 4 || memcmp(board, "nio", 3) != 0) {
		printf("nio_display: brightness board mismatch\n");
		return;
	}
	arb_cnfg = ml_io_map(NIO_ARB_CNFG_PA, 0x1000);
	arb_observer = ml_io_map(NIO_ARB_OBSERVER_PA, 0x10000);
	if (!arb_cnfg || !arb_observer) {
		printf("nio_display: PMIC arbiter map failed\n");
		return;
	}
	ctrl_channel = find_channel(WLED_CTRL_PPID);
	sink_channel = find_channel(WLED_SINK_PPID);
	if (ctrl_channel == 0xffffffffu || sink_channel == 0xffffffffu) {
		printf("nio_display: PM8150L WLED5 not in arbiter (ctrl=%u sink=%u)\n",
		       ctrl_channel, sink_channel);
		sink_channel = 0xffffffffu;
		return;
	}
	const char *err = spmi_xfer(sink_channel, WLED5_MOD_A_BRT_LSB, NULL, &lsb, 1);
	if (!err)
		err = spmi_xfer(sink_channel, WLED5_MOD_A_BRT_MSB, NULL, &msb, 1);
	if (err) {
		printf("nio_display: WLED5 brightness read failed (%s)\n", err);
		return;
	}
	printf("nio_display: WLED5 ready (ctrl=%u sink=%u, initial=%#03x)\n",
	       ctrl_channel, sink_channel, ((uint32_t)msb << 8) | lsb);
	apply_brightness(brightness_permille);
}

/* Video-mode GOP framebuffer inherited from the bootloader: no command-mode
 * TE synchronization. These are the weak hooks MiniIOMobileFramebuffer calls
 * (see xnu/files/iokit/Kernel/MiniIOMobileFramebuffer.cpp); NIO's Tianma LCD
 * is DSI video-mode, so reporting no TE scan leaves the framebuffer pacing at
 * the safe 60 Hz default rather than guessing register values. */
struct hakios_display_scan {
	int ok;
	uint32_t lines;
	uint32_t shown;
	uint32_t millihz;
	uint64_t line_ns, frame_ns;
};

int hakios_panel_refresh_hz = 60;

int
hakios_display_command_mode(void)
{
	return 0;
}

const struct hakios_display_scan *
hakios_display_scan(void)
{
	return NULL;
}

uint64_t
hakios_display_next_frame_ns(void)
{
	return 0;
}

int
hakios_display_wait_copy(uint64_t copy_ns, uint64_t limit_ns)
{
	(void)copy_ns;
	(void)limit_ns;
	return 0;
}
