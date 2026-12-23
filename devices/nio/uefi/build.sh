#!/bin/bash
# Build the staged NIO Mu-Silicium tree. Does not pack or boot an image.
# Host-only: no phone storage is touched.
set -euo pipefail

HERE=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
MU=${MU:-$ROOT/Mu-Silicium}
PYTHON=${UEFI_PYTHON:-$ROOT/venv-uefi/bin/python}

[ -d "$MU" ] || { echo "nio-uefi: run apply.sh first" >&2; exit 1; }
BUILD="$MU/Platforms/Motorola/nioPkg/DeviceBuild.py"
[ -f "$BUILD" ] || {
	echo "nio-uefi: nioPkg is not ported yet: $BUILD is missing" >&2
	echo "nio-uefi: derive MemoryMapLib, DXE.inc and nio.{dec,dsc,fdf} from NIO's own XBL and DTB" >&2
	echo "nio-uefi: see devices/nio/uefi/README.md and devices/thyme/uefi/ for the reference layout" >&2
	exit 1
}
if [ ! -x "$PYTHON" ]; then
	python3 -m venv "$ROOT/venv-uefi"
fi
"$PYTHON" -m pip install -q --disable-pip-version-check \
	-r "$MU/pip-requirements.txt" uefi_firmware==1.16

DEP=$MU/Mu_Basecore/BaseTools/Bin/mu_nasm_extdep
mkdir -p "$DEP/Linux-x86-64"
printf 'version: 20016.1.1\n' > "$DEP/extdep_state.yaml"
ln -sfn "$(command -v nasm)" "$DEP/Linux-x86-64/nasm"
ln -sfn "$(command -v ndisasm)" "$DEP/Linux-x86-64/ndisasm"

# FD_BASE / FD_SIZE / ENABLE_SECUREBOOT come from NIO's own XBL uefiplat.cfg;
# the values below are placeholders and must be replaced after that survey.
"$PYTHON" "$BUILD" --update -t RELEASE
"$PYTHON" "$BUILD" TARGET=RELEASE ENABLE_SECUREBOOT=0 DEVICE_MODEL=0
sha256sum "$MU/Build/nioPkg/RELEASE_CLANGPDB/FV/SILICIUM_UEFI.fd"
