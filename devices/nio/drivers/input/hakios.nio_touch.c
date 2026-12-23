/*
 * MOTO Edge S (nio / XT2125-4) Novatek NT36672C touch controller over SPI.
 *
 * Hardware contract, all taken from the physical phone's vendor_boot + dtbo
 * device tree and Motorola's nova_0flash_mmi/nt36xxx.c (see
 * E:/nio-unixnu-port/nio-config/TOUCH-NOVATEK.md and DT-CONSTANTS.md):
 *   controller   qupv3_se13 Geni SPI @0xa94000, spi0.0, 9.6 MHz, MODE_0, 8-bit
 *   reset        TLMM GPIO 50 (active low, held low during eng-reset)
 *   irq          TLMM GPIO 24, rising/falling edge (0x2001), threaded/oneshot
 *   resolution   X 0..1080, Y 0..2520, 10 fingers, pressure 0..1000
 *   swrst        0x3F0FE  (0x69 = bootloader reset, 0x55 = MCU reset, 0xAA = idle)
 *   fast read    0x3F310
 *   chip id      page 0x3F004, bytes [0x0C, .., .., 0x72, 0x66, 0x03]
 *   event page   0x22D00 (NT36675_memory_map), 66 data bytes per report
 *
 * Only with boot-arg touchscreen=1. The protocol layer here is complete; the
 * transport hakios_nio_spi_transfer() is provided by hakios.nio_spi.c, which
 * drives the SE13 lines as TLMM GPIOs (MODE_0 bit-bang). Both TLMM base windows
 * are probed with the chip-ID handshake before the event page is enabled.
 * Nothing guesses a register value: a failed step logs its name and stops.
 *
 * Status: written, not yet run on hardware.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <kern/clock.h>
#include <kern/sched_prim.h>
#include <kern/thread.h>
#include <pexpert/device_tree.h>
#include <pexpert/pexpert.h>
#include <sys/hakios.input.h>

extern void hakios_tl(const char *, ...) __printflike(1, 2);
#define printf hakios_tl

static int nvt_wait_chan;
static void
nvt_wait_ms(unsigned ms)
{
	uint64_t deadline;
	clock_interval_to_deadline(ms, NSEC_PER_MSEC, &deadline);
	(void)assert_wait_deadline(&nvt_wait_chan, THREAD_UNINT, deadline);
	thread_block(THREAD_CONTINUE_NULL);
}

#define NIO_SPI_PHYS        0x000a94000ULL
#define NIO_TOUCH_GPIO_RST  50u
#define NIO_TOUCH_GPIO_IRQ  24u
#define NIO_TOUCH_MAX_X     1080u
#define NIO_TOUCH_MAX_Y     2520u
#define NIO_TOUCH_MAX       10u
#define NIO_POINT_DATA_LEN  65u
#define NIO_SPI_PAGE_SIZE   128u

#define NVT_SPI_WRITE(a)    ((uint8_t)((a) | 0x80u))
#define NVT_SPI_READ(a)     ((uint8_t)((a) & 0x7fu))
#define NVT_DUMMY_BYTES     1u

#define NVT_SWRST_ADDR      0x3F0FEu
#define NVT_FAST_RD_ADDR    0x3F310u
#define NVT_CHIP_ID_ADDR    0x3F004u
#define NVT_EVENT_BUF_ADDR  0x22D00u
#define NVT_ENG_RST_ADDR    0x7FFF80u
#define NVT_SET_PAGE_CMD    0xFFu

#define NVT_RST_BOOTLOADER  0x69u
#define NVT_RST_MCU         0x55u
#define NVT_RST_IDLE        0xAAu
#define NVT_ENG_RST_VALUE   0x5Au

/* Transport provided by hakios.nio_spi.c (compiled in the same NIO_TOUCH block). */
extern int hakios_nio_tlmm_set_base(uint64_t base);
extern int hakios_nio_spi_transfer(uint64_t controller_phys, const uint8_t *tx,
                                   uint8_t *rx, size_t len);
extern void hakios_nio_touch_reset(void);
extern void hakios_nio_touch_irq_enable(unsigned gpio);

struct nio_nvt_state {
	bool enabled;
	bool id_ok;
	uint32_t page;
	uint8_t report[NIO_POINT_DATA_LEN + 2];
	bool active[NIO_TOUCH_MAX];
	uint32_t last_x[NIO_TOUCH_MAX], last_y[NIO_TOUCH_MAX];
};

static struct nio_nvt_state nvt;

static int
nvt_spi(const uint8_t *tx, uint8_t *rx, size_t len)
{
	if (len == 0 || len > 256)
		return -1;
	return hakios_nio_spi_transfer(NIO_SPI_PHYS, tx, rx, len);
}

static int
nvt_set_page(uint32_t addr)
{
	uint8_t tx[3] = { NVT_SET_PAGE_CMD, (uint8_t)((addr >> 15) & 0xFFu),
	                  (uint8_t)((addr >> 7) & 0xFFu) };
	uint8_t rx[3];
	int rc = nvt_spi(tx, rx, sizeof(tx));
	if (rc)
		printf("nio_touch: set_page failed at %#x (rc=%d)\n", addr, rc);
	else
		nvt.page = addr & ~((uint32_t)(NIO_SPI_PAGE_SIZE - 1u));
	return rc;
}

static int
nvt_ensure_page(uint32_t addr)
{
	uint32_t page = addr & ~((uint32_t)(NIO_SPI_PAGE_SIZE - 1u));
	if (nvt.page == page)
		return 0;
	return nvt_set_page(addr);
}

/* Read N data bytes from addr: total wire length is N + DUMMY_BYTES + 1,
 * data starts at RX[2].TX is [addr & 0x7F, 0, ...]. */
static int
nvt_read(uint32_t addr, uint8_t *out, size_t len)
{
	uint8_t tx[260], rx[260];
	if (len == 0 || len + NVT_DUMMY_BYTES + 1u > sizeof(tx))
		return -1;
	if (nvt_ensure_page(addr))
		return -1;
	memset(tx, 0, len + NVT_DUMMY_BYTES + 1u);
	tx[0] = NVT_SPI_READ(addr);
	if (nvt_spi(tx, rx, len + NVT_DUMMY_BYTES + 1u))
		return -1;
	memcpy(out, rx + 1u + NVT_DUMMY_BYTES, len);
	return 0;
}

/* Write one byte to addr: [ (addr & 0x7F) | 0x80, data ]. */
static int
nvt_write(uint32_t addr, uint8_t value)
{
	uint8_t tx[2] = { NVT_SPI_WRITE(addr), value };
	uint8_t rx[2];
	if (nvt_ensure_page(addr))
		return -1;
	return nvt_spi(tx, rx, sizeof(tx));
}

static int
nvt_bootloader_reset(void)
{
	if (nvt_write(NVT_SWRST_ADDR, NVT_RST_BOOTLOADER)) {
		printf("nio_touch: bootloader reset write failed\n");
		return -1;
	}
	/* 5 ms settle; caller runs this before any ID read. */
	nvt_wait_ms(5);
	uint8_t zero = 0;
	if (nvt_write(NVT_FAST_RD_ADDR, zero)) {
		printf("nio_touch: fast-read disable failed\n");
		return -1;
	}
	return 0;
}

static bool
nvt_chip_id_match(const uint8_t *b)
{
	/* trim_id "NT36672C": mask {1,0,0,1,1,1} over b[1..6]. */
	return b[1] == 0x0Cu && b[4] == 0x72u && b[5] == 0x66u && b[6] == 0x03u;
}

static int
nvt_handshake(void)
{
	/* Release reset with the 5 ms low / 100 ms firmware-boot timing used by
	 * NioTouchDxe.c, then use the vendor bootloader-reset + trim-ID sequence. */
	hakios_nio_touch_reset();
	nvt.page = 0;

	for (unsigned attempt = 0; attempt < 5; attempt++) {
		uint8_t id[7];
		if (nvt_bootloader_reset())
			continue;
		if (nvt_set_page(NVT_CHIP_ID_ADDR))
			continue;
		memset(id, 0, sizeof(id));
		if (nvt_read(NVT_CHIP_ID_ADDR, id + 1, 6) == 0 && nvt_chip_id_match(id)) {
			printf("nio_touch: NT36672C ID ok (%02x %02x %02x %02x %02x %02x)\n",
			       id[1], id[2], id[3], id[4], id[5], id[6]);
			return 0;
		}
		printf("nio_touch: ID attempt %u mismatch (%02x %02x %02x %02x %02x %02x)\n",
		       attempt + 1, id[1], id[2], id[3], id[4], id[5], id[6]);
	}
	printf("nio_touch: chip ID handshake failed; stopping\n");
	return -1;
}

static void
nvt_publish(const uint8_t *p)
{
	bool seen[NIO_TOUCH_MAX];
	memset(seen, 0, sizeof(seen));

	for (unsigned i = 0; i < NIO_TOUCH_MAX; i++) {
		size_t pos = 1u + 6u * i;
		if (pos + 6u > NIO_POINT_DATA_LEN + 1u)
			break;
		uint32_t id = p[pos] >> 3;
		uint32_t state = p[pos] & 0x07u;
		if (id == 0 || id > NIO_TOUCH_MAX || (state != 0x01u && state != 0x02u))
			continue;
		unsigned idx = id - 1u;
		uint32_t x = ((uint32_t)p[pos + 1] << 4) | (p[pos + 3] >> 4);
		uint32_t y = ((uint32_t)p[pos + 2] << 4) | (p[pos + 3] & 0x0Fu);
		uint32_t pressure = p[pos + 5];
		if (i < 2)
			pressure += (uint32_t)p[i + 63u] << 8;
		if (pressure == 0)
			pressure = 1;
		if (pressure > 1000)
			pressure = 1000;
		if (x > NIO_TOUCH_MAX_X || y > NIO_TOUCH_MAX_Y) {
			printf("nio_touch: out-of-range point %u (%u,%u)\n", id, x, y);
			continue;
		}
		seen[idx] = true;
		uint32_t hx = x * 65535u / NIO_TOUCH_MAX_X;
		uint32_t hy = y * 65535u / NIO_TOUCH_MAX_Y;
		hakios_touch_post(nvt.active[idx] ? HAKIOS_TOUCH_MOVE : HAKIOS_TOUCH_DOWN,
		                  idx, hx, hy);
		nvt.active[idx] = true;
		nvt.last_x[idx] = hx;
		nvt.last_y[idx] = hy;
		(void)pressure;
	}
	for (unsigned idx = 0; idx < NIO_TOUCH_MAX; idx++) {
		if (nvt.active[idx] && !seen[idx]) {
			hakios_touch_post(HAKIOS_TOUCH_UP, idx,
			                  nvt.last_x[idx], nvt.last_y[idx]);
			nvt.active[idx] = false;
		}
	}
}

/* Threaded/oneshot IRQ handler on TLMM GPIO 24: page must already be EVENT_BUF_ADDR. */
void
hakios_nio_touch_irq(void)
{
	if (!nvt.enabled || !nvt.id_ok)
		return;
	if (nvt.page != (NVT_EVENT_BUF_ADDR & ~((uint32_t)(NIO_SPI_PAGE_SIZE - 1u)))) {
		printf("nio_touch: event page lost; dropping report\n");
		return;
	}
	uint8_t tx[NIO_POINT_DATA_LEN + 3u], rx[NIO_POINT_DATA_LEN + 3u];
	memset(tx, 0, sizeof(tx));
	tx[0] = 0x00u; /* offset 0 of the event page */
	if (nvt_spi(tx, rx, sizeof(tx))) {
		printf("nio_touch: event report SPI read failed\n");
		return;
	}
	nvt_publish(rx + 2u);
}

static void
nio_touch_thread(void *arg, wait_result_t result)
{
	(void)arg; (void)result;
	static const uint64_t tlmm_bases[2] = { 0x0f100000ULL, 0x0f500000ULL };
	bool handshake_ok = false;

	memset(&nvt, 0, sizeof(nvt));
	nvt.enabled = true;

	for (unsigned try = 0; try < 2 && !handshake_ok; try++) {
		if (hakios_nio_tlmm_set_base(tlmm_bases[try]))
			continue;
		printf("nio_touch: probing TLMM base %#llx\n", tlmm_bases[try]);
		handshake_ok = (nvt_handshake() == 0);
	}
	if (!handshake_ok) {
		printf("nio_touch: chip ID handshake failed on both TLMM bases; stopping\n");
		return;
	}
	if (nvt_set_page(NVT_EVENT_BUF_ADDR)) {
		printf("nio_touch: event page setup failed\n");
		return;
	}
	nvt.id_ok = true;
	hakios_nio_touch_irq_enable(NIO_TOUCH_GPIO_IRQ);
	printf("nio_touch: ready (spi=%#llx irq=%u rst=%u page=%#x)\n",
	       NIO_SPI_PHYS, NIO_TOUCH_GPIO_IRQ, NIO_TOUCH_GPIO_RST, NVT_EVENT_BUF_ADDR);

	/* Poll the event buffer until the GPIO24 interrupt backend is wired. */
	for (;;) {
		nvt_wait_ms(10);
		hakios_nio_touch_irq();
	}
	return;
}

/* Called by the common input core (hakios.input.c) when HAKIOS_GOODIX is off
 * and HAKIOS_NIO_TOUCH is on; see drivers/core/hakios.stubs.c. */
void
hakios_goodix_init(void)
{
	uint32_t enabled = 0;
	DTEntry chosen;
	const void *board;
	unsigned size;

	if (!PE_parse_boot_argn("touchscreen", &enabled, sizeof(enabled)) || enabled != 1)
		return;
	if (SecureDTLookupEntry(NULL, "/chosen", &chosen) != kSuccess ||
	    SecureDTGetProperty(chosen, "hakios-board", &board, &size) != kSuccess ||
	    size != 4 || memcmp(board, "nio", 3)) {
		printf("nio_touch: board mismatch; staying inert\n");
		return;
	}
#ifdef HAKIOS_NIO_DISPLAY
	extern void hakios_nio_brightness_init(void);
	hakios_nio_brightness_init();
#endif
	thread_t thread;
	kern_return_t kr = kernel_thread_start(nio_touch_thread, NULL, &thread);
	if (kr == KERN_SUCCESS)
		thread_deallocate(thread);
	else
		printf("nio_touch: kernel_thread_start failed %d\n", kr);
}
