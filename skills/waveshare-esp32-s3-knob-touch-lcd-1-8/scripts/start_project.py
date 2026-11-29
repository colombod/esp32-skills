"""Prepare the reviewed vendor display/touch project in a new directory (no flash)."""
import argparse
import hashlib
from io import BytesIO
from pathlib import Path
import shutil
from urllib.request import urlopen
from zipfile import ZipFile

BOARD = "ESP32-S3-Knob-Touch-LCD-1.8"
URL = f"https://files.waveshare.com/wiki/{BOARD}/{BOARD}-Demo.zip"
SHA = "11e382444fe93470fbe463829c1e0ebad5bdb5115fd2d72f6159cd7700015030"
PREFIX = f"{BOARD}-Demo/ESP-IDF/08_LVGL_Test/"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--archive", type=Path, help="Use a previously downloaded vendor ZIP")
    parser.add_argument("--with-ota", action="store_true",
                        help="Add the native OTA component and two slots for a NEW project")
    parser.add_argument("--with-setup", action="store_true",
                        help="Add shared local HTTP / USB setup dispatch and its browser adapter")
    args = parser.parse_args()
    dest = args.destination.resolve()
    if dest.exists():
        parser.error(f"Choose a new directory: {dest}")
    if args.archive:
        data = args.archive.read_bytes()
    else:
        with urlopen(URL, timeout=90) as response:
            data = response.read()
    if hashlib.sha256(data).hexdigest() != SHA:
        parser.exit(1, "Waveshare archive checksum changed. Review it before use.\n")
    dest.parent.mkdir(parents=True, exist_ok=True)
    # Reserve the final directory exclusively. Remove only this run's files on failure.
    dest.mkdir()
    try:
        with ZipFile(BytesIO(data)) as archive:
            for entry in archive.infolist():
                if not entry.filename.startswith(PREFIX) or entry.is_dir():
                    continue
                name = entry.filename[len(PREFIX):]
                if name.startswith(".vscode/") or name == "sdkconfig.old":
                    continue
                target = dest / name
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(archive.read(entry))
        defaults = dest / "sdkconfig.defaults"
        defaults.write_text(defaults.read_text().replace("CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y",
                                                        "CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y"))
        manifest = dest / "main/idf_component.yml"
        manifest.write_text(manifest.read_text().replace("version: '*'", 'version: "1.0.0"'))
        assets = Path(__file__).resolve().parents[1] / "assets"
        shutil.copyfile(assets / "native/dependencies.lock", dest / "dependencies.lock")
        if args.with_setup:
            shutil.copytree(assets / "knob_setup", dest / "components/knob_setup")
            shutil.copytree(assets / "web-setup", dest / "web-setup")
        if args.with_ota:
            shutil.copytree(assets / "knob_ota", dest / "components/knob_ota")
            shutil.copyfile(assets / "native/partitions-ota.csv", dest / "partitions.csv")
            config = dest / "sdkconfig"
            config.write_text(config.read_text().replace("# CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE is not set",
                                                        "CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y"))
            with defaults.open("a") as output:
                output.write("\nCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y\n")
    except BaseException:
        shutil.rmtree(dest)
        raise
    print(f"Prepared {dest}\nEdit main/main.c at lv_demo_widgets(). Preserve the panel initialization table.")
    print("ESP-IDF 5.3.2: run idf.py build in the new folder.")
    if args.with_ota:
        print("Wire your verified feed, confirmation UI and first-boot check.")
        print("For fresh USB installation, package build/ with this skill's scripts/first_install_kit.py.")
        print("Stock idf.py flash uses blank OTA metadata.")
    else:
        print("The vendor baseline has one factory app slot.")


if __name__ == "__main__":
    main()
