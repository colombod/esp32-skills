"""Prepare Waveshare's ESP32-S3-Touch-LCD-1.85B display/touch example in a new directory."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

REPOSITORY = "https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B.git"
REVISION = "5a98b8da1948340c07032a408ac0d93c47ca558f"
EXAMPLE = Path("examples/esp-idf/01_lvgl_demo")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    dest = args.destination.absolute()
    if dest.exists() or dest.is_symlink():
        parser.error(f"Choose a new directory: {dest}")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        source = Path(temp) / "source"
        subprocess.run(["git", "init", "-q", source], check=True)
        git = ["git", "-C", source]
        subprocess.run([*git, "remote", "add", "origin", REPOSITORY], check=True)
        subprocess.run([*git, "sparse-checkout", "set", EXAMPLE], check=True)
        subprocess.run([*git, "fetch", "-q", "--depth=1", "--filter=blob:none",
                        "origin", REVISION], check=True)
        subprocess.run([*git, "checkout", "-q", "--detach", REVISION], check=True)
        project = source / EXAMPLE
        shutil.copy2(source / "LICENSE", project / "LICENSE")
        lock = Path(__file__).resolve().parents[1] / "assets" / "dependencies.lock"
        # IDF 5.5's lock format requires absolute paths for the two local drivers.
        contents = lock.read_text(encoding="utf-8")
        for driver in ("waveshare__pcf85063a", "waveshare__qmi8658"):
            relative = Path("components") / driver
            absolute = json.dumps((dest / relative).as_posix())
            contents = contents.replace(f"path: {relative.as_posix()}", f"path: {absolute}")
        (project / "dependencies.lock").write_text(contents, encoding="utf-8")
        # Reserve the name before moving the finished project into place.
        dest.mkdir()
        try:
            for item in project.iterdir():
                item.rename(dest / item.name)
        except BaseException:
            shutil.rmtree(dest)
            raise
    print(f"Prepared {dest} for ESP-IDF 5.5.4.")


if __name__ == "__main__":
    main()
