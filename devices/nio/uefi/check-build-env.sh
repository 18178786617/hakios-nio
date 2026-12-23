#!/bin/bash
# devices/nio/uefi/check-build-env.sh: check host prerequisites before running
# apply.sh / build.sh. Read-only; does not download or write anything.
set -u
fail=0
need_bin() {
	if command -v "$1" >/dev/null 2>&1; then
		echo "OK   $1: $(command -v "$1")"
	else
		echo "MISS $1"
		fail=1
	fi
}
need_py() {
	if python3 -c "import $1" >/dev/null 2>&1; then
		echo "OK   python3 -c 'import $1'"
	else
		echo "MISS python3 module $1"
		fail=1
	fi
}
echo "NIO UEFI build prerequisites:"
need_bin python3
need_bin git
need_bin clang
need_bin nasm
need_py edk2toolext
need_py edk2toollib
need_py uefi_firmware
if [ "$fail" -ne 0 ]; then
	echo ""
	echo "Install the missing tools (clang, nasm, and in the venv:"
	echo "  python3 -m pip install -r Mu-Silicium/pip-requirements.txt uefi_firmware==1.16)"
	echo "before running devices/nio/uefi/apply.sh and build.sh."
	exit 1
fi
echo "Host toolchain ready."
