#!/usr/bin/env python3
"""Extract the three storage DXE modules from the MOTO Edge S (nio) bootloader.img.

Following the HakiOS Mi 10S (thyme) reference in devices/thyme/uefi/extract.py,
but reading the phone's own `bootloader.img` (which carries the 112-module ABL
FV; xbl_a only carries 2 modules on this phone). Requires uefi_firmware==1.16.

usage: NIO_BOOTLOADER=/path/to/bootloader.img MU=/path/to/Mu-Silicium \\
       python3 devices/nio/uefi/extract.py
"""
import hashlib
import json
import os
import re
import shutil
import uuid
from pathlib import Path

from uefi_firmware.uefi import FirmwareFile, FirmwareFileSystemSection, FirmwareVolume

# GUIDs observed on the physical XT2125-4 bootloader.img and matching the
# pinned Qualcomm/Silicium Kona INF templates (same GUIDs as thyme).
WANTED = {
    "UFSDxe": "0d35cd8e-97ea-4f9a-96af-0f0d89f76567",
    "DiskIoDxe": "6b38f7b4-ad98-40e9-9093-aca2b5a253c4",
    "PartitionDxe": "1fa1f39e-feff-4aae-bd7b-38a070a3b609",
}

ROOT = Path(__file__).resolve().parents[3]
MU = Path(os.environ.get("MU", ROOT / "Mu-Silicium")).resolve()
IMG = Path(os.environ.get("NIO_BOOTLOADER", ""))


def walk_files(volume):
    found = []

    def visit(item):
        if isinstance(item, FirmwareFile):
            found.append(item)
        for child in getattr(item, "objects", []):
            if hasattr(child, "__dict__"):
                visit(child)

    visit(volume)
    return found


def sections(item):
    out = []

    def visit(o):
        for c in getattr(o, "objects", []):
            if not hasattr(c, "__dict__"):
                continue
            if isinstance(c, FirmwareFileSystemSection):
                out.append(c)
            else:
                visit(c)

    visit(item)
    return out


def main():
    if not IMG.is_file():
        raise SystemExit("nio-uefi: set NIO_BOOTLOADER to the phone's own bootloader.img")
    if not MU.is_dir():
        raise SystemExit("nio-uefi: run apply.sh first")

    blob = IMG.read_bytes()
    modules = {}
    start = 0
    while True:
        sig = blob.find(b"_FVH", start)
        if sig < 40:
            break
        start = sig + 4
        fv = FirmwareVolume(blob[sig - 40:])
        if not fv.process():
            continue
        for f in walk_files(fv):
            guid = str(uuid.UUID(bytes_le=f.guid)).lower()
            if guid in WANTED.values():
                modules[guid] = f

    missing = [name for name, guid in WANTED.items() if guid not in modules]
    if missing:
        raise SystemExit("nio-uefi: missing modules in bootloader.img: " + ", ".join(missing))

    report = {}
    for name, guid in WANTED.items():
        ss = sections(modules[guid])
        pe = next((s for s in ss if s.type == 0x10), None)
        if pe is None:
            raise SystemExit("nio-uefi: %s has no PE32 section" % name)
        inf = next((p for p in (MU / "Binaries/alioth").rglob("*.inf")
                    if (m := re.search(r"FILE_GUID\s*=\s*([\w-]+)", p.read_text(errors="replace")))
                    and m.group(1).lower() == guid), None)
        target = MU / "Binaries/nio" / (inf.relative_to(MU / "Binaries/alioth").parent if inf else Path("QcomPkg/Drivers"))
        target.mkdir(parents=True, exist_ok=True)
        if inf:
            shutil.copyfile(inf, target / inf.name)
        (target / (name + ".efi")).write_bytes(pe.data)
        report[name] = {"guid": guid, "size": len(pe.data),
                        "sha256": hashlib.sha256(pe.data).hexdigest()}
        print("nio-uefi: %s %s (%d bytes)" % (name, guid, len(pe.data)))

    out = ROOT / "work/nio-firmware/extracted"
    out.mkdir(parents=True, exist_ok=True)
    (out / "storage-modules.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
