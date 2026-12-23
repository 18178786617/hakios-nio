# Mu-Silicium pinned source downloads (HakiOS nio)

All URLs below are exact pinned commits from `devices/thyme/uefi` / `Base=e51cd877` and
its `.gitmodules` gitlinks. Download with Thunderbolt/迅雷 into one folder, then run
`devices/nio/uefi/stage-downloads.sh <download-folder>` to unpack into
`Mu-Silicium/` at the exact submodule paths.

Base repo root after unpacking: `E:/nio-hakios-port/hakios-nio/Mu-Silicium/`

## 1. Main tree

| File name | URL | Unpack to |
|---|---|---|
| `Mu-Silicium.tar.gz` | https://codeload.github.com/Project-Silicium/Mu-Silicium/tar.gz/e51cd877e31c8fbb322032dc4cb6715e83d25ad3 | `Mu-Silicium/` |

## 2. Submodules of Mu-Silicium

| File name | URL | Unpack to |
|---|---|---|
| `Device-Binaries.tar.gz` | https://codeload.github.com/Project-Silicium/Device-Binaries/tar.gz/a1501e0c2e642d6ac0d8f52c85af2a67b75a7799 | `Mu-Silicium/Binaries/` |
| `mu_plus.tar.gz` | https://codeload.github.com/microsoft/mu_plus/tar.gz/b8d46c71610318e36a661819e1e3c0b8bdda413a | `Mu-Silicium/Common/Mu/` |
| `mu_oem_sample.tar.gz` | https://codeload.github.com/microsoft/mu_oem_sample/tar.gz/b70b4b7bb02c43bf9db2172dfb3ed0457e2361d6 | `Mu-Silicium/Common/Mu_OEM_Sample/` |
| `mu_basecore.tar.gz` | https://codeload.github.com/microsoft/mu_basecore/tar.gz/cfb93724a06ff86ff5ba971413368a7809ee42a5 | `Mu-Silicium/Mu_Basecore/` |
| `Silicium-ACPI.tar.gz` | https://codeload.github.com/Project-Silicium/Silicium-ACPI/tar.gz/2d465ad77c25de908f0ec7bdfcb57f865b61233c | `Mu-Silicium/Silicium-ACPI/` |
| `openssl.tar.gz` | https://codeload.github.com/openssl/openssl/tar.gz/67b5686b4419b4cb8caa502711c41815f5279751 | `Mu-Silicium/Silicon/Silicium/OpensslPkg/Library/OpensslLib/openssl/` |

## 3. Submodules of Mu_Basecore

| File name | URL | Unpack to |
|---|---|---|
| `brotli.tar.gz` | https://codeload.github.com/google/brotli/tar.gz/e230f474b87134e8c6c85b630084c612057f253e | `Mu-Silicium/Mu_Basecore/BaseTools/Source/C/BrotliCompress/brotli/` **and** `Mu-Silicium/Mu_Basecore/MdeModulePkg/Library/BrotliCustomDecompressLib/brotli/` |
| `oniguruma.tar.gz` | https://codeload.github.com/kkos/oniguruma/tar.gz/4ef89209a239c1aea328cf13c05a2807e5c146d1 | `Mu-Silicium/Mu_Basecore/MdeModulePkg/Universal/RegularExpressionDxe/oniguruma/` |
| `pylibfdt.tar.gz` | https://codeload.github.com/devicetree-org/pylibfdt/tar.gz/cfff805481bdea27f900c32698171286542b8d3c | `Mu-Silicium/Mu_Basecore/MdePkg/Library/BaseFdtLib/libfdt/` |
| `mipisyst.tar.gz` | https://codeload.github.com/MIPI-Alliance/public-mipi-sys-t/tar.gz/370b5944c046bab043dd8b133727b2135af7747a | `Mu-Silicium/Mu_Basecore/MdePkg/Library/MipiSysTLib/mipisyst/` |
| `libspdm.tar.gz` | https://codeload.github.com/DMTF/libspdm/tar.gz/f55cf6d48ec69b4ac60a63903e9c6a2cb0fd155d | `Mu-Silicium/Mu_Basecore/SecurityPkg/DeviceSecurity/SpdmLib/libspdm/` |
| `edk2-cmocka.tar.gz` | https://codeload.github.com/tianocore/edk2-cmocka/tar.gz/1cc9cde3448cdd2e000886a26acf1caac2db7cf1 | `Mu-Silicium/Mu_Basecore/UnitTestFrameworkPkg/Library/CmockaLib/cmocka/` |
| `googletest.tar.gz` | https://codeload.github.com/google/googletest/tar.gz/86add13493e5c881d7e4ba77fb91c1f57752b3a4 | `Mu-Silicium/Mu_Basecore/UnitTestFrameworkPkg/Library/GoogleTestLib/googletest/` |
| `edk2-subhook.tar.gz` | https://codeload.github.com/tianocore/edk2-subhook/tar.gz/83d4e1ebef3588fae48b69a7352cc21801cb70bc | `Mu-Silicium/Mu_Basecore/UnitTestFrameworkPkg/Library/SubhookLib/subhook/` |

## Notes

- `Device-Binaries` is optional when the 88 `Binaries/alioth/` INF templates are already
  staged (`stage-downloads.sh` skips the tarball in that case). `extract.py` extracts every
  PE32/DXE_DEPEX/RAW section from the phone's own `bootloader.img` and fetches the 6
  remaining pinned static binaries (`*.patched.efi`, `XBLCore.te`) by exact path.
- `oosexgang/hakios-uefi` was rewritten upstream for U-Boot, so the pinned Mu-Silicium
  overlay (`BASE`, `hakios.patch`, `XnuLoader.c`, `branding/banner.py`, `files/`) is kept
  verbatim in `devices/nio/uefi/common-snapshot/`.
- Toolchain already installed in WSL Ubuntu-24.04: clang 18, nasm 2.16, and EDK2 Python
  requirements in `venv-uefi/`. No further downloads are needed once the archives above land.
