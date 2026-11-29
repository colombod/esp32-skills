# Identify, back up and update the dial

## Select the physical board

1. Use a data-capable USB cable. Keep the dial powered during identification. The two orientations at the **dial end** route to different processors. Both can power the display. A generic serial label, an illuminated screen or the USB VID/PID identifies neither the physical unit nor its firmware.
2. Inventory ports and compare their USB serial numbers or physical locations with a previously identified dial. If a reset would disrupt either board, start with passive host enumeration. Unplugging a USB-powered dial cuts its power. When the dial has independent power or the owner can interrupt it, unplug only its computer end, record the disappearance, then reconnect to the same socket without changing the dial-end orientation. The other ports must stay identifiable. For example, `A+B → B → B+C` makes C the returning candidate. With `A+B → B → C+D`, keep both ports closed until physical location or another observation resolves the ambiguity.

   On a stock Mac, the first command lists port paths. The second gives descriptors on systems with Python 3 and pySerial installed (on Windows use the Python launcher available on your machine). Both enumerate ports without opening them.

   ```sh
   ls /dev/cu.*
   python3 -m serial.tools.list_ports -v
   ```

   On macOS the native side commonly appears as `/dev/cu.usbmodem…`. `system_profiler SPUSBDataType` gives the topology. On Linux a stable `/dev/serial/by-id/` entry may help. On Windows use the observed COM port. The S3 native USB Serial/JTAG pair seen here was `303a:1001`. Many Espressif boards share it.

3. If installed firmware offers a read-only identity command, read its model, build, slot and device identifier first. Companion implements `STATUS` at 115200. Other firmware may be silent. A generic ESP32 or USB–UART path suggests reversing the plug **at the dial**, then repeating identification. Close the IDE monitor or browser connection before taking the port in another tool.
4. If a ROM probe is needed, tell the operator it can reset the running app and briefly blank the screen. After matching the cable, use an explicit port and the S3 target. Capture the base MAC privately. Recheck it after reconnects and before writing. Use the application identity or known board/firmware fingerprint for unknown S3s. The chip model and its MAC alone do not identify a Waveshare board.

   ```sh
   esptool --chip esp32s3 --port PORT --no-stub read-mac
   esptool --chip esp32s3 --port PORT --no-stub flash-id
   esptool --chip esp32s3 --port PORT --no-stub get-security-info
   ```

These commands use esptool 5 syntax. Replace `PORT` with the identified port. A board with Secure Boot, encrypted flash or restricted download mode needs its provisioning and recovery procedure. [Espressif esptool commands](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html)

## Preserve a working dial

Before replacing factory or personal firmware, inspect the partition layout and keep a board-specific full recovery image with the owner's permission. For the confirmed 16 MiB, unencrypted board, choose a **new private** output path and use:

```sh
esptool --chip esp32s3 --port PORT --no-stub read-flash 0 0x1000000 recovery.bin
esptool --chip esp32s3 --port PORT --no-stub verify-flash 0 recovery.bin
```

Check the file is exactly 16,777,216 bytes and record its SHA-256, target MAC and running build locally. A checksum of a downloaded file establishes file identity. Independent device verification also detects a bad read. A ROM-only, bounded chunk reader helped with unreliable long transfers. Device images can contain credentials and personal files. Publish only reproducible, seed-free build artifacts. [Verified backup implementation](https://github.com/colombod/dnd-companion/blob/v0.1.10/tools/backup_dial.py)

For a blank screen, determine whether the S3 is still in ROM, the firmware is booting, or the app is running with the backlight disabled. Release the serial port and reset only the matched board into normal boot. Check its identity and reset reason before changing binaries. If the ROM is unreachable with a confirmed data cable, use the wiki's BOOT/reset sequence for the S3. The Web Serial port can change across reset. Reacquire it deliberately. [Vendor instructions](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)

## Qualify the update players will use

- Use the first-install kit's own offset map. Confirm that the four parts, if supplied, belong to that exact kit. For app-only updates, read the actual partition table and running slot first. Use the inactive application slot and preserve NVS and filesystem partitions.
- For OTA rollback, check the installed bootloader supports rollback and both firmware versions can read shared state. Offer an opt-in update and a visible previous-version action. Mark the pending image valid only after its defined first-boot checks succeed. Firmware rollback changes the app slot. A full flash restore also rewinds player data to the backup date. [ESP-IDF OTA states and rollback](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
- Start with saved synthetic profiles, settings and artwork. On an authorized unit, record the baseline, install from the real feed, verify release/build/active slot, reopen both profiles, reconnect known Wi-Fi, return to the previous firmware and repeat. Compare logical NVS records and file contents. Raw NVS and boot-selection sectors can change legitimately.
- Before distribution, exercise wrong-target selection, an incomplete download, integrity failure and a failed first boot. Use a browser serial/ROM fixture before hardware. For a “latest” web installer, test a page left open across a new release and confirm zero flash writes until the fresh offer and artifacts agree. A hardware run through the actual update path earns the hardware claim.
