#!/bin/sh
# devices/nio/pull-firmware.sh: read-only firmware inventory from the physical
# MOTO Edge S (XT2125-4 / nio). Nothing is written to the phone.
#
# The exact vendor file paths are filled in after an adb-root survey of the
# running Android 12 firmware (S1RN32.55-16-13); do not guess paths or copy
# thyme's Xiaomi firmware paths onto a Motorola phone.
set -eu
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
adb devices | grep -q 'device$' || { echo "pull-firmware: no device on adb" >&2; exit 1; }
for dir in fw-gpu fw-wifi fw-audio fw-haptic fw-camera fw-modem; do
    mkdir -p "$ROOT/$dir"
done
echo "pull-firmware: device connected; vendor firmware paths pending adb survey"
echo "pull-firmware: survey: adb shell su -c 'ls /vendor/firmware' and /vendor/firmware_mnt"
echo "pull-firmware: GPU A650/Kona set seen on this phone (surveyed 2026-12-23):"
echo "  a650_gmu.bin, a650_sqe.fw, a615_zap.{mdt,b02} or a620_zap.{mdt,b02}"
adb shell su -c 'ls -l /vendor/firmware/a650* /vendor/firmware/a615_zap.* /vendor/firmware/a620_zap.* 2>/dev/null' || true
echo "pull-firmware: see devices/nio/docs/hardware-survey.md for the full read-only checklist"
echo "pull-firmware: do NOT copy Xiaomi thyme firmware onto nio"
