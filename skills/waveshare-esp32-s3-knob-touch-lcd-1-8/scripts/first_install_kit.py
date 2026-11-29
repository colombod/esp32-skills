"""Package a new, unencrypted dial's first USB install from a native --with-ota build."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil

from first_boot_selector import new_selector


# ESP-IDF 5.3.2 table built from the skill's native/partitions-ota.csv.
TABLE_HASH = "3fbfc79c80d24f381bc4100a3b1b3218889ed2c9e400186fcf51d8d985bdd7c1"
PARTS = {"bootloader": 0x0, "partition-table": 0x8000, "otadata": 0xe000, "app": 0x10000}
LIMITS = {"bootloader": 0x8000, "partition-table": 0x1000, "otadata": 0x2000, "app": 0x400000}


def package(build, destination):
    build = build.resolve(strict=True)
    config = json.loads((build / "config/sdkconfig.json").read_text())
    manifest = json.loads((build / "flasher_args.json").read_text())
    if (config.get("BOOTLOADER_APP_ROLLBACK_ENABLE") is not True
            or config.get("ESPTOOLPY_FLASHSIZE") != "16MB"
            or config.get("SECURE_BOOT") or config.get("SECURE_FLASH_ENC_ENABLED")
            or manifest["extra_esptool_args"]["chip"] != "esp32s3"):
        raise ValueError("Expected an unencrypted rollback-enabled ESP32-S3 16 MiB build")
    settings = manifest["flash_settings"]
    if settings != {"flash_mode": "dio", "flash_size": "16MB", "flash_freq": "80m"}:
        raise ValueError("Unexpected flash settings for the starter board")
    flags = [item for key, value in settings.items() for item in ("--" + key, value)]
    source_flags = manifest["write_flash_args"]
    if (len(source_flags) != len(flags)
            or dict(zip(source_flags[::2], source_flags[1::2])) != dict(zip(flags[::2], flags[1::2]))):
        raise ValueError("Flash command and flash settings disagree")
    files = {}
    offsets = {}
    for kind, offset in PARTS.items():
        part = manifest[kind]
        name = part["file"]
        if (not re.fullmatch(r"[a-zA-Z0-9_./-]+\.bin", name)
                or Path(name).is_absolute() or ".." in Path(name).parts
                or str(Path(name)) != name or name in files
                or int(part["offset"], 0) != offset or part["encrypted"] not in (False, "false")):
            raise ValueError(f"Unexpected {kind} descriptor")
        path = (build / name).resolve(strict=True)
        if not path.is_relative_to(build) or not 0 < path.stat().st_size <= LIMITS[kind]:
            raise ValueError(f"Bad {kind} file")
        data = path.read_bytes()
        if kind in ("bootloader", "app") and (len(data) < 24 or data[0] != 0xe9 or data[12:14] != b"\x09\x00"):
            raise ValueError(f"Expected ESP32-S3 image header in {kind}")
        if kind == "partition-table" and hashlib.sha256(data).hexdigest() != TABLE_HASH:
            raise ValueError("The partition table differs from the starter's qualified layout")
        files[name] = new_selector(data) if kind == "otadata" else data
        offsets[hex(offset)] = name
    if manifest["flash_files"] != offsets:
        raise ValueError("Unexpected first-install flash files or locations")
    destination.mkdir()
    try:
        checksums = []
        for name, data in files.items():
            target = destination / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            checksums.append(f"{hashlib.sha256(data).hexdigest()}  {name}")
        (destination / "SHA256SUMS").write_text("\n".join(checksums) + "\n")
        (destination / "flasher_args.json").write_text(json.dumps(manifest, indent=2) + "\n")
        args = [" ".join(flags)] + [f"{offset} {name}" for offset, name in offsets.items()]
        (destination / "flash_args").write_text("\n".join(args) + "\n")
    except BaseException:
        shutil.rmtree(destination)
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="IDF build directory")
    parser.add_argument("destination", type=Path, help="New directory for the factory kit")
    args = parser.parse_args()
    try:
        package(args.build, args.destination)
    except (KeyError, ValueError, OSError) as error:
        parser.exit(1, f"Could not package first install: {error}\n")
    print(f"Packaged four images for a fresh dial in {args.destination}. Verify SHA256SUMS before use.")
