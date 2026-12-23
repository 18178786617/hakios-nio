# NIO Mu-Silicium platform (start skeleton)

This directory is the HakiOS UEFI platform slot for the MOTO Edge S (`nio`),
following the same layout as the Mi 10S (`thyme`) reference in
`devices/thyme/uefi/`. It is a **starting skeleton, not a buildable platform**:
the board-specific EDK2 sources and memory map must come from the NIO phone's
own XBL and device tree, not from Xiaomi's `umiPkg` or from another project.

## Reference layout (from `devices/thyme/uefi/`)

| thyme (`umiPkg`) | nio (`nioPkg`) | Status |
|---|---|---|
| `apply.sh`, `build.sh`, `extract.py` | `apply.sh`, `build.sh` | skeleton here; `extract.py` waits for NIO XBL GUIDs |
| `files/Platforms/Xiaomi/umiPkg/DeviceBuild.py` | `files/Platforms/Motorola/nioPkg/DeviceBuild.py` | to port from NIO XBL |
| `Library/MemoryMapLib/MemoryMapLib.c` | same under `nioPkg` | **must come from NIO XBL's `uefiplat.cfg`** (thyme's is from `xbl_4 uefiplat.cfg`) |
| `Library/ConfigurationMapLib/` | same under `nioPkg` | to port |
| `Library/BootManagerLib/` (`EfiBootManagerConnectAll()` hook) | same under `nioPkg` | to port |
| `Include/{APRIORI,DXE,RAW}.inc`, `umi.{dec,dsc,fdf}` | `nio.{dec,dsc,fdf}` | to port; add UFSDxe/DiskIoDxe/PartitionDxe for the 6-LUN UFS stack |
| `Resources/Configs/umi.toml` | `Resources/Configs/nio.toml` | base/size fields pending XBL survey |

## Required on-device assets (read-only extraction)

1. **NIO device tree** (`NIO_DTB`): `adb pull /sys/firmware/fdt` or the dtb from
   the phone's own `vendor_boot.img` → installed as `Resources/DTBs/nio.dtb`.
2. **NIO XBL** (`NIO_XBL`): the phone's own `xbl_a` partition → used to derive
   `uefiplat.cfg` (memory map) and the exact DXE module GUIDs for
   `UFSDxe` / `DiskIoDxe` / `PartitionDxe`.

Never copy Xiaomi's `umi.dtb`, `MemoryMapLib.c`, or XBL modules onto nio.

## Steps

```sh
export NIO_DTB=/path/to/nio.dtb
export NIO_XBL=/path/to/xbl_a.img
devices/nio/uefi/apply.sh
# port devices/nio/uefi/files/Platforms/Motorola/nioPkg from the NIO XBL/DTB
devices/nio/uefi/build.sh
```

The built FD and vendor binaries stay in the gitignored `Mu-Silicium` tree;
only the source overlay in `devices/nio/uefi/files/` is tracked.

## Safety

`apply.sh` and `build.sh` only stage and build on the host; they never write to
the phone. Secure boot stays disabled during RAM bring-up, matching thyme.
