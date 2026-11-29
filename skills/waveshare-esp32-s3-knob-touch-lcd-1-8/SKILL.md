---
name: waveshare-esp32-s3-knob-touch-lcd-1-8
description: Bring up, design for, and debug the Waveshare ESP32-S3-Knob-Touch-LCD-1.8 round dial. Use for this exact dual-processor model, including USB orientation, firmware toolchain choice, constrained graphics and host-to-hardware verification.
---

# Waveshare ESP32-S3-Knob-Touch-LCD-1.8

Start with the full model name, the firmware already on the unit and the outcome the user wants to measure. The 1.85-inch and AMOLED models have different peripherals. The S3 owns the display in the workflow below. [Exact-board wiki and resources](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)

- **Starting firmware or changing a peripheral?** Use the vendor's matching ESP-IDF sample as the baseline for new native firmware. Preserve an existing qualified toolchain where it already drives this board. Record which demo, driver, configuration and partition table you actually built. [Board, toolchain and resource map](references/board.md)
- **Two ports, reversed cable, black screen, first install or update?** Identify the physical USB connection and processor before entering the bootloader. Keep backups and identity records local. [Cable, recovery and update workflow](references/usb.md)
- **Designing an interaction or algorithm?** Work out the flash, PSRAM and internal RAM costs separately. Use a small host model for bounded transitions, replay the same inputs through production code, then measure the remaining physical claims. [Host proofs, test fixtures and on-dial checks](references/verification.md)

For example, a proposal for a full-screen animation needs a pixel budget, a measured transfer time and a cold-start observation. A captured frame can establish what the renderer drew. Use the physical glass to check orientation, first-light noise and readability, and a person's hand to confirm a motor pulse. Cite the source, build ID and test method alongside each result. A request to design or run host tests leaves the device available to its owner.
