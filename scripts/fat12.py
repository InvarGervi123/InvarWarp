"""Build a non-bootable 1.44 MB FAT12 floppy image from root-directory files."""

import argparse
import re
import struct
from pathlib import Path

SECTOR = 512
SECTORS = 2880
FAT_SECTORS = 9
ROOT_ENTRIES = 224
ROOT_SECTOR = 1 + 2 * FAT_SECTORS
DATA_SECTOR = ROOT_SECTOR + ROOT_ENTRIES * 32 // SECTOR


def directory_name(filename):
    name, _, extension = filename.upper().partition(".")
    if not re.fullmatch(r"[A-Z0-9_]{1,8}", name) or not re.fullmatch(r"[A-Z0-9_]{0,3}", extension):
        raise ValueError(f"use an 8.3 filename containing letters, digits or underscores: {filename}")
    return f"{name:<8}{extension:<3}".encode("ascii")


def make_image(files):
    if len(files) > ROOT_ENTRIES:
        raise ValueError("too many root directory entries")

    image = bytearray(SECTOR * SECTORS)
    image[:11] = b"\xeb\x3c\x90INVARWRP"
    struct.pack_into("<HBHBHHBHHHII", image, 11, SECTOR, 1, 1, 2, ROOT_ENTRIES,
                     SECTORS, 0xF0, FAT_SECTORS, 18, 2, 0, 0)
    struct.pack_into("<BBBI11s8s", image, 36, 0, 0, 0x29, 0x49574152, b"INVARWARP  ", b"FAT12   ")
    # Legacy BIOS boot order can visit A: before C:. Invoke INT 18h to continue booting.
    image[62:66] = b"\xcd\x18\xeb\xfe"
    image[510:512] = b"\x55\xaa"
    fat = bytearray(FAT_SECTORS * SECTOR)
    fat[:3] = b"\xf0\xff\xff"
    cluster = 2
    names = set()

    for index, (filename, payload) in enumerate(files):
        name = directory_name(filename)
        if name in names:
            raise ValueError(f"duplicate filename: {filename}")
        names.add(name)
        size = len(payload)
        clusters = (size + SECTOR - 1) // SECTOR
        data = (DATA_SECTOR + cluster - 2) * SECTOR
        if data + clusters * SECTOR > len(image):
            raise ValueError("files exceed the capacity of the floppy")

        entry = ROOT_SECTOR * SECTOR + index * 32
        image[entry:entry + 11] = name
        image[entry + 11] = 0x20  # Archive
        struct.pack_into("<HHHI", image, entry + 22, 0, 0x5821, cluster if size else 0, size)
        image[data:data + size] = payload

        for current in range(cluster, cluster + clusters):
            link = 0xFFF if current == cluster + clusters - 1 else current + 1
            offset = current + current // 2
            pair = struct.unpack_from("<H", fat, offset)[0]
            pair = (pair & 0x000F) | (link << 4) if current & 1 else (pair & 0xF000) | link
            struct.pack_into("<H", fat, offset, pair)
        cluster += clusters

    for copy in range(2):
        start = SECTOR * (1 + copy * FAT_SECTORS)
        image[start:start + len(fat)] = fat
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("files", nargs="+", type=Path)
    arguments = parser.parse_args()
    try:
        files = [(path.name, path.read_bytes()) for path in arguments.files]
        image = make_image(files)
        arguments.image.write_bytes(image)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
