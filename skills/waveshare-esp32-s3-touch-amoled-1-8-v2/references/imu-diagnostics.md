# Diagnose stuck acceleration on the AMOLED V2

Start with a resting sample, then slowly tilt the board. Log the three raw signed axes, the 24-bit sample timestamp, and the readback of CTRL1, CTRL2 and CTRL7. At ±8 g, divide each signed count by 4096 to get g. A resting vector should have a magnitude near 1 g in any orientation. Check the byte order and scale before changing gesture thresholds.

| Observation | Next check |
| --- | --- |
| I²C reads succeed and the timestamp repeats | Check acquisition and the data-ready flag. Reconfigure the sensor while idle, then confirm an advancing timestamp and a changing vector during tilt. [Sample freshness](display-motion.md#motion-samples-and-gestures) |
| The timestamp advances and an axis stays at +32767 or −32768 while resting | Check the raw bytes and register readback. With little-endian output, `ff 7f` is +32767 and `00 80` is −32768. With ±8 g configured these are the output limits. Compare the same axis in two orientations. |
| Timestamps advance and all axes have a plausible response | Check the application detector with the captured resting and moving samples. Confirm the gesture on the actual screen. [Gesture design](display-motion.md#motion-samples-and-gestures) |

For a saturated axis, write `0xb0` to reset register `0x60` and wait for initialization. The tested firmware waited 100 ms. Read `0x4d` before enabling a sensor. A value of `0x80` confirms reset completion. Reapply the range, rate, byte order and enable bits, then compare resting output. If it stays clipped, observe a power-off and restart with USB disconnected. Disconnect USB and the main battery if the battery connector is safely accessible and you need to rule out retained power. A CPU restart can leave the sensor powered. [QST QMI8658C datasheet, sections 5.3 and 5.9](https://www.qstcorp.com/upload/pdf/202210/13-52-27%20QMI8658C%20Datasheet%20Rev%20A%20%281%29.pdf)

The original unit reported about 85 m/s² at rest. Raw X stayed at +32767 through a confirmed soft reset and a battery-powered PWR cycle. X also hit +32767 in the built-in self-test. The self-test reports signed values at 2048 counts/g. Check for clipping as well as the datasheet's minimum response of 200 mg per axis. Clipping makes the measured response indeterminate. Together the observations point to a sensor or board-level fault. The failing component and the effect of physically removing the battery were unresolved. [QST accelerometer self-test, section 15.1](https://www.qstcorp.com/upload/pdf/202210/13-52-27%20QMI8658C%20Datasheet%20Rev%20A%20%281%29.pdf)

## Test a replacement from RAM

The [RAM-only probe](../assets/ram-imu-probe) uses ESP-IDF 5.5.5 and esptool 4.14. It uses the verified V2 bus on SDA GPIO15 and SCL GPIO14. It checks touch and expander acknowledgements, reads the PMIC ID and input status, and exercises the QMI8658. ESP-IDF's pure RAM configuration omits flash and PSRAM drivers. The probe temporarily restarts the board and runs from internal RAM. [Espressif RAM application configuration](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/kconfig-reference.html#config-app-build-type)

1. Confirm the V2 rear label and [identify the physical USB device](usb.md). Record the current project, ELF digest prefix and a normal startup observation if it already runs firmware. Close other monitors. Use the target's base MAC, for example from `python -m esptool --chip esp32s3 --port PORT --no-stub read_mac` after identifying the port. This opens the ROM downloader and resets the board back to normal boot.
2. Copy the probe directory to a writable workspace. With the matching ESP-IDF environment active, run these commands from that copy. The build tool may print a generic flash hint. Use the supplied launcher, which checks the MAC, uses ROM `load_ram` and collects logs on the same serial handle.

   ~~~sh
   idf.py build
   python run.py PORT EXPECTED_MAC
   ~~~

3. Keep the board still for the baseline. Allow about 20 seconds for acquisition. Look for `IMU reset=80`, a self-test response above 200 mg without clipping on each axis, and an advancing timestamp. On the replacement, self-test responses were 703, 623 and 519 mg. A stationary run produced 400 fresh samples, zero clipped samples and zero read errors, with magnitude about 10.36 m/s². For a tilt check, repeat and slowly tip each edge. Look for gravity to move between axes.
4. Verify the original firmware boots and matches the recorded identity. On this V2, `esp_restart()` from the RAM app returned to `DOWNLOAD(USB/UART0)`. The launcher watches for that transition and uses esptool's ESP32-S3 hard reset to clear forced download mode. If the run is interrupted and the ROM reports `waiting for download`, release BOOT, close the monitor, and use `python -m esptool --chip esp32s3 --port PORT --before no_reset --after hard_reset --no-stub read_mac` on the same board. Check its visible UI and a known touch control after the port closes.

The board can pass the RAM motion checks before any decision to wipe it. Verify the pixels on the glass, touch response and app-level gestures separately. Once an authorized install is performed, check one complete gesture at the application level. On the replacement, shaking and holding still produced a single completed roll. Use the [USB recovery checklist](usb.md) before overwriting configured firmware.
