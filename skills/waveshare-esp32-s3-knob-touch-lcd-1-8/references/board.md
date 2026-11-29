# Hardware and toolkit

The hardware reference is the Waveshare **ESP32-S3-Knob-Touch-LCD-1.8**. Inspect the board marking when possible. For schematic differences, use the diagram and demo distributed for that revision. The reviewed schematic has five sheets. [Board wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) · [Schematic ZIP](https://files.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8/ESP32-S3-Knob-Touch-LCD-1.8-schematic.zip) · [Example projects ZIP](https://files.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8/ESP32-S3-Knob-Touch-LCD-1.8-Demo.zip)

| Subsystem | Design inputs from the reviewed board |
| --- | --- |
| Compute and radio | ESP32-S3R8, dual Xtensa LX7 up to 240 MHz, 512 KiB on-chip SRAM, 8 MiB octal PSRAM, 16 MiB flash. The ESP32-U4WDH is a separate processor. Budget the S3 application on its own heaps. The S3 supports 2.4 GHz Wi-Fi and BLE. Classic Bluetooth belongs to the second ESP32. |
| Display | 360 × 360 round LCD, QSPI. On S3 the demo uses SPI2, CS 14, clock 13, data 15/16/17/18, reset 21 and backlight 47. The product specification names ST77916, while the matching IDF demo uses the SH8601 component and a panel-specific command table. Preserve the working table, geometry and color order when changing frameworks. |
| Touch and ring | CST816-family touch on I²C, SDA 11, SCL 12, address 0x15, reset 10, interrupt 9. One user-facing encoder, with S3 A/B on GPIO8/7. Check sign and detents in both directions. Plan for one finger. |
| Haptics and audio | DRV2605L motor driver shares the touch bus. Queue brief effects outside the input handler. The board also has a microphone, PCM5100A-family DAC and 3.5 mm output. Provide visible feedback when audio is disconnected. |
| Power and storage | GPIO1 reads a divided rail. R62/R63 are each 10 kΩ. While USB is powered, that rail can reflect the supply. USB-host presence, battery voltage and charger status are distinct. The schematic exposes no S3 charger-status line or fuel gauge. A wall adapter may supply power without enumerating a USB host. Label an observed host connection “USB connected”. Establish charge state independently before labeling it “Charging”. A coarse voltage-based percentage needs an estimate label. Calibrate the actual cell under load before claiming accuracy. [Power and backlight recipe](power.md) The microSD slot is optional storage. |
| Motion | The reviewed schematic contains no IMU. Touch and rotation can drive effects. A tilt-dependent design needs additional hardware. |

Pin numbers are S3 GPIOs. Use the component datasheets for electrical limits and register behavior and the schematic for what is actually connected. [S3 datasheet](https://files.waveshare.com/wiki/common/Esp32-s3_datasheet_en.pdf) · [S3 technical reference](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf) · [CST816D](https://files.waveshare.com/wiki/common/CST816D_datasheet_En_V1.3.pdf) · [Haptic driver reference from the wiki](https://files.waveshare.com/wiki/common/Drv2605.pdf) · [DAC](https://files.waveshare.com/wiki/common/Pcm5100a.pdf)

## Pick a build baseline

For a new native project, start with ESP-IDF, its CMake/Ninja build, `esp_lcd` and the board's LVGL port. The vendor ZIP's `ESP-IDF/08_LVGL_Test/` has an ESP-IDF 5.3.2-generated sdkconfig, LVGL 8.4.0 and an unpinned `esp_lcd_sh8601` dependency. Pin the resolved component versions and record the tuple you validated. The saved sdkconfig selects 16 MB, but sdkconfig.defaults selects **8 MB**. Regenerating the config from defaults can silently change the layout. The starter aligns both. Read the actual flash size and review the partition CSV before shipping a 16 MiB layout. In an activated compatible IDF environment, run these in a working copy of that example. [Espressif setup for ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html)

```sh
idf.py build
idf.py size
idf.py partition-table
```

The bundled `scripts/start_project.py NEW_DIRECTORY` fetches the exact vendor archive (or accepts `--archive local.zip`), checks its digest and extracts only the native display/touch example. It preserves the panel commands, locks the driver and LVGL dependencies, and refuses an existing directory. Edit the screen at `lv_demo_widgets()` in `main/main.c`. For a host without IDF, build the output from inside its directory using Espressif's checked multi-architecture image:

```sh
docker run --rm -v "$PWD:/project" -w /project espressif/idf:v5.3.2@sha256:5b8f58d9d9caa45b689a31a0b6a0cc53b84594e0ba5fdd8d28eeef7d6123242a idf.py build
```

Use the smaller sibling examples for ADC (01), microSD (02), motor (03), encoder (04), Wi-Fi access point/station (05/06) or audio (07) to isolate one subsystem. Fingerprint this reviewed demo ZIP with SHA-256 `11e382444fe93470fbe463829c1e0ebad5bdb5115fd2d72f6159cd7700015030`; the schematic ZIP was `baa5ac1bf75fbbd86a8135b123ff498bd7db4a5c68184481db6b82cadbaca0e5`. Inspect changes if Waveshare replaces either archive.

For an existing Arduino project, use its pinned core, libraries, board settings and CLI to reproduce its baseline. The Companion example used Arduino-ESP32 4.0.0, hardware USB CDC, 16 MiB flash, OPI PSRAM and the vendor LVGL library. Port incrementally if native IDF offers a concrete benefit. Bootloader, OTA rollback and partition layout must remain compatible with deployed devices. [Reproducible example build](https://github.com/colombod/dnd-companion/blob/v0.1.10/tools/build_picker.py)
