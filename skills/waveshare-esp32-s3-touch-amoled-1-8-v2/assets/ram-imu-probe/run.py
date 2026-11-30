"""Run the ESP32-S3 RAM probe with esptool 4.14 and return to flash boot."""
import argparse
from pathlib import Path
import re
import time
from types import SimpleNamespace

from esptool.cmds import load_ram
from esptool.targets.esp32s3 import ESP32S3ROM


def read_lines(port, seconds):
    deadline = time.monotonic() + seconds
    pending = b""
    while time.monotonic() < deadline:
        pending += port.read(port.in_waiting or 1)
        *complete, pending = pending.split(b"\n")
        for raw in complete:
            yield raw.decode("utf-8", errors="replace").strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="USB Serial/JTAG port on the confirmed Waveshare V2")
    parser.add_argument("mac", help="Expected base MAC from a separate device identification check")
    args = parser.parse_args()
    if not re.fullmatch(r"[0-9a-fA-F]{2}(?::[0-9a-fA-F]{2}){5}", args.mac):
        parser.error("Enter the expected MAC as six colon-separated hex bytes.")
    image = Path(__file__).resolve().parent / "build" / "board_probe.bin"
    if not image.is_file():
        parser.error("Build this probe with idf.py build before connecting.")

    esp = ESP32S3ROM(args.port, 115200)
    port = esp._port
    try:
        esp.connect()
        if bytes(esp.read_mac()).hex(":") != args.mac.lower():
            esp.hard_reset()
            raise SystemExit("The attached board did not match the expected MAC.")
        load_ram(esp, SimpleNamespace(filename=str(image)))
        port.timeout = 0.25
        complete = False
        started = False
        returning = False
        project = ""
        digest = ""
        for line in read_lines(port, 48):
            if "Project name:" in line and "board_probe" in line:
                started = True
            if line.startswith("PROBE "):
                started = True
                print(line, flush=True)
                if line.startswith("PROBE done "):
                    complete = True
            if started and not returning and "waiting for download" in line:
                esp.connect(mode="no_reset")
                esp.hard_reset()
                returning = True
            if started and "SPI_FAST_FLASH_BOOT" in line:
                returning = True
            if returning and "Project name:" in line:
                project = line.partition("Project name:")[2].strip()
            if returning and "ELF file SHA256:" in line:
                digest = line.partition("ELF file SHA256:")[2].strip()
            if project and digest:
                print(f"Flash boot project {project}, ELF digest {digest}")
                break
        if not complete:
            raise SystemExit("The probe did not report all samples. Check the documented reset and recovery steps.")
        if not project or not digest:
            print("Check normal boot on the device. No ESP-IDF app identity was captured.")
    finally:
        port.close()


if __name__ == "__main__":
    main()
