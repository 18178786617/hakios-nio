# MOTO Edge S (`nio`) — read-only hardware survey

Everything here was **read-only on the phone** (`ZY22DC5C7D`, Android 12
`S1RN32.55-16-13`, root via Magisk). No step writes to UFS, GPT, or any boot
partition. Store extracted binaries outside Git (e.g. `.scratch/nio-assets/`).

Reference: HakiOS Mi 10S (`thyme`) device drivers in `devices/thyme/drivers/`.

## 1. Device tree and SoC arguments — DONE (2026-12-23)

```sh
adb exec-out su -c 'cat /sys/firmware/fdt' > nio.dtb   # de-CRLF on Windows; verify against device md5sum
python3 tools/soc-args.py nio.dtb > devices/nio/soc.args
```

- Exact FDT: 642010 bytes, md5 `9a43d9e12df16ed17826224390b100f3` on device.
- `tools/soc-args.py` produced 12 `soc_*` args (IPA `0x1e40000`, GSI `0x1e04000`,
  IPCC `0x408000`, AOSS `0xc300000`, RSC `0x18220000`, apps SMMU `0x15000000`,
  SMEM `0x80900000`, IMEM `0x14600000`, IPA streams `0x5c0`/`0x5c2`,
  `soc_pas_ipa=0xf`, `soc_ipa_fw=ipa_fws`).
- Note for Windows: `adb exec-out` converts `\n` to `\r\n`; replace `b'\r\n'`
  with `b'\n'` before hashing/parsing.

## 2. GPU zap shader reserved memory and firmware — DONE (2026-12-23)

```sh
adb shell su -c 'ls -l /proc/device-tree/reserved-memory/ | grep -i gpu'
adb shell su -c 'od -An -tx1 /proc/device-tree/reserved-memory/pil_gpu_region@8681a000/reg'
adb shell su -c 'ls -l /vendor/firmware/a650*; find /vendor/firmware -iname "*zap*"'
```

- **`pil_gpu_region@8681a000`**, `reg = <0 0x8681a000 0 0x00200000>` →
  `ZAP_MEMORY_NIO = 0x8681a000` (2 MiB). **Different from thyme's `0x8c41a000`.**
- `/vendor/firmware/a650_gmu.bin` (41548 B), `a650_sqe.fw` (31632 B).
- Zap shader names are `a615_zap.{mdt,b00,b01,b02,elf}` and
  `a620_zap.{mdt,b00,b01,b02,elf}` — **not** `a650_zap.*`.
- `devices/nio/drivers/gpu/hakios.nio_adreno.c` uses the NIO zap address and
  probes the zap prefix actually present in `fw-gpu/`. `CONFIG_HAKIOS_NIO_ADRENO`
  stays disabled until the firmware set is pulled and a real RAM boot confirms it.

## 3. UFS LUN 4 / `userdata` — pending live partition confirmation

Public `drivers/storage/hakios.ufs.c` verifies `darwin` on LUN 0, while NIO's
`userdata` is on **LUN 4 (`sde`, LBA `0x308060..0x3b1d7fa`, 4096 B)**. Confirm
the live GPT and slot geometry before designing the `darwin` tail region:

```sh
adb shell su -c 'ls -l /dev/block/by-name/ | head -60'
adb shell su -c 'sgdisk -p /dev/block/sde 2>/dev/null || true'
fastboot oem partition
python3 devices/nio/check-layout.py < fastboot-partition.txt
```

## 4. Touch GPIO24 interrupt wiring — DONE (2026-12-23)

`adb shell su -c 'grep NVT-ts /proc/interrupts'` returned
`msmgpio 24 Edge NVT-ts` — rising/falling edge on GPIO24, matching the DT flag
`0x2001`. `hakios.nio_spi.c` configures GPIO24 as a pulled-up input and
`hakios.nio_touch.c` polls the event buffer every 10 ms until the IRQ backend
is wired.

## 5. Assist key and sensors — pending

`device.conf` currently posts power and both volume keys; TLMM NORTH GPIO14
(assist) and the Motorola CapSense / VL53L1 / SLPI sensor map are unattached.

```sh
adb shell su -c 'getevent -pl'
adb shell su -c 'ls /sys/bus/spi/drivers/ /sys/bus/i2c/drivers/'
```

## 6. XBL / UEFI platform — partial

- `uefiplat.cfg` (174 lines) was extracted from the local `bootloader.img` and
  already generated `devices/nio/uefi/files/Platforms/Motorola/nioPkg/Library/MemoryMapLib/MemoryMapLib.c`
  (48 descriptors, including HakiOS's `XNU Payload` coda). `uefi_fd` base
  `0x9FC00000` / size `0x300000` and `NumCpus = 8` come from the same cfg.
- `bootloader.img` (local `E:/nio-rom-flash/bootloader.img`) contains 112 DXE
  modules in 2 FVs. `UFSDxe` (`0d35cd8e-...`), `DiskIoDxe` (`6b38f7b4-...`)
  and `PartitionDxe` (`1fa1f39e-...`) were extracted read-only with HakiOS's
  `tools/uefi-modules.py` / `devices/nio/uefi/extract.py`; GUIDs match thyme
  but PE32 hashes differ. See `docs/uefi-ufs-modules.md`.
- `xbl_a` (4.1 MB) was extracted read-only via
  `adb exec-out su -c 'cat /dev/block/by-name/xbl_a' > xbl_a.img` (only 2 FV
  modules on nio).
- The downloaded `twrp-3.5.2_11.0-2-nio.img` Recovery is an Android boot image
  (kernel + ramdisk) and does not contain `uefiplat.cfg` or the DXE stack.

## Rule

Only a value observed on this physical phone goes into a driver. Keep status
lines in `device.conf` at `partial` or `missing` until a real HakiOS run on nio
proves the path.
