#!/bin/bash
# Stage an isolated Mu-Silicium source tree for the MOTO Edge S (nio).
# Host-only: no phone storage is touched.
set -euo pipefail

HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
MU=${MU:-$ROOT/Mu-Silicium}
COMMON=$ROOT/uefi
DTB=${NIO_DTB:-}
XBL=${NIO_XBL:-}
BOOTLOADER=${NIO_BOOTLOADER:-}
PYTHON=${UEFI_PYTHON:-$ROOT/venv-uefi/bin/python}

# Upstream oosexgang/hakios-uefi was rewritten for U-Boot; the pinned
# 1c652289 Mu-Silicium overlay is preserved verbatim in common-snapshot/.
if [ ! -f "$COMMON/BASE" ]; then
	cp -r "$HERE/common-snapshot/." "$COMMON/"
fi
if [ ! -f "$COMMON/hakios.patch" ]; then
	base64 -d "$HERE/common-snapshot/hakios.patch.b64" > "$COMMON/hakios.patch"
fi
[ -n "$DTB" -a -f "$DTB" ] || { echo "nio-uefi: set NIO_DTB to the phone's own device tree" >&2; exit 1; }
[ -n "$XBL" -a -f "$XBL" ] || { echo "nio-uefi: set NIO_XBL to the phone's own xbl_a image" >&2; exit 1; }
[ -n "$BOOTLOADER" -a -f "$BOOTLOADER" ] || { echo "nio-uefi: set NIO_BOOTLOADER to the phone's own bootloader.img" >&2; exit 1; }
[ ! -e "$MU" ] || { echo "nio-uefi: $MU already exists" >&2; exit 1; }
if [ ! -x "$PYTHON" ]; then
	python3 -m venv "$ROOT/venv-uefi"
fi
"$PYTHON" -m pip install -q --disable-pip-version-check uefi_firmware==1.16

# Prefer SSH on port 443: Windows schannel sometimes drops plain HTTPS to github.com.
export GIT_SSH_COMMAND=${GIT_SSH_COMMAND:-"ssh -i $HOME/.ssh/id_ed25519 -o BatchMode=yes -o ConnectTimeout=20 -p 443"}
git -c url."git@ssh.github.com:".insteadOf=https://github.com/ \
	clone "git@ssh.github.com:Project-Silicium/Mu-Silicium.git" "$MU"
git -C "$MU" checkout -q "$(tr -d '\r\n' < "$COMMON/BASE")"
git -c url."git@ssh.github.com:".insteadOf=https://github.com/ \
	-C "$MU" submodule update --init --depth 1 \
	Binaries Common/Mu Common/Mu_OEM_Sample Mu_Basecore Silicium-ACPI \
	Silicon/Silicium/OpensslPkg/Library/OpensslLib/openssl
git -c url."git@ssh.github.com:".insteadOf=https://github.com/ \
	-C "$MU/Mu_Basecore" submodule update --init --depth 1 \
	BaseTools/Source/C/BrotliCompress/brotli \
	MdeModulePkg/Library/BrotliCustomDecompressLib/brotli \
	MdeModulePkg/Universal/RegularExpressionDxe/oniguruma \
	MdePkg/Library/BaseFdtLib/libfdt

git -C "$MU" apply --whitespace=nowarn "$COMMON/hakios.patch"
cp -r "$COMMON/files/." "$MU/"
python3 "$COMMON/branding/banner.py" "$MU/Silicon/Silicium/SiliciumPkg/Include/Resources"
cp -r "$HERE/files/." "$MU/"
cp "$DTB" "$MU/Resources/DTBs/nio.dtb"
NIO_BOOTLOADER="$BOOTLOADER" MU="$MU" "$PYTHON" "$HERE/extract.py"
echo "nio-uefi: staged at $MU (DTB installed as nio.dtb, storage DXE extracted)"
echo "nio-uefi: port files/Platforms/Motorola/nioPkg before running build.sh"
