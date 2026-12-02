"""Validate a native build and package only redistributable release files."""

import argparse
import hashlib
import re
import struct
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


ROOT = Path(__file__).resolve().parent.parent
NATIVE_MODULES = {"DOSCALLS", "PMGPI", "PMSHAPI", "PMWIN", "PMWP"}


def verify_native(image, link_map):
    if len(image) < 176 or image[:2] != b"LX":
        raise ValueError("Expected a stub-free OS/2 LX executable")
    cpu, system, _, flags = struct.unpack_from("<HHII", image, 8)
    entry, entry_offset, stack, stack_size = struct.unpack_from("<IIII", image, 0x18)
    if system != 1 or cpu < 2 or flags & 0x700 != 0x300:
        raise ValueError("The build is not a 32-bit OS/2 Presentation Manager executable")
    if not entry or not entry_offset or not stack or stack_size != 65536:
        raise ValueError("The executable has an unexpected entry point or stack")

    offset, count = struct.unpack_from("<II", image, 0x70)
    modules = set()
    if offset >= len(image) or count != len(NATIVE_MODULES):
        raise ValueError("The LX import table is unexpected")
    for _ in range(count):
        if offset >= len(image):
            raise ValueError("The LX import table is truncated")
        end = offset + 1 + image[offset]
        modules.add(image[offset + 1:end].decode("ascii"))
        offset = end
    if modules != NATIVE_MODULES or re.search(r"^Module:.*\.lib\(", link_map, re.MULTILINE | re.IGNORECASE):
        raise ValueError("The build contains unreviewed imports or static library code")


def guest_text(filename):
    return (ROOT / "guest" / filename).read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version", help="Release tag, for example v0.2.0-beta")
    args = parser.parse_args()
    if not re.fullmatch(r"v\d+\.\d+\.\d+(?:-[0-9a-z]+(?:\.[0-9a-z]+)*)?", args.version):
        parser.error("Use a version tag such as v0.2.0-beta")

    out = ROOT / "out"
    try:
        executable = (out / "invar.exe").read_bytes()
        verify_native(executable, (out / "invar.map").read_text())
        payload = {
            "INVAR.EXE": executable,
            "INVAR.CFG": guest_text("INVAR.CFG"),
            "INSTALL.TXT": guest_text("INSTALL.TXT"),
            "RECOVER.CMD": guest_text("RECOVER.CMD"),
            "LICENSE": (ROOT / "LICENSE").read_bytes(),
        }
        path = out / f"InvarWarp-{args.version}-os2.zip"
        with ZipFile(path, "w") as archive:
            for filename, data in payload.items():
                entry = ZipInfo(filename)
                entry.create_system = 0
                archive.writestr(entry, data, compress_type=ZIP_DEFLATED)
        with ZipFile(path) as archive:
            if archive.testzip() or {name: archive.read(name) for name in archive.namelist()} != payload:
                raise ValueError("The archived payload could not be verified")
        print(path)
        print("SHA-256", hashlib.sha256(path.read_bytes()).hexdigest())
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
