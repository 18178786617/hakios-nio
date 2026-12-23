/*
 * MOTO Edge S (nio / XT2125-4) SPI transport for the Novatek NT36672C touch
 * controller, implemented as TLMM GPIO bit-banging of the qupv3_se13 lines.
 *
 * Hardware contract, all taken from the phone's device tree, Motorola's
 * pinctrl-sm8250, nova_0flash_mmi/nt36xxx.c and the already-written UEFI
 * NioTouchDxe.c (E:/nio-unixnu-port/nioPkg/Driver/NioTouch/NioTouchDxe.c):
 *   controller   /soc/spi@a94000, qcom,geni-spi, GCC_QUPV3_WRAP1_S5_CLK
 *   bus lines    SE13 GPIO36 MISO / GPIO37 MOSI / GPIO38 CLK / GPIO39 CS
 *   reset        TLMM GPIO 50 (active low)
 *   irq          TLMM GPIO 24 (asserted low while a report is pending)
 *   mode         SPI MODE_0, 8 bit, MSB first; ~1 MHz bit-bang (part ceiling 9.6 MHz)
 *
 * Why bit-bang: the UEFI firmware has no GENI clock driver on this board, so
 * NioTouchDxe.c drives the four SE13 pads as plain GPIO and speaks the Novatek
 * framing directly. Doing the same in XNU keeps the transport identical to the
 * pin level that has already been brought up, with no SMMU/clock/GPI DMA setup.
 *
 * TLMM pin arithmetic on kona has two candidate windows (linear 0x0f100000 +
 * 0x1000*pin from upstream pinctrl-sm8250, or tile SOUTH 0x0f500000 +
 * 0x1000*pin from the earlier bring-up note). The caller probes both with
 * hakios_nio_tlmm_set_base() and keeps the one whose chip-ID handshake succeeds.
 *
 * Only with boot-arg touchscreen=1 (gated by the touch protocol driver).
 * Status: written, not yet run on hardware.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <kern/clock.h>
#include <kern/sched_prim.h>
#include <kern/thread.h>
#include <pexpert/pexpert.h>

extern void hakios_tl(const char *, ...) __printflike(1, 2);
#define printf hakios_tl

#define NIO_TLMM_LINEAR_BASE  0x0f100000ULL
#define NIO_TLMM_TILE_BASE    0x0f500000ULL
#define NIO_TLMM_REG_SIZE     0x1000ULL
#define NIO_TLMM_IO_OFFSET    4ULL
#define NIO_TLMM_CFG_INPUT    0x83u     /* pull-up, gpio, 2mA, input */
#define NIO_TLMM_CFG_OUTPUT   0x283u    /* pull-up, gpio, 2mA, output */
#define NIO_TLMM_IO_LEVEL     0x1u
#define NIO_SPI_DELAY_LOOPS   80u

#define NIO_PIN_MISO          36u
#define NIO_PIN_MOSI          37u
#define NIO_PIN_CLK           38u
#define NIO_PIN_CS            39u
#define NIO_PIN_IRQ           24u
#define NIO_PIN_RST           50u

static uint64_t tlmm_base;
static bool tlmm_ready;
static int spi_wait_chan;

static volatile uint32_t *
tlmm_ctl(unsigned pin)
{
	return (volatile uint32_t *)(tlmm_base + NIO_TLMM_REG_SIZE * (uint64_t)pin);
}

static volatile uint32_t *
tlmm_io(unsigned pin)
{
	return (volatile uint32_t *)(tlmm_base + NIO_TLMM_REG_SIZE * (uint64_t)pin + NIO_TLMM_IO_OFFSET);
}

static void
tlmm_set(unsigned pin, bool high)
{
	volatile uint32_t *io = tlmm_io(pin);
	__asm__ volatile("dmb oshst" ::: "memory");
	if (high)
		*io |= NIO_TLMM_IO_LEVEL;
	else
		*io &= ~NIO_TLMM_IO_LEVEL;
	__asm__ volatile("dsb osh" ::: "memory");
}

static bool
tlmm_get(unsigned pin)
{
	uint32_t v;
	__asm__ volatile("dmb oshld" ::: "memory");
	v = *tlmm_io(pin);
	return (v & NIO_TLMM_IO_LEVEL) != 0;
}

static void
tlmm_output(unsigned pin, bool idle_high)
{
	volatile uint32_t *ctl = tlmm_ctl(pin);
	/* Park as input while setting the level, so the output never glitches. */
	*ctl = NIO_TLMM_CFG_INPUT;
	__asm__ volatile("dsb osh" ::: "memory");
	tlmm_set(pin, idle_high);
	*ctl = NIO_TLMM_CFG_OUTPUT;
	__asm__ volatile("dsb osh" ::: "memory");
}

static void
spi_delay(void)
{
	volatile unsigned i;
	for (i = 0; i < NIO_SPI_DELAY_LOOPS; i++)
		__asm__ volatile("nop");
}

static void
spi_delay_ms(unsigned ms)
{
	uint64_t deadline;
	clock_interval_to_deadline(ms, NSEC_PER_MSEC, &deadline);
	(void)assert_wait_deadline(&spi_wait_chan, THREAD_UNINT, deadline);
	thread_block(THREAD_CONTINUE_NULL);
}

/* Full-duplex MODE_0: drive on falling edge, sample on rising edge. */
static void
spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len)
{
	size_t i;
	unsigned b;

	for (i = 0; i < len; i++) {
		uint8_t out = tx ? tx[i] : 0xFFu;
		uint8_t in = 0;
		for (b = 0; b < 8; b++) {
			tlmm_set(NIO_PIN_MOSI, (out & 0x80u) != 0);
			spi_delay();
			tlmm_set(NIO_PIN_CLK, true);
			spi_delay();
			if (tlmm_get(NIO_PIN_MISO))
				in |= (uint8_t)(0x80u >> b);
			tlmm_set(NIO_PIN_CLK, false);
			spi_delay();
			out = (uint8_t)(out << 1);
		}
		if (rx)
			rx[i] = in;
	}
}

int
hakios_nio_tlmm_set_base(uint64_t base)
{
	if (base != NIO_TLMM_LINEAR_BASE && base != NIO_TLMM_TILE_BASE) {
		printf("nio_spi: unsupported TLMM base %#llx\n", base);
		return -1;
	}
	tlmm_base = base;
	tlmm_ready = true;
	/* Idle levels before enabling output drivers. */
	tlmm_output(NIO_PIN_CS, true);
	tlmm_output(NIO_PIN_CLK, false);
	tlmm_output(NIO_PIN_MOSI, false);
	*tlmm_ctl(NIO_PIN_MISO) = NIO_TLMM_CFG_INPUT;
	*tlmm_ctl(NIO_PIN_IRQ) = NIO_TLMM_CFG_INPUT;
	tlmm_output(NIO_PIN_RST, true);
	printf("nio_spi: TLMM base %#llx configured (spi@a94000 via GPIO36-39)\n", base);
	return 0;
}

int
hakios_nio_spi_transfer(uint64_t controller_phys, const uint8_t *tx,
                        uint8_t *rx, size_t len)
{
	if (!tlmm_ready) {
		printf("nio_spi: TLMM base not selected; bus untouched\n");
		return -1;
	}
	if (controller_phys != 0x000a94000ULL) {
		printf("nio_spi: unexpected controller %#llx\n", controller_phys);
		return -1;
	}
	if (len == 0 || len > 256 || (!tx && !rx)) {
		printf("nio_spi: invalid transfer len=%zu\n", len);
		return -1;
	}
	tlmm_set(NIO_PIN_CS, false); /* active low */
	spi_xfer(tx, rx, len);
	tlmm_set(NIO_PIN_CS, true);
	return 0;
}

void
hakios_nio_touch_gpio_set(unsigned gpio, int high)
{
	if (!tlmm_ready || gpio != NIO_PIN_RST) {
		printf("nio_spi: unexpected gpio %u for touch reset\n", gpio);
		return;
	}
	tlmm_set(NIO_PIN_RST, high != 0);
}

/* IRQ line is configured as a pulled-up input; the threaded IRQ handler in
 * hakios.nio_touch.c is driven by the GPIO24 backend once the interrupt
 * controller wiring is added. Until then the touch thread polls. */
void
hakios_nio_touch_irq_enable(unsigned gpio)
{
	if (!tlmm_ready || gpio != NIO_PIN_IRQ) {
		printf("nio_spi: unexpected irq gpio %u\n", gpio);
		return;
	}
	*tlmm_ctl(NIO_PIN_IRQ) = NIO_TLMM_CFG_INPUT;
	__asm__ volatile("dsb osh" ::: "memory");
	printf("nio_spi: irq gpio %u configured as input (polling until IRQ backend)\n", gpio);
}

void
hakios_nio_touch_reset(void)
{
	if (!tlmm_ready)
		return;
	tlmm_output(NIO_PIN_RST, true);
	tlmm_set(NIO_PIN_RST, false);
	spi_delay_ms(5);
	tlmm_set(NIO_PIN_RST, true);
	spi_delay_ms(100);
}
