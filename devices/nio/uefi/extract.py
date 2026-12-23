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
import time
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
            suffix = {0x10: ".efi", 0x13: ".depex", 0x19: ".raw"}.get(sec.type)
            if not suffix:
                continue
            out = target / (Path(rel).stem + suffix)
            out.write_bytes(sec.data)
            report[guid] = {"name": info["name"], "inf": rel, "section": sec.type,
                            "size": len(sec.data), "sha256": hashlib.sha256(sec.data).hexdigest()}
        if guid not in report:
            raise SystemExit("nio-uefi: %s has no PE32/RAW section" % info["name"])

    # A few INF templates reference pre-patched static binaries that are not FFS
    # sections in bootloader.img (e.g. *.patched.efi, XBLCore.te). Fetch only those
    # exact files from the same pinned Device-Binaries tree.
    import concurrent.futures
    import re
    import urllib.request

    pin = "a1501e0c2e642d6ac0d8f52c85af2a67b75a7799"
    base = f"https://raw.githubusercontent.com/Project-Silicium/Device-Binaries/{pin}/alioth/"
    needed = []
    for inf in (MU / "Binaries/nio").rglob("*.inf"):
        text = inf.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r"^\s*[A-Za-z0-9_.]+\|([^|]+)\|", text, re.M):
            fn = m.group(1).strip()
            if not (inf.parent / fn).is_file():
                needed.append((inf.parent.relative_to(MU / "Binaries/nio").as_posix(), fn))

    def fetch_one(item):
        rel_dir, fn = item
        url = base + rel_dir + "/" + fn
        for _ in range(6):
            try:
                with urllib.request.urlopen(url, timeout=40) as r:
                    data = r.read()
                if len(data) > 100 and data[:2] in (b"MZ", b"VZ"):
                    (MU / "Binaries/nio" / rel_dir / fn).write_bytes(data)
                    return rel_dir + "/" + fn
                break
            except Exception:
                time.sleep(0.5)
        raise SystemExit("nio-uefi: could not fetch pinned binary " + url)

    if needed:
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as ex:
            fetched = list(ex.map(fetch_one, needed))
        print("nio-uefi: fetched %d pinned static binaries" % len(fetched))

    out = ROOT / "work/nio-firmware/extracted"
    out.mkdir(parents=True, exist_ok=True)
    (out / "nio-modules.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n",
                                          encoding="utf-8")
    print("nio-uefi: extracted %d GUID-matched modules to Binaries/nio/" % len(report))


if __name__ == "__main__":
    main()
