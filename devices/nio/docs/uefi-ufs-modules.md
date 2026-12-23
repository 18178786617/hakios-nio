# NIO UEFI UFS modules

Source: the physical MOTO Edge S (`XT2125-4`, `ZY22DC5C7D`) local
`bootloader.img`, inspected read-only with HakiOS's `tools/uefi-modules.py`
(112 modules in 2 firmware volumes). The `xbl_a` partition on nio carries only
2 modules, so the storage DXE stack comes from `bootloader.img`, not `xbl_a`.

| Module | GUID | PE32 size | PE32 SHA-256 |
|---|---|---:|---|
| `UFSDxe` | `0d35cd8e-97ea-4f9a-96af-0f0d89f76567` | 122880 | `acc7afdc774972f98c80527e0298939e4894efd5757ff1b7eb3e3cfe3cc9731c` |
| `DiskIoDxe` | `6b38f7b4-ad98-40e9-9093-aca2b5a253c4` | 45056 | `969523412e8e1e3119df206614a5b2347aacfcd870bbaca676c9f30493d7dc48` |
| `PartitionDxe` | `1fa1f39e-feff-4aae-bd7b-38a070a3b609` | 53248 | `5b4ac08d1ab838ffbf4e3bce6c49e4059558ae149510fd0a72305a63b58e744f` |

The GUIDs are the same Qualcomm/Silicium Kona DXE GUIDs as thyme's
(`devices/thyme/docs/uefi-ufs-modules.md`), but the PE32 hashes differ: NIO's
own binaries must be extracted, never Xiaomi's.

Vendor binaries stay local in the gitignored `Mu-Silicium` build tree. To
extract after `apply.sh`:

```sh
export NIO_BOOTLOADER=/path/to/bootloader.img
python3 devices/nio/uefi/extract.py
```

`devices/nio/uefi/nio-inf-guids.json` holds the 88 exact GUID→INF matches
between NIO's `bootloader.img` and `Project-Silicium/Device-Binaries@a1501e0c`
`alioth/*.inf`, so `extract.py` installs all 88 binaries plus their INF files
into `Binaries/nio/` in one pass. The three storage modules above are included.

Next gate: include these three PE32 images in the active `nioPkg` DXE/FDF,
include `EfiBootManagerConnectAll()` before starting XNU (as thyme's
`BootManagerLib` does), and pass a read-only `ufs=1` RAM boot that enumerates
the 6 LUNs and valid GPT CRCs. **No storage write is allowed before that
read-only gate passes.** NIO's `userdata` is on LUN 4, unlike thyme's LUN 0;
see `docs/dual-boot.md`.
