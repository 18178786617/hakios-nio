# NIO Mu-Silicium platform

This directory is the HakiOS UEFI platform slot for the MOTO Edge S (`nio`),
following the same layout as the Mi 10S (`thyme`) reference in
`devices/thyme/uefi/`. Its memory map, configuration map, SMBIOS/framebuffer
settings, and DXE/RAW lists are all derived from NIO's own `bootloader.img`.
`nio-inf-guids.json` records the **88 exact GUID matches** between NIO's FFS
modules and Mu-Silicium's `Binaries/alioth/*.inf` FILE_GUIDs (out of 91 INF
templates); `extract.py` uses that map to install all 88 binaries and their
INF files into `Binaries/nio/`. The platform is still **unverified by an actual
EDK2 build** (needs the Mu-Silicium tree staged by `apply.sh`). No Xiaomi
`umiPkg` values or third-party platform sources are copied.

## Reference layout (from `devices/thyme/uefi/`)

| thyme (`umiPkg`) | nio (`nioPkg`) | Status |
|---|---|---|
| `apply.sh`, `build.sh`, `extract.py` | `apply.sh`, `build.sh`, `extract.py`, `nio-inf-guids.json` | DONE: 88 exact GUID→INF matches; extracts all 88 modules from `NIO_BOOTLOADER` |
| `files/Platforms/Xiaomi/umiPkg/DeviceBuild.py` | `files/Platforms/Motorola/nioPkg/DeviceBuild.py` | DONE: `nioPkg`, `Platforms/Motorola` |
| `Library/MemoryMapLib/MemoryMapLib.c` + `.inf` | same under `nioPkg` | **DONE**: 48 descriptors from NIO's own `bootloader.img` `uefiplat.cfg` + HakiOS `XNU Payload` |
| `Library/ConfigurationMapLib/` | same under `nioPkg` | DONE: 38 `ConfigParameters` from NIO `uefiplat.cfg` |
| `Library/BootManagerLib/` (`EfiBootManagerConnectAll()` hook) | same under `nioPkg` | DONE: `NioXnu.c` RAM payload handoff at `0xF0000000` |
| `Include/{APRIORI,DXE,RAW}.inc`, `umi.{dec,dsc,fdf}` | `nio.{dec,dsc,fdf}` | DONE: 1080×2520, SMBIOS `Motorola/nio/XT2125-4`, `SOC_TYPE=2`; APRIORI 43 / DXE 45 exact GUID-matched INF lines + RAW 9 entries from NIO's own FFS |
| `Resources/Configs/umi.toml` | `Resources/Configs/nio.toml` | `uefi_fd` base `0x9FC00000` / size `0x300000` from NIO `uefiplat.cfg`; boot.img header version pending |

## Where the NIO hardware facts come from

- **`uefiplat.cfg` (memory map)**: extracted from the phone's own
  `bootloader.img` (174 lines, preserved as `E:/nio-unixnu-port/nio-config/uefiplat-nio.cfg`).
  It has the same 8-column format as thyme's `MemoryMapLib.c` and differs in
  `PIL Reserved` (`0x86200000` 0x05D00000), `Log Buffer` (`0x9FFF0000`),
  `IPC SHM`, `Boot Log`, `MCCC_MCCC_MSTR`, etc. `MemoryMapLib.c` here was
  generated directly from those lines; no Xiaomi `UMI DDR hole` or gap rows
  were copied. Only HakiOS's fixed `XNU Payload` (`0xF0000000`, 64 MiB) is
  appended, matching thyme's coda and `docs/uefi-boot.md`.
- **NIO DTB**: 642010 bytes read-only from `/sys/firmware/fdt` (md5
  `9a43d9e12df16ed17826224390b100f3`); used to generate `devices/nio/soc.args`.
- **NIO `bootloader.img`**: 112 modules in 2 FVs; `UFSDxe`, `DiskIoDxe` and
  `PartitionDxe` were extracted read-only with HakiOS's `tools/uefi-modules.py`.
  Their GUIDs match thyme's but their PE32 hashes differ, so NIO's own binaries
  must be used. See [`../docs/uefi-ufs-modules.md`](../docs/uefi-ufs-modules.md).
- **NIO `xbl_a`**: 4.1 MB read-only partition dump (only 2 FV modules on nio).
- Note: the downloaded `twrp-3.5.2_11.0-2-nio.img` Recovery is an Android boot
  image (kernel + ramdisk) and does **not** contain `uefiplat.cfg` or the DXE
  stack; the local `bootloader.img` is the right source for both.

Never copy Xiaomi's `umi.dtb`, `MemoryMapLib.c`, or XBL modules onto nio.

## Steps

EDK2 needs `clang`, `nasm`, and the Python modules `edk2toolext`, `edk2toollib`,
`uefi_firmware`. On WSL Ubuntu-24.04 all of those are available (clang 18, nasm 2.16,
`venv-uefi/`). `oosexgang/hakios-uefi` was rewritten upstream for U-Boot, so the pinned
15-file Mu-Silicium overlay is preserved verbatim in `common-snapshot/` and restored
automatically; download the pinned archives listed in `DOWNLOADS.md` and run:

```sh
devices/nio/uefi/check-build-env.sh
export NIO_DTB=/path/to/nio.dtb
export NIO_BOOTLOADER=/path/to/bootloader.img
devices/nio/uefi/stage-downloads.sh /path/to/download-folder
devices/nio/uefi/build.sh      # produces SILICIUM_UEFI.fd
```

## Build and on-device result (2026-12-24)

- `SILICIUM_UEFI.fd` built successfully: 3,145,728 bytes (0x300000),
  SHA-256 `707e2e741342fa552194173a2b1749f88e6606174822d086318d15bc3d434fdf`,
  48 images verified by post-build validation, `FVMAIN` 99% full.
- Packed with `scripts/mkxnuimg.py -d nio --fd-base 0x9fc00000 --fd-size 0x300000
  --payload-base 0xf0000000` into `out/nio-uefi-test.img` (1,593,344 bytes) using
  `devices/nio/tools/bootshim.S`, the NIO FDT and the pinned `mkbootimg.py`.
- `fastboot boot out/nio-uefi-test.img` on `ZY22DC5C7D` returned OKAY and the phone
  returned safely to Android (`slot_a`).
- Original `boot_b` (96 MiB) backed up to `E:/nio-hakios-port/.scratch/backup/boot_b.img`
  (SHA-256 `9bb6cf3743803c0b92c6888bbd4c3e331fafc483c73377760b123654f7cdccf2`), then
  the HakiOS UEFI image was flashed to `boot_b` only and read back byte-for-byte;
  `current-slot` remains `a` so Android boots normally with no boot loop.
- **Remaining blocker**: nio has no HakiOS XNU kernel / root+system image yet, so no
  `XNUP` payload can be supplied; the phone cannot reach a HakiOS desktop until a
  device-specific HakiOS kernel bundle is available. Do not substitute thyme's or
  iPadOS's kernel.

The built FD and vendor binaries stay in the gitignored `Mu-Silicium` tree;
only the source overlay in `devices/nio/uefi/files/` is tracked.

## Pre-build verification (2026-12-23)

Checked against the pinned Mu-Silicium tree `e51cd877e31c8fbb322032dc4cb6715e83d25ad3`
and `Silicium-ACPI` `2d465ad77c25de908f0ec7bdfcb57f865b61233c` (tree-only):

- All 9 `PackagesPath` entries exist, including `Platforms/Motorola` and
  `Silicium-ACPI/Platforms/Motorola`; `Silicon/Qualcomm/KonaPkg/KonaPkg.dsc.inc`
  and `Silicon/Silicium/SiliciumPkg/Common.fdf.inc` are present.
- `APRIORI.inc`: 43 exact GUID-matched INF lines, 0 mismatches; `DXE.inc`: 45
  exact, 0 mismatches; `RAW.inc`: 9 FREEFORM GUIDs all present in NIO's FFS.
- `nio.dsc` (1080×2520, `Motorola/nio/XT2125-4`, `SOC_TYPE=2`), `nio.toml` and
  `build.sh` agree on `FD_BASE=0x9FC00000 / FD_SIZE=0x300000`.

The remaining gate is an actual EDK2 build after `apply.sh` stages Mu-Silicium
and its submodules on the host.

## Safety

`apply.sh` and `build.sh` only stage and build on the host; they never write to
the phone. Secure boot stays disabled during RAM bring-up, matching thyme.
