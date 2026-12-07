---
name: waveshare-esp32-s3-touch-lcd-1-85b
description: Build and debug firmware for the Waveshare ESP32-S3-Touch-LCD-1.85B round badge, including the 1.85B-EN. Use for ESP-IDF or Arduino bring-up, ST77916 display, CST816S touch, dual microphones, speaker playback, battery gauge, RTC, IMU and TF storage.
---

# Waveshare ESP32-S3-Touch-LCD-1.85B

Look for the **1.85B** label before choosing the pin map. This badge pairs a 360 × 360 QSPI LCD with capacitive touch, a separate backlight and two microphones. Waveshare also sells a Touch-LCD-1.85, a 1.85C and a 1.8-inch rotary knob with their own board definitions. [Waveshare hardware guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B)

For ESP32-S3 core count, sleep and wake sources, memory or HTTPS OTA, use the [ESP32-S3 fundamentals skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-s3-fundamentals).

| Task | First action |
| --- | --- |
| Start a native badge app | From this skill directory run `python3 scripts/start_project.py /path/to/new-badge`. Build the generated project with ESP-IDF 5.5.4. Replace the widgets in `main/main.cpp` while retaining the BSP's panel identification and first-frame sequence. [Setup](references/setup.md) |
| Extend an Arduino sketch | Use the vendor's 3.2.0 example package and its bundled LVGL 8.4.0. The native starter uses LVGL 9.5.0. [Framework and library paths](references/setup.md) |
| Wire a peripheral or diagnose a dark screen | Check the shared I²C bus, seven-bit codec addresses, QSPI data order and backlight control. [Board map](references/board.md) |
| Distinguish a touch, microphone, storage or battery fault | Pick the smallest matching vendor example and check its physical output. The gauge and TF examples can write persistent data. [Verification by subsystem](references/verification.md) |

For an existing app, reproduce its current firmware and partition layout before importing code from the starter. For first contact with a working factory badge, its Display Test and Mic Test can exercise the glass and speaker before a firmware change. [Factory firmware guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B/Instructions-For-Use)
