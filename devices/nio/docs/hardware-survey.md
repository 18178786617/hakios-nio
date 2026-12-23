# MOTO Edge S (`nio`) — read-only hardware survey checklist

Everything here is **read-only on the phone**. Run from Android with root
(`adb shell su -c '...'`), save the output next to this file, and fill the
constants into the driver only after the values are confirmed. No step in this
checklist writes to UFS, GPT, or any boot partition.

Reference: HakiOS Mi 10S (`thyme`) device drivers in `devices/thyme/drivers/`.

## 1. GPU zap shader reserved memory (blocks `NIO_ADRENO`)

`devices/thyme/drivers/gpu/hakios.thyme_adreno.c` selects the A650/Kona profile
automatically from the `a650_*` firmware set, and uses `ZAP_MEMORY_THYME =
0x8c41a000` from thyme's `pil_gpu_region@8c41a000`. That address is **board
specific** and has not been surveyed on nio; do not copy it.

```sh
adb shell su -c 'ls -l /proc/device-tree/reserved-memory/ | grep -i gpu'
adb shell su -c 'for d in /proc/device-tree/reserved-memory/*pil*gpu*; do echo "$d"; od -An -tx1 "$d/reg"; done'
adb shell su -c 'grep -i "pil_gpu\|zap" /proc/dmesg 2>/dev/null || true'
```

Fill in: `pil_gpu_region` base address → the NIO `ZAP_MEMORY` constant before
enabling `CONFIG_HAKIOS_NIO_ADRENO=y`.

## 2. GPU firmware (needed before `gpu=1`)

```sh
adb shell su -c 'ls -l /vendor/firmware/a650* /vendor/firmware/a6* 2>/dev/null'
adb shell su -c 'find /vendor/firmware -iname "*zap*" -o -iname "*gmu*" -o -iname "*sqe*" 2>/dev/null'
```

Expected set (same names as thyme's A650/Kona profile): `a650_gmu.bin`,
`a650_sqe.fw`, `a650_zap.mdt`, `a650_zap.b02`. Pull them into `fw-gpu/` with
`devices/nio/pull-firmware.sh`; the kernel refuses to touch GPU registers if
this set is absent.

## 3. UFS LUN 4 / `userdata` (blocks persistent dual-boot)

Public `drivers/storage/hakios.ufs.c` verifies `darwin` on LUN 0, while NIO's
`userdata` is on **LUN 4 (`sde`, LBA `0x308060..0x3b1d7fa`, 4096 B)**. Confirm
the live GPT and slot geometry before designing the `darwin` tail region:

```sh
adb shell su -c 'ls -l /dev/block/by-name/ | head -60'
adb shell su -c 'sgdisk -p /dev/block/sde 2>/dev/null || true'
fastboot oem partition
fastboot getvar all
```

Feed `fastboot oem partition` into `python3 devices/nio/check-layout.py` for a
read-only LBA cross-check.

## 4. Touch GPIO24 interrupt wiring

`hakios.nio_spi.c` configures GPIO24 as a pulled-up input and `hakios.nio_touch.c`
polls the event buffer every 10 ms. Before replacing polling with an IRQ backend:

```sh
adb shell su -c 'grep NVT-ts /proc/interrupts'
adb shell su -c 'cat /sys/bus/spi/devices/spi0.0/modalias 2>/dev/null || true'
```

## 5. Assist key and capacitors / sensors

`device.conf` currently posts power and both volume keys; TLMM NORTH GPIO14
(assist) and the Motorola CapSense / VL53L1 / SLPI sensor map are unattached.

```sh
adb shell su -c 'getevent -pl'
adb shell su -c 'ls /sys/bus/spi/drivers/ /sys/bus/i2c/drivers/'
```

## Rule

Only a value observed on this physical phone goes into a driver. Keep status
lines in `device.conf` at `partial` or `missing` until a real HakiOS run on nio
proves the path.
