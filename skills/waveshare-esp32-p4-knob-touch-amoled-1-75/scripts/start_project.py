"""Prepare Waveshare's ESP32-P4-Knob-Touch-AMOLED-1.75 display/touch example in a new directory."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

REPOSITORY = "https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75.git"
REVISION = "7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b"
EXAMPLE = Path("examples/esp-idf/11_display_touch")
COMMON = EXAMPLE.parent / "common"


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
        subprocess.run([*git, "sparse-checkout", "set", EXAMPLE, COMMON], check=True)
        subprocess.run([*git, "fetch", "-q", "--depth=1", "--filter=blob:none",
                        "origin", REVISION], check=True)
        subprocess.run([*git, "checkout", "-q", "--detach", REVISION], check=True)
        project = Path(temp) / "project"
        project.mkdir()
        (source / COMMON).rename(project / "common")
        (source / EXAMPLE).rename(project / "11_display_touch")
        shutil.copy2(source / "LICENSE", project / "LICENSE")
        lock = Path(__file__).resolve().parents[1] / "assets" / "dependencies.lock"
        shutil.copy2(lock, project / "11_display_touch" / "dependencies.lock")
        # Reserve the name before moving the finished project into place.
        dest.mkdir()
        try:
            for item in project.iterdir():
                item.rename(dest / item.name)
        except BaseException:
            shutil.rmtree(dest)
            raise
    print(f"Prepared {dest / EXAMPLE.name} for ESP-IDF 6.1.")


if __name__ == "__main__":
    main()
