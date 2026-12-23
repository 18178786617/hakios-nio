# MOTO Edge S (`nio`) — dual-boot layout (Android + HakiOS)

> **Current policy (2026-12-23): dual system is required.** Android stays bootable
> beside HakiOS. A future "HakiOS only" mode (no Android) is deliberately left
> as a later option; it is **not** enabled, designed into the current writes, or
> executed now. Nothing in this repository writes `boot_a`, the GPT, or
> Android's `userdata` without a verified backup and separate explicit
> authorization.

## 1. What the phone actually has

All numbers are from the physical `XT2125-4` (`nio_retcn`, `ZY22DC5C7D`), read
through `fastboot getvar all` and `fastboot oem partition`; logical block size
is **4096 bytes**, A/B slots, 6 UFS LUNs.

| LUN | Device | Role | Key partitions |
|---|---|---|---|
| 0 | `sda` | metadata only | hw, ddr, mdmddr (~11 MB) |
| 1 | `sdb` | slot A XBL | xbl_a, xbl_config_a |
| 2 | `sdc` | slot B XBL | xbl_b, xbl_config_b |
| 3 | `sdd` | **slot A boot chain** | aop, tz, hyp, abl, `boot_a` @LBA 137440 (96 MB), `dtbo_a` @162016 (24 MB), `vendor_boot_a` @168160 (64 MB) |
| 4 | `sde` | shared, non-slot | persist, misc, metadata, `super` @32768 (12 GiB), pad4, **`userdata` @0x308060..0x3b1d7fa (224.3 GiB)** |
| 5 | `sdf` | **slot B boot chain** | boot_b and the rest of slot B |

Android currently lives in slot `_a`. `super` holds Android's dynamic
partitions (`system`, `vendor`, `product`, `system_ext`); they do not occupy
additional LBA space.

## 2. Dual-system design (now)

Following the HakiOS Mi 10S (`thyme`) reference (`docs/dual-boot.md`,
`devices/thyme/docs/storage-layout.md`), adapted to nio's 6 LUN + A/B layout:

1. **Boot chain**: HakiOS's boot image goes to **`boot_b` on LUN 5 (`sdf`)**.
   `boot_a` on LUN 3 (`sdd`) and Android's XBL `sdb` are never touched. The
   active slot decides which system starts: `_a` → Android (default), `_b` →
   HakiOS boot image with the 10 s OpenCore menu.
2. **Android return**: on menu timeout or "Android", the boot path switches
   `bBootLunEn` / `ab_switch_back()` back to `_a` and Android starts directly,
   as on thyme. No computer is needed to return.
3. **System store**: a dedicated `darwin` volume at the tail of LUN 4
   `userdata` (same 24 GiB class as thyme: APFS `/` + HFSX `/private/var`),
   written through HakiOS's own `ufs_write=1` path (or a carved partition
   **only after** an accepted backup and explicit authorization). Until that
   path exists on nio, every boot is RAM-only (`CONFIG_FIRMWARE="none"`), zero
   UFS writes, returning to Android on reboot.
4. **Read-only first**: LUN 4 UFS read-only survey (`ufs=2`) must pass on nio
   before any persistent write design is considered.

### Safety boundary (hard)

| Never touch without backup + explicit authorization | Why |
|---|---|
| `boot_a` / LUN 3 `sdd` | Android's boot chain; overwriting it breaks Android |
| GPT / `bBootLunEn` writes | Partition table and slot switching; a bad write can brick UFS |
| `userdata` / `super` (LUN 4 `sde`) | Android apps and personal data |
| `persist`, `modemst1/2`, `fsg` | Calibration and radio identity |

`python3 tools/backup-partitions.py` is read-only and writes a SHA-256 manifest
off-device; run it before any persistence work.

## 3. Future option: HakiOS only (not now)

Android may be removed later if desired. That would be a separate, explicit
migration: after full partition backup and a proven `darwin` store, the boot
selection could be simplified to boot HakiOS directly and reclaim Android's
`_a` slot and `super` space. **No step of that migration is part of the current
dual-system bring-up.**

## 4. Bring-up order

1. RAM boot (`CONFIG_FIRMWARE="none"`, zero UFS writes) to `launchd` and back
   to Android.
2. LUN 4 UFS read-only survey (`ufs=2`), verify `sde` LBA window and GPT CRC.
3. NT36672C touch ID handshake, PM8150 keys, WLED5 brightness.
4. `boot_b` HakiOS boot image + 10 s menu + automatic `_a` return.
5. `darwin` persistent store on LUN 4, validated with backup and read-back.
