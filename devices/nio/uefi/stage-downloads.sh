#!/bin/bash
# Unpack the pinned Mu-Silicium archives listed in DOWNLOADS.md into Mu-Silicium/.
# Host-only: no phone storage is touched.
set -euo pipefail

HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
MU=${MU:-$ROOT/Mu-Silicium}
DL=${1:-/mnt/e/nio-hakios-port/.scratch/downloads}
case "$DL" in
	[A-Za-z]:/*) DL="/mnt/$(printf '%s' "${DL:0:1}" | tr 'A-Z' 'a-z')${DL:2}" ;;
esac

[ -d "$DL" ] || { echo "nio-uefi: download folder not found: $DL" >&2; exit 1; }

unpack() {
	local file=$1 dest=$2
	[ -f "$DL/$file" ] || { echo "nio-uefi: MISSING $file (see DOWNLOADS.md)" >&2; exit 1; }
	mkdir -p "$dest"
	tar xzf "$DL/$file" -C "$dest" --strip-components=1
	echo "nio-uefi: unpacked $file -> ${dest#$ROOT/}"
}

if [ ! -f "$MU/BaseTools" ] && [ ! -f "$MU/README.md" ]; then
	unpack Mu-Silicium.tar.gz "$MU"
fi
if [ -f "$MU/Binaries/alioth/QcomPkg/Drivers/UFSDxe/UFSDxe.inf" ]; then
	echo "nio-uefi: Binaries/alioth INF templates present; skipping Device-Binaries tarball"
else
	unpack Device-Binaries.tar.gz "$MU/Binaries"
fi
unpack mu_plus.tar.gz "$MU/Common/Mu"
unpack mu_oem_sample.tar.gz "$MU/Common/Mu_OEM_Sample"
unpack mu_basecore.tar.gz "$MU/Mu_Basecore"
unpack Silicium-ACPI.tar.gz "$MU/Silicium-ACPI"
unpack openssl.tar.gz "$MU/Silicon/Silicium/OpensslPkg/Library/OpensslLib/openssl"
unpack brotli.tar.gz "$MU/Mu_Basecore/BaseTools/Source/C/BrotliCompress/brotli"
unpack brotli.tar.gz "$MU/Mu_Basecore/MdeModulePkg/Library/BrotliCustomDecompressLib/brotli"
unpack oniguruma.tar.gz "$MU/Mu_Basecore/MdeModulePkg/Universal/RegularExpressionDxe/oniguruma"
unpack pylibfdt.tar.gz "$MU/Mu_Basecore/MdePkg/Library/BaseFdtLib/libfdt"

# Overlay HakiOS's common Mu-Silicium changes and the NIO device layer.
[ -d "$MU/.git" ] || git -C "$MU" init -q
if ! git -C "$MU" rev-parse --verify HEAD >/dev/null 2>&1; then
	git -C "$MU" -c user.name=nio-port -c user.email=nio-port@local \
		commit -q --allow-empty -m "stage Mu-Silicium pinned e51cd877 for nio"
fi
if [ ! -f "$ROOT/uefi/hakios.patch" ]; then
	base64 -d "$HERE/common-snapshot/hakios.patch.b64" > "$ROOT/uefi/hakios.patch"
fi
git -C "$MU" apply --whitespace=nowarn "$ROOT/uefi/hakios.patch"
cp -r "$ROOT/uefi/files/." "$MU/"
python3 "$ROOT/uefi/branding/banner.py" "$MU/Silicon/Silicium/SiliciumPkg/Include/Resources"
cp -r "$HERE/files/." "$MU/"
cp "${NIO_DTB:?set NIO_DTB}" "$MU/Resources/DTBs/nio.dtb"
NIO_BOOTLOADER="${NIO_BOOTLOADER:?set NIO_BOOTLOADER}" MU="$MU" \
	"$ROOT/venv-uefi/bin/python" "$HERE/extract.py"

echo "nio-uefi: staged at $MU; next: devices/nio/uefi/build.sh"
