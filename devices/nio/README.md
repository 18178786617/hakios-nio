# MOTO Edge S (nio / XT2125-4) — HakiOS device repository

A HakiOS device repository derived from [`printlndarling/hakios-thyme`](https://github.com/printlndarling/hakios-thyme)
(the Xiaomi Mi 10S, `thyme`), whose SoC is the **same SM8250-AC (kona, `msm-id 0x164`)**.
The common kernel, loader, tools and the `sm8250` SoC layer are shared; the phone's own
board configuration and drivers live here.

Physical reference: `XT2125-4`, `nio_retcn`, Android 12 `S1RN32.55-16-13`, 8 GB LPDDR5,
256 GB UFS, serial `ZY22DC5C7D`. Hardware facts come from the physical-device survey in
`E:/nio-unixnu-port/nio-dump/`, `E:/nio-unixnu-port/nio-config/` and the extracted
`vendor_boot` / `dtbo` device trees — **not** from Xiaomi's `thyme` device tree.

| File | What |
|---|---|
| `metal.args` | what `tools/metal-run.sh` gives this phone: its cores, its panel's rate, the threads that copy frames, the touch poll |
| `device.conf` | what the device is, and how far each part of it works: its page in the documentation is made from it |
| `configs/nio_defconfig` | the common kernel, the SoC's fragment, this device's: `make nio_defconfig` |
| `configs/nio.config` | what is this device's own: the drivers built in, the arguments it needs |
| `soc/` | its SoC family's layer (sm8250): `soc.conf`, `configs/sm8250.config`; carried here so that this one repository is all the device needs |
| `drivers/` | drivers of its own (`drivers/<subsystem>/conf`, as in the common repository) |
| `pull-firmware.sh` | read-only firmware survey helper |
| `check-layout.py` | read-only UFS LUN/LBA layout report against `fastboot oem partition` output |
| `docs/dual-boot.md` | current dual-system (Android + HakiOS) layout on 6 LUNs + A/B slots; future HakiOS-only option |
| `docs/hardware-survey.md` | read-only on-phone checklist for the remaining board constants (GPU zap region, firmware, LUN4, IRQ24) |
| `uefi/` | Mu-Silicium platform slot for nio (starting skeleton; nioPkg to be derived from NIO's own XBL/DTB) |

## Hardware map: thyme → nio

| Subsystem | thyme (Mi 10S) | nio (MOTO Edge S) | Porting action |
|---|---|---|---|
| SoC / CPU | SM8250-AC, `0x164`, 8 cores | identical | `soc/` layer copied unchanged; `bootcpu=7 cpus=7`; `drivers/power/hakios.nio_{board,cpufreq,thermal}.c` reused from thyme's SM8250 EPSS/TSENS paths |
| GPU | Adreno 650 (`0x06050002`), `pil_gpu_region@8c41a000` | same Adreno 650, **`pil_gpu_region@8681a000` (2 MiB)** | `drivers/gpu/hakios.nio_{adreno.c,gpu.cpp}` adapted from thyme with NIO's zap address and `a615`/`a620_zap.*` prefix probe; disabled until `fw-gpu/` is pulled and verified on hardware |
| Display | 1080×2340 OLED, DSI command mode, DCS `0x51`, 89 Hz TE | **1080×2520 Tianma LCD**, `mipi_mot_vid_tm_1080x2520_670`, DSI video mode + DSC, 60/90 Hz, inherited GOP FB `0x9c000000` (36.5 MB), PM8150L WLED5 backlight | `THYME_DISPLAY` (DCS 0x51 command-mode) does **not** apply; `hakios.nio_display.c` provides the same `kern.hakios.brightness` sysctl via WLED5 SPMI (12-bit, CABC 1) |
| Touch | FocalTech FTS521, I2C, GPIO36/37 SDA/SCL, reset38, IRQ39, 1079×2339 | **Novatek NT36672C, qupv3_se13 SPI @0xa94000, 9.6 MHz MODE_0, reset GPIO50, IRQ GPIO24 edge, 1080×2520**, `EVENT_BUF_ADDR=0x22D00` | `hakios.nio_touch.c` (NT36672C protocol/report) + `hakios.nio_spi.c` (SE13 GPIO36-39 bit-bang transport, dual TLMM base probe); IRQ24 backend pending, 10 ms polling for now |
| Buttons | PM8150 PON + PM8150 GPIO6 | PM8150 PON (Power/Vol-) + PM8150 GPIO6 (Vol+) + TLMM NORTH GPIO14 (assist) | `hakios.nio_keys.c` reuses thyme's verified PM8150 observer read and bit mapping; assist key pending |
| UFS / storage | UFS @0x1d84000, `boot_b` + `darwin` | UFS @0x1d84000, **6 LUN, userdata on LUN4 (`sde`, 4096 B/LBA)**, A/B slots | SoC UFS driver shared; dual-boot layout needs a nio-specific design |
| Wi-Fi / BT | QCA6390 PCIe/MHI + H4 | QCA6390 expected; firmware pairing unverified | reuse `THYME_WIFI` only after pulling NIO's own `fw-wifi/` |
| Audio | dual CS35L41 + WCD938x | **awinic smart amp + kona-wcd9380** | `THYME_AUDIO` speaker path does not apply |
| Haptics | AW8697 | **AW8695** (`qti-haptics`) | `THYME_HAPTIC` register map differs |
| Camera / torch | S5KHMX + S5K3T2, PM8150L WLED | Motorola sensor stack | sensor IDs, power rails and GPIOs need an adb/DT survey |
| Sensors | SLPI + LSM6DSO/AK0991x/TCS3701 | Moto CapSense / VL53L1 / SLPI map | rebuild SLPI sensor table from nio's DT |

## Constants already confirmed on hardware

- `ramoops`: `0xaf000000`, 768 KB; console window `0xaf040000` (256 KB).
- `cont_splash_region` (GOP framebuffer): `0x9c000000`, size `0x2300000`; 1080×2520×4 ≈ 10.4 MB.
- `dfps_data_region`: `0x9e300000`, 1 MB.
- `ufshc`: `0x1d84000`, `ufsphy`: `0x1d87000`, `ufsice`: `0x1d90000`; userdata LUN4 `sde`
  `first_lba=0x308060`, `last_lba=0x3b1d7fa`, 4096-byte blocks.
- `tlmm`: WEST `0x00100000`, SOUTH `0x00500000`, NORTH `0x00900000`; pin cfg = tile + `0x1000 * pin`.
- Touch SPI: `0xa94000`, 9.6 MHz, reset GPIO 50, IRQ GPIO 24, `SWRST=0x3F0FE`, `FAST_RD=0x3F310`,
  `CHIP_ID=0x3F004`, `EVENT_BUF=0x22D00`, ID mask `{1,0,0,1,1,1}` over `0C ?? ?? 72 66 03`.
- `boot_a` 96 MB at LBA 137440 on LUN3 (`sdd`); `dtbo_a` 24 MB at 162016; `vendor_boot_a` 64 MB at 168160.

## Port order (nothing marked `works` before a real run on this phone)

1. `tools/hakios-device.py check nio` and `tools/hakios-config.py defconfig nio_defconfig` — static gates.
2. Minimal RAM boot with `CONFIG_FIRMWARE="none"` to `launchd` and back to Android, using a
   nio UEFI platform (Mu-Silicium). UEFI GOP provides the first framebuffer.
3. TLMM GPIO bit-bang transport on SE13 GPIO36-39 (no GENI clock driver needed) → NT36672C chip-ID handshake (`0C ?? ?? 72 66 03`) → HID touch; GPIO24 interrupt backend replaces the 10 ms poll.
4. Inherited framebuffer + brightness, then LUN4 UFS and the assist key (GPIO14).
5. UFS on LUN4 (read-only first), then Adreno 650 / zap, Wi-Fi QCA6390, audio, haptics, sensors.
6. **Dual system now** (Android + HakiOS): boot image in `boot_b` (LUN5), `darwin` store at the
   tail of LUN4 `userdata`, respecting the 6 LUNs and A/B slots; see [`docs/dual-boot.md`](docs/dual-boot.md).
   Never write `boot_a`, `userdata`, or GPT without a verified backup and separate authorization.
   A future HakiOS-only mode (no Android) remains an explicit later option.

Status: **written, not yet booted on hardware**. See `device.conf` for the honest per-subsystem status.
