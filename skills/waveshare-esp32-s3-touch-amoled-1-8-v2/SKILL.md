---
name: waveshare-esp32-s3-touch-amoled-1-8-v2
description: Design, bring up and debug firmware for the Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 (CO5300 and CST820). Use for display and touch bring-up, AMOLED idle screen care, QMI8658 motion troubleshooting and RAM diagnostics, USB and battery telemetry, streaming voice, BOOT/PWR input, provisioning, firmware updates and Lean resource proofs.
---

# Waveshare ESP32-S3 Touch AMOLED 1.8 V2

Identify the revision from the rear label or a known working BSP before selecting drivers. V2 uses **CO5300 display and CST820 touch**. The V1 uses SH8601 and FT3168. The knob LCD is another board. The vendor page covers multiple revisions, so use its version notes and matching examples together. [Waveshare board wiki](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)

For ESP32-S3 core count, sleep and wake sources, memory or HTTPS OTA, use the [ESP32-S3 fundamentals skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-s3-fundamentals).

## Before writing firmware or running a board experiment

1. **Look up the hardware and software actually in use.** Record the board revision, `idf.py --version`, resolved component versions in `dependencies.lock` and relevant active `sdkconfig` settings. Fetch the current vendor revision notes and follow Resources to the schematic or chip datasheet for the question. For driver behavior, open the matching example and inspect the installed implementation in `managed_components/`. Search the exact register, Kconfig symbol or error text. Open upstream release notes or issues when the implementation and documentation disagree. Record the source URL and version or commit beside the finding. [Waveshare resources](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8/Resources-And-Documents) · [Vendor ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8/ESP-IDF)
2. **Predict the result before coding.** State what must hold, in which units, under which workload, and what observation would disprove it. For buffer bounds, event ordering or arithmetic, write the smallest useful Lean model, check the invariant, and run its boundary cases through the production C/C++ decision. For example, a repeated IMU timestamp must leave the gesture state unchanged. Carry assumptions about register behavior and sampling timing forward to a physical check. [Worked Lean proof and host comparison](references/verification.md)
3. **Choose the smallest board check that resolves the remaining uncertainty.** Name one change, the expected observation and the known-good configuration to return to. A memory model gives the byte count for a transfer. Measuring the largest DMA-capable block during a redraw shows whether the running workload can supply it. Check recovery and the intended device before a write. [USB and recovery checks](references/usb.md)

## Bring-up and troubleshooting

For a new V2, run the [vendor quickstart and brightness-slider check](references/board.md#known-good-display-and-touch-baseline) before adding peripherals. When extending a working build, keep its BSP version and resolved configuration, exercise one new peripheral, then repeat the same check under the intended concurrent load. For a regression, pick a symptom below and capture the suggested observation before changing firmware.

| Working on | Open first | Result to obtain |
| --- | --- | --- |
| Display, peripheral bring-up or Wi-Fi | [Board and bring-up](references/board.md) | A revision-matched baseline and the smallest physical observation that answers the question |
| Persistent status graphics, burn-in risk or a visibly awake idle screen | [AMOLED idle and wake checks](references/display-motion.md#protect-the-amoled-during-idle) | Verify the CO5300 brightness path, coverage of persistent UI and the first wake input |
| White bands during redraws or a dark AMOLED after flashing | [Transfer failures under load](references/display-motion.md#display-transfers-under-radio-load) or [dark screen after flashing](references/display-motion.md#dark-screen-after-a-flash) | Check the largest DMA allocation for banding. For a dark screen, isolate cable, monitor and reset transitions |
| Taps and swipes conflict across menus | [Touch navigation recipe](references/touch-navigation.md) | Map parent and sibling paths; separate touch navigation from IMU motion and explicit actions |
| Motion input is stuck or a replacement board needs checking before a wipe | [QMI8658 troubleshooting and RAM probe](references/imu-diagnostics.md) | Check timestamps, raw axes and self-test, then verify the existing app boots |
| AI voice streaming, silence, delayed replies or network stalls | [Streaming audio](references/voice.md) | Separate capture, transmission and playback, then measure latency and memory at peak load |
| Assigning BOOT/PWR shortcuts or reporting power | [Button and power behavior](references/buttons.md) | Preserve hardware recovery and prevent accidental actions during startup or a save |
| Building a web installer, updating a configured device, or designing phone and USB settings | [Installer and configuration design](references/setup.md) | A tested update path and one settings contract for both surfaces |
| Buffering, timing policy, UI state or memory fit | [Model before coding](references/verification.md) | An executable Lean invariant, implementation agreement and a budget split by memory capability |
| Browser backup, blank screen after reset, several USB devices or preserving settings | [USB diagnosis and release](references/usb.md) | Identify the correct board, locate the first failing boundary, and verify the installed result |

For private networking or a roaming device, use the [ESP32 Tailscale companion skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-tailscale). Use the audio and display checks above when measuring reconnects under load.

Run the included audio-buffer example on the host with `python3 scripts/check_audio_budget.py` from this skill directory. It needs Lean 4 and a C11 compiler, and never opens USB. Adapt its inputs and production function to the proposed feature. When a new result changes a design decision, record the board revision, build, host or browser, workload and measured outcome so the next agent can reproduce it.
