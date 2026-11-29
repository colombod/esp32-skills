"""Open pinned Companion implementations and run their host regressions without a dial."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

URL = "https://github.com/colombod/dnd-companion.git"
RELEASE = "90709e66ce8685afea0bfffef02ea6617bfc7e5f"
PREVIOUS = "e945e79bfbe7ea47557e32f9d6e6b77f80502598"
FEATURES = {
    "ota": ("firmware/Companion/ota.cpp", "tools/firmware_release.py",
            "tools/test_support/restore_pair.cpp"),
    "setup": ("firmware/Companion/setup_wifi.cpp", "firmware/Companion/networks.cpp",
              "firmware/phone/settings.js", "usb/settings-api.mjs", "firmware/Companion/usb_setup.cpp"),
    "identify": ("usb/site.mjs", "usb/probe.mjs", "usb/factory-ui.mjs",
                 "usb/setup-port.mjs", "firmware/Companion/board.cpp"),
    "input": ("firmware/Companion/dice_gestures.h", "tools/check_dice_gestures.cpp",
              "firmware/Companion/rim_text.cpp", "tools/dial_capture.py"),
}


def run(command, root):
    print("+", *map(str, command), flush=True)
    subprocess.run(command, cwd=root, check=True)


def prepare(root, source):
    if root.exists():
        if not (root / ".git").is_dir():
            raise SystemExit("Choose a new directory or the existing reference checkout.")
        head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip()
        if head != RELEASE:
            raise SystemExit("Existing checkout is on another revision. Choose a new directory.")
        return
    root.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root.parent) as tmp:
        checkout = Path(tmp) / "reference"
        checkout.mkdir()
        run(["git", "init", "--quiet"], checkout)
        run(["git", "fetch", "--quiet", "--depth=1", source, RELEASE, PREVIOUS], checkout)
        run(["git", "checkout", "--quiet", "--detach", RELEASE], checkout)
        checkout.rename(root)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("feature", choices=[*FEATURES, "all"])
    parser.add_argument("directory", type=Path, help="A new directory or your earlier reference lab")
    parser.add_argument("--source", type=Path, help="Optional offline clone containing both pinned commits")
    args = parser.parse_args()
    selected = list(FEATURES) if args.feature == "all" else [args.feature]
    root = args.directory.resolve()
    prepare(root, str(args.source.resolve()) if args.source else URL)
    for feature in selected:
        print(f"\n{feature} implementation in {root}", flush=True)
        for filename in FEATURES[feature]:
            print(" ", filename, flush=True)
        if feature == "ota":
            run([sys.executable, "tools/check_firmware_release.py"], root)
            run([sys.executable, "tools/check_restore_pair.py", PREVIOUS, RELEASE], root)
        elif feature == "setup":
            run(["node", "--test", "tools/check_usb_setup.mjs"], root)
        elif feature == "identify":
            run(["node", "--test", "tools/check_usb_probe.mjs"], root)
            run(["node", "--test", "--test-name-pattern=locate|unknown protocol",
                 "tools/check_usb_setup.mjs"], root)
        else:
            with tempfile.TemporaryDirectory() as tmp:
                out = Path(tmp) / ("input.exe" if os.name == "nt" else "input")
                run([os.environ.get("CXX", "c++"), "-std=c++17", "tools/check_dice_gestures.cpp",
                     "-o", str(out)], root)
                run([str(out)], root)
    print("\nHost checks passed. Physical USB, motor, radio and bootloader behavior require a board.")


if __name__ == "__main__":
    main()
