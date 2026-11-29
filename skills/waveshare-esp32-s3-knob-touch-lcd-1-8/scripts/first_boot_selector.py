"""Prepare NEW app0 metadata from a blank IDF selector for an unused two-slot dial."""
import argparse
from pathlib import Path
import struct
import zlib


def new_selector(blank):
    if blank != b"\xff" * 8192:
        raise ValueError("Expected a blank 8192-byte ota_data_initial.bin from a fresh build")
    image = bytearray(blank)
    struct.pack_into("<I", image, 0, 1)  # First sequence selects ota_0.
    struct.pack_into("<I", image, 24, 0)  # ESP_OTA_IMG_NEW
    struct.pack_into("<I", image, 28, zlib.crc32(image[:4], 0xffffffff))
    return image


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("blank_selector", type=Path)
    parser.add_argument("output", type=Path, help="New file for the factory kit")
    args = parser.parse_args()
    data = new_selector(args.blank_selector.read_bytes())
    with args.output.open("xb") as stream:
        stream.write(data)
