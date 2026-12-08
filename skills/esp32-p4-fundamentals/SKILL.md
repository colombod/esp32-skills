---
name: esp32-p4-fundamentals
description: Use for ESP32-P4 firmware architecture, HP and LP cores, FreeRTOS, memory and DMA, multimedia peripherals, sleep and wake sources, power measurement, and ESP-IDF HTTPS OTA with rollback. Includes a Waveshare knob example using its SDIO radio companion.
---

# ESP32-P4 fundamentals

Identify the application target, silicon revision, ESP-IDF release and board before choosing clock limits, wake pins, networking or an OTA image. The P4 runs FreeRTOS on its high-performance RISC-V cores. Its low-power core runs a separate program. Wireless requires a board-provided radio and transport. The Waveshare knob's pin map, rail sequencing and companion initialization are in its [board skill](https://github.com/colombod/esp32-skills/tree/main/skills/waveshare-esp32-p4-knob-touch-amoled-1-75).

| Firmware question | Start here |
| --- | --- |
| How many cores can run my application? Can I sample a sensor while they sleep? | Check hardware core count, scheduler configuration and LP memory placement. [Architecture and memory](references/architecture.md) |
| Can a ring turn, tap or timer wake the board? | Match the signal, pad, powered rail and sleep mode. [Sleep and power](references/sleep-and-power.md) |
| How should I move pixels, capture audio, read a card or bring up a network? | Select the peripheral and budget DMA buffers and shared resources. [Peripherals and connectivity](references/peripherals.md) |
| How do I measure current or check what survived deep sleep? | Build the GPIO-free timer probe, capture the restart and measure the whole board. [Probe and bench verification](references/verification.md) |
| How do I install firmware over Wi-Fi and recover a bad update? | Build the knob's factory updater and a P4 candidate. Exercise the HTTPS transfer, first-boot check and rollback. [OTA setup and use](references/ota.md) |

Page numbers in these guides refer to **ESP32-P4 Technical Reference Manual v1.0**. The software examples use **ESP-IDF v6.1**, the release used by the knob's native starter. In an Arduino project, check the core's bundled IDF release, selected P4 revision and partition scheme before reusing IDF calls. [P4 technical reference manual](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf) · [P4 series datasheet](https://documentation.espressif.com/esp32-p4_datasheet_en.pdf) · [P4 IDF v6.1 programming guide](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/index.html) · [API index](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/index.html)
