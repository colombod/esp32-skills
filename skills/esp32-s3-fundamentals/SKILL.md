---
name: esp32-s3-fundamentals
description: Use for ESP32-S3 chip architecture, FreeRTOS core count, memory and DMA, peripheral selection, deep sleep, wake sources and power management across development boards. Covers ESP-IDF 5.4.5 HTTPS OTA setup, rollback and a timer-wake probe.
---

# ESP32-S3 fundamentals

Start with the application's target (`CONFIG_IDF_TARGET`), ESP-IDF version and board revision. On the three S3 boards in this repository, the application runs on two Xtensa LX7 cores unless the scheduler is configured for one. Select a board guide before assigning pins or changing power rails. [Processor and memory guide](references/architecture.md)

| Firmware question | Where to start |
| --- | --- |
| Would a second core, PSRAM or DMA help this workload? | Identify what is blocking and which memory the driver can use. [Cores, scheduling and memory](references/architecture.md) |
| Can the device stay connected, resume quickly, or run for hours between samples? | Choose a mode from the required wake event, state to preserve and reconnect cost. [Sleep and power management](references/sleep-and-power.md) |
| Can this button, ring or touchscreen wake the board? | Follow the signal from the touch controller to an eligible pad and check which rails stay powered. [Worked wake-input example](references/sleep-and-power.md#can-a-tap-wake-the-device) |
| Which peripheral can generate, capture or move this signal? | Match the electrical interface and timing requirements to a hardware block. [Peripheral choices and manual chapters](references/peripherals.md) |
| How do I deliver a firmware update over Wi-Fi? | Set up the flash slots and HTTPS endpoint, install the initial updater, then qualify the candidate and rollback. [OTA setup and use](references/ota.md) |
| How can I verify the hardware core count, a deep-sleep restart or the board's idle current? | Build the diagnostic, enable the timer trial if needed, then measure the complete board. [Probe and bench procedure](references/verification.md) |

The page links refer to the **ESP32-S3 Technical Reference Manual v1.2** supplied by Waveshare. Use it for hardware behavior. The software baseline here is **ESP-IDF v5.4.5 for ESP32-S3**. Check a board project's pinned release before changing an API or configuration value. For an Arduino sketch, check its bundled IDF version and board settings before reusing an IDF call. Deep-sleep wake runs Arduino startup and `setup()` again. [S3 technical reference manual](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf) · [ESP-IDF v5.4.5 programming guide](https://documentation.espressif.com/esp-idf/en/v5.4.5/esp32s3/index.html) · [v5.4.5 API reference index](https://documentation.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/index.html?title=ESP-IDF%20User%20Guide%20for%20ESP32-S3%2C%20SDK%20v5.4.5)

## Match the board

| Model | Board detail that changes the design |
| --- | --- |
| [ESP32-S3-Knob-Touch-LCD-1.8](https://github.com/colombod/esp32-skills/tree/main/skills/waveshare-esp32-s3-knob-touch-lcd-1-8) | LCD backlight, rotary encoder and a second ESP32. Its voltage divider can see the USB-powered rail. |
| [ESP32-S3-Touch-AMOLED-1.8 V2](https://github.com/colombod/esp32-skills/tree/main/skills/waveshare-esp32-s3-touch-amoled-1-8-v2) | AMOLED brightness and the AXP2101 power button each have their own control path. |
| [ESP32-S3-Touch-LCD-1.85B](https://github.com/colombod/esp32-skills/tree/main/skills/waveshare-esp32-s3-touch-lcd-1-85b) | The touch IRQ reaches S3 GPIO4. The LCD backlight, speaker amplifier and fuel gauge are separate loads. |
