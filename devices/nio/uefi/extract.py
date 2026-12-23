#!/usr/bin/env python3
"""Extract NIO's firmware modules from the phone's own bootloader.img.

GUIDs are matched exactly against `nio-inf-guids.json`: the intersection of
NIO's FFS GUIDs and Project-Silicium/Device-Binaries@a1501e0c alioth/*.inf
FILE_GUIDs (88 exact matches). For each match the PE32/RAW section is written to
`Binaries/nio/<rel>` beside a copy of the matching INF from `Binaries/alioth/`.

Following the HakiOS Mi 10S (thyme) reference in devices/thyme/uefi/extract.py,
but reading `bootloader.img` (112 modules in 2 FVs; xbl_a has only 2 on nio).
Requires uefi_firmware==1.16.

usage: NIO_BOOTLOADER=/path/to/bootloader.img MU=/path/to/Mu-Silicium \\
       python3 devices/nio/uefi/extract.py
"""
import hashlib
import json
import os
import shutil
import uuid
from pathlib import Path

from uefi_firmware.uefi import FirmwareFile, FirmwareFileSystemSection, FirmwareVolume

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
MAP = json.loads((HERE / "nio-inf-guids.json").read_text(encoding="utf-8"))["modules"]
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
            if guid in MAP:
                modules[guid] = f

    missing = sorted(set(MAP) - set(modules))
    if missing:
        raise SystemExit("nio-uefi: %d GUID-matched modules missing from bootloader.img: %s" %
                         (len(missing), ", ".join(missing[:6])))

    report = {}
    for guid, info in sorted(MAP.items()):
        rel = info["inf"]
        ss = sections(modules[guid])
        target = MU / "Binaries/nio" / Path(rel).parent
        target.mkdir(parents=True, exist_ok=True)
        inf_src = MU / "Binaries/alioth" / rel
        if inf_src.is_file():
            shutil.copyfile(inf_src, target / Path(rel).name)
        else:
            print("nio-uefi: warning: INF template missing: %s" % inf_src)
        for sec in ss:
            if sec.type not in (0x10, 0x19):
                continue
            suffix = ".efi" if sec.type == 0x10 else ".raw"
            out = target / (Path(rel).stem + suffix)
            out.write_bytes(sec.data)
            report[guid] = {"name": info["name"], "inf": rel, "section": sec.type,
                            "size": len(sec.data), "sha256": hashlib.sha256(sec.data).hexdigest()}
        if guid not in report:
            raise SystemExit("nio-uefi: %s has no PE32/RAW section" % info["name"])

    out = ROOT / "work/nio-firmware/extracted"
    out.mkdir(parents=True, exist_ok=True)
    (out / "nio-modules.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n",
                                          encoding="utf-8")
    print("nio-uefi: extracted %d GUID-matched modules to Binaries/nio/" % len(report))


if __name__ == "__main__":
    main()
