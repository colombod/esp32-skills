---
name: waveshare-esp32-p4-knob-touch-amoled-1-75
description: Build and debug firmware for the Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 family (1.75X documentation, S/B and S-EN/B-EN models). Use for CO5300 MIPI-DSI display, CST9217 touch, rotary direction switches, haptics, USB orientation and the ESP32 wireless coprocessor.
---

# Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75

Waveshare's **1.75X** documentation covers silver **S** and black **B** models, each also sold as **-EN** without the installed battery. All use the `esp32p4` application target. The 466 × 466 AMOLED and touch controller are attached to the P4. A second ESP32 supplies the radio. [Waveshare family and variants](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X)

For P4 core scheduling, sleep and wake sources, DMA memory or an HTTPS firmware update through this knob's SDIO companion, use the [ESP32-P4 fundamentals skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-p4-fundamentals).

| Task | First action |
| --- | --- |
| Start a native knob UI | From this skill directory run `python3 scripts/start_project.py /path/to/new-knob`. Build inside `new-knob/11_display_touch` with ESP-IDF 6.1. The adjacent `common` directory supplies the board configuration and must travel with the example. [Setup](references/setup.md) |
| Extend an Arduino sketch | Use the 3.3.12 board settings and bundled libraries, including the core-specific wireless archive for radio work. [Arduino settings](references/setup.md) |
| Read the ring, drive the motor or dim the AMOLED | Configure one active-low switch per direction. The factory UI uses rotation to move and a screen tap to confirm. Use the two motor outputs for bounded pulses and the CO5300 brightness method for idle dimming. [Board map](references/board.md) |
| Flash, debug missing logs or use the knob as a USB screen | Identify which interface enumerated. The plug orientation selects the CH343P serial bridge or P4 native high-speed USB. [USB setup](references/setup.md) |
| Test Wi-Fi, BLE, audio, power telemetry or a touch regression | Choose the vendor example and observed result for that subsystem. [Verification](references/verification.md) |

Where a working factory image is already present, use its existing apps for the initial observation. A hardware result should identify the variant, image, host interface, power source and observed response. [Factory documentation](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X/Instructions-For-Use)
