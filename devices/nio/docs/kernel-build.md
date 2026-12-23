# NIO-specific HakiOS kernel and images (2026-12-24)

Built on WSL Ubuntu-24.04 from Apple's open XNU `xnu-8796.121.2` plus the HakiOS
kernel patch and the NIO device drivers. No thyme or iPadOS kernel binary was used.

## Sources downloaded

- Apple `xnu` tag `xnu-8796.121.2` (`c54f35ca`) and `hfs-627.100.6` (`31d5ec23`)
- theos Linux cctools (`iOSToolchain-x86_64.tar.xz`) and `iPhoneOS16.5.sdk`
- `MacOSX13.3.sdk` (DriverKit headers only), `7z` 23.01 (APFS extraction)
- the six open-source `xnu-deps` repositories at their pinned commits
- Darwin userland 16.5 IPSW `iPhone10,3,iPhone10,6_16.5_20F66_Restore.ipsw`
  (6,165,698,198 bytes), already present locally

## Build

```sh
# XNU tree: xnu/hakios.patch + xnu/files/ + hfs + 56 core drivers + 47 external files
# (including devices/nio/drivers/**), then:
xnu-deps/setup.sh --stage1
xnu-deps/setup.sh --stage2
tools/make-kernel.sh -j8 -k BUILD_DSYM=0   # BUILD_DSYM=0 on Linux: dsymutil is optional
sysimage/unpack.sh /path/to/20F66.ipsw
MKAPFS_WORKERS=1 REST=1 userland/build.sh  # 1 worker: WSL has 3.7 GiB RAM
xnuloader/mkpayload.py -o out/nio-payload.bin \
    kernel=hakios-kernel ramdisk=userland/root.apfs --cmdline "..."
scripts/mkxnuimg.py -d nio --fd-base 0x9fc00000 --fd-size 0x300000 \
    --payload-base 0xf0000000 -p out/nio-payload.bin -o out/nio-hakios.img
```

## Fixes made for NIO to compile and link

- `devices/nio/drivers/input/hakios.nio_{touch,keys}.c`: thread entry points use
  `void (*)(void *, wait_result_t)` as `kernel_thread_start` requires.
- `devices/nio/drivers/display/hakios.nio_display.c`: implement the weak
  `MiniIOMobileFramebuffer` hooks for a video-mode GOP framebuffer
  (`hakios_display_command_mode` = 0, `hakios_display_scan` = NULL,
  `hakios_display_next_frame_ns` = 0, `hakios_display_wait_copy` = 0,
  `hakios_panel_refresh_hz` = 60). No DPU TE registers are guessed.
- `drivers/core/hakios.stubs.c` / `.cpp`: add stubs for unbuilt battery/wdt/USB
  hooks and exclude `HAKIOS_NIO_POWER` / `HAKIOS_NIO_ADRENO` from the no-op stubs.
- `tools/apfs/mkapfs.py`: `MKAPFS_WORKERS` bounds `ProcessPoolExecutor`; with
  WSL's 3.7 GiB RAM, unlimited workers OOM while compressing the 2.6 GiB dyld cache.

## Results

| Artifact | Size | Note |
|---|---|---|
| `hakios-kernel` | 15 MB | Mach-O 64-bit arm64, 12 drivers built in (all NIO drivers enabled) |
| `userland/root.apfs` | 4.0 MB | HakiOS init, launchd jobs, `/redwood` |
| `userland/system.apfs` | 2.5 GB | Darwin 16.5 root filesystem + dyld shared cache |
| `out/nio-payload.bin` | 19 MB | XNUP: kernel + root.apfs + NIO command line |
| `out/nio-hakios.img` | 8.7 MB | BootShim + `SILICIUM_UEFI.fd` + payload + NIO FDT |

`fastboot boot out/nio-hakios.img` on `ZY22DC5C7D` returned OKAY and the phone
returned safely to Android. `boot_b` was updated with this image while
`current-slot` stayed `a`; the original Android `boot_b` backup is kept outside
the repository.

## Remaining gap

`system.apfs` (2.5 GB) is too large for the 64 MiB payload region and must be
uploaded to the resident loader over USB (`xl ramdisk`) before `oem run`. On NIO
the loader did not expose a stable `xnuloader` fastboot interface during the RAM
boot, so the kernel reached no userland on this attempt; the UEFI USB / memory
map handoff is the next thing to debug on device.
