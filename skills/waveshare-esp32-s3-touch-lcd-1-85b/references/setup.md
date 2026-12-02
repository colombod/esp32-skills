# Build the badge firmware

## ESP-IDF

From the installed skill directory, prepare a new project. The helper uses Python 3 and Git with sparse checkout to fetch Waveshare revision `5a98b8d`. It copies the complete display example, local drivers, upstream license and tested component lock. The first build needs access to Espressif's component registry. [Pinned native example](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf/01_lvgl_demo)

```sh
python3 scripts/start_project.py ./badge-app
cd badge-app
# In an activated ESP-IDF 5.5.4 environment
idf.py build
```

The CMake project selects `esp32s3`. Its defaults select 16 MiB flash, octal PSRAM at 80 MHz and a single large app partition. The IDF 5.5 lock uses absolute paths for two local drivers. To reproduce the host build on macOS or Linux, run this inside the generated project so those paths also resolve inside the container.

```sh
docker run --rm -v "$PWD:$PWD" -w "$PWD" \
  espressif/idf:v5.5.4@sha256:f3bc9daebfd8cb4e0afbdced7caac4431c7a862326a5e5587d65c31439549bb5 idf.py build
```

The vendor pins `esp_codec_dev` 1.5.5. The registry reports that release as yanked for a build failure. The display starter compiled with it. Recheck both microphone channels and playback when changing the codec version. [Example manifest](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf/01_lvgl_demo/main/idf_component.yml)

For a new UI, call `bsp_display_start()`, acquire the display lock, create the widgets, unlock, then call `bsp_display_show()` for the first frame. For another peripheral, use the corresponding complete project under `examples/esp-idf`. Each carries its own components. [Native examples](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf)

## Arduino

Use Espressif's **ESP32S3 Dev Module**, Arduino-ESP32 **3.2.0**, 16 MB flash and OPI PSRAM for the reference board. Open the matching sketch under `examples/Arduino-V3.2.0/examples` and use `examples/Arduino-V3.2.0/libraries` from the same checkout. The display sketch and its configuration target LVGL **8.4.0**. Preserve any sketch-local driver tabs. For a first audio-output test, `03_audio_out_no_tf` plays from compiled data and requires only the speaker. [Arduino package](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/Arduino-V3.2.0) · [Vendor setup](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B/Arduino)

## USB and recovery

Use a data-capable Type-C cable. Identify the port by unplugging and reconnecting this badge. For an intended firmware installation, use the generated flash arguments via `idf.py -p PORT flash monitor` in the built project. The examples document 115200 baud. If connection fails, close other serial clients and hold BOOT through power-on, then release it. A normal power cycle with BOOT released returns to the app. On a configured badge, preserve any needed settings and badge artwork before replacing the partition layout. Waveshare's complete factory image restores its desktop and has its own flashing instructions. [Board FAQ](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B/FAQ) · [Factory image guide](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/firmware/README.md)
