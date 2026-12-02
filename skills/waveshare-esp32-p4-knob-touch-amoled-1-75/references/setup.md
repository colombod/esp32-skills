# Build and connect the P4 knob

## ESP-IDF

From the installed skill directory, create a new project with Python 3 and Git. The helper fetches Waveshare revision `7671170`, preserves the upstream license and supplies a lock for the display example. The first build downloads the locked components. [Pinned display example](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/tree/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/11_display_touch)

```sh
python3 scripts/start_project.py ./knob-app
cd knob-app/11_display_touch
# In an activated ESP-IDF 6.1 environment, select the P4 on first configure
idf.py -DIDF_TARGET=esp32p4 build
```

Edit the color and touch UI in `main/main.c`. Keep the sibling `../common/knob_board`. Its CMake code selects `esp32_p4_knob_touch_amoled_1_75` and generates the Board Manager tables in the build directory. If an installed `esp-bmgr-assist` rejects missing source-tree tables, set `ESP_BOARD_MANAGER_SKIP_GEN_CHECK=1` for that build. For another peripheral, build its project in the pinned example tree with the same relative layout and its own manifests. [Common board support](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/tree/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/common) · [ESP-IDF guide](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X/ESP-IDF)

To reproduce the host build on macOS or Linux, run this from the generated `knob-app` directory. Mounting the parent puts both the example and its shared code inside the container.

```sh
docker run --rm -v "$PWD:/knob" -w /knob/11_display_touch \
  -e ESP_BOARD_MANAGER_SKIP_GEN_CHECK=1 \
  espressif/idf:v6.1@sha256:81893c71bb5e570088901f21def8684c25cd2a9020281bd01b843a7655edb18c \
  idf.py -DIDF_TARGET=esp32p4 build
```

## Arduino

Use Arduino-ESP32 **3.3.12**, **ESP32P4 Dev Module**, chip variant **v3.00 or newer**, 32 MB flash, PSRAM enabled and the **32M Flash (13MB APP/6.75MB SPIFFS)** partition scheme. Keep USB CDC on boot disabled for UART0 logs. Set the sketchbook to the vendor's `examples/arduino` or point the CLI at its libraries. Keep `lv_conf.h` alongside LVGL 9.5.0. The `KnobWireless` precompiled library is tied to this core version. With that core installed, compile from the vendor repository root. [Arduino guide](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X/Arduino)

```sh
arduino-cli compile \
  --fqbn esp32:esp32:esp32p4:ChipVariant=postv3,FlashSize=32M,PartitionScheme=app13M_data7M_32MB,PSRAM=enabled \
  --libraries examples/arduino/libraries examples/arduino/examples/11_display_touch
```

## USB and recovery

| Intended operation | Select and verify |
| --- | --- |
| Install a built example or read logs | Use the board-end orientation that enumerates the CH343P UART bridge. It connects to **P4 UART0**, TX 37/RX 38. For an intended installation, run `idf.py -p PORT flash monitor` from the built example. Basic demos use 115200 baud. The factory app uses 2000000. |
| Use USB Screen or expose the TF card as a drive | Flip the plug at the board end to select **P4 native USB 2.0**. The flip restarts the board, so reopen the app afterward. Windows USB Screen requires Espressif's display driver. Exit USB Screen before enabling USB drive, and eject the drive on the host before returning the card to local apps. |
| Recover a missing download connection | Identify the bridge by unplug/replug. Close serial clients, hold BOOT through power-on on the UART orientation, then release. For factory restoration, use the vendor's image and procedure for this family. A full image clears saved settings. |

Both orientations reach the P4. Treat a working serial port as evidence for the UART path only. Confirm the native USB function by enumeration and its intended operation. [Waveshare USB FAQ](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X/FAQ)
