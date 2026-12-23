#!/usr/bin/env python3
"""Read-only UFS layout check for the MOTO Edge S (nio) dual-system bring-up.

Feed it the output of `fastboot oem partition` (on a phone with an unlocked
bootloader), or pass --sizes to print the known physical constants only.
It never runs fastboot itself and never writes to the phone.

Known constants come from the physical XT2125-4 (nio_retcn, ZY22DC5C7D):
  fastboot getvar logical-block-size = 0x1000 (4096 bytes), 6 UFS LUNs, A/B slots.
"""
import argparse
import re
import sys

LBA_BYTES = 4096
KNOWN = {
    "boot_a":        ("sdd", 3, 137440, 96 * 1024 * 1024 // LBA_BYTES),
    "dtbo_a":        ("sdd", 3, 162016, 24 * 1024 * 1024 // LBA_BYTES),
    "vendor_boot_a": ("sdd", 3, 168160, 64 * 1024 * 1024 // LBA_BYTES),
    "super":         ("sde", 4, 32768, 12 * 1024 ** 3 // LBA_BYTES),
    "userdata":      ("sde", 4, 0x308060, 0x3b1d7fa - 0x308060 + 1),
}


def report(text=None):
    print("nio UFS layout (read-only): LBA = %d bytes, 6 LUNs, A/B slots" % LBA_BYTES)
    for name, (lun, idx, first, count) in KNOWN.items():
        last = first + count - 1
        size_gib = count * LBA_BYTES / 1024 ** 3
        line = "  %-14s LUN%d (%s) LBA %#x..%#x (%d blocks, %.2f GiB)" % (
            name, idx, lun, first, last, count, size_gib)
        if text is not None:
            hit = re.search(r"(?im)^\s*%s\b.*$" % re.escape(name), text)
            line += "  [%s]" % ("seen in fastboot output" if hit else "not in output")
        print(line)
    print("\nDual system policy (now):")
    print("  Android stays in slot _a; HakiOS boot image goes to boot_b (LUN 5 / sdf).")
    print("  darwin system + /private/var is planned at the tail of LUN 4 userdata.")
    print("  Never write boot_a, GPT or userdata without a verified backup and explicit authorization.")
    print("  Future HakiOS-only mode (no Android) is not enabled or planned into current writes.")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--input", help="text file with `fastboot oem partition` output")
    a = ap.parse_args()
    text = None
    if a.input:
        with open(a.input, encoding="utf-8", errors="replace") as f:
            text = f.read()
    elif not sys.stdin.isatty():
        text = sys.stdin.read()
    report(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
