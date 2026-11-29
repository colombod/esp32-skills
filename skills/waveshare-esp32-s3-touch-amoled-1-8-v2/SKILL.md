---
name: waveshare-esp32-s3-touch-amoled-1-8-v2
description: Design, bring up and debug firmware for the Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 (CO5300 and CST820). Use for board bring-up, streaming voice and bounded buffers, BOOT/PWR input, phone or Web Serial provisioning, backup-first web installers, firmware updates and Lean resource proofs on this board.
---

# Waveshare ESP32-S3 Touch AMOLED 1.8 V2

Identify the revision from the rear label or a known working BSP before selecting drivers. V2 uses **CO5300 display and CST820 touch**. The V1 uses SH8601 and FT3168. The knob LCD is another board. The vendor page covers multiple revisions, so use its version notes and matching examples together. [Waveshare board wiki](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)

Start with the user-visible result. For “keep touch responsive while audio streams,” choose a touch-latency target with the user’s workload, budget the concurrently live buffers, and measure touch while the radio and codec are active. For “recover my configured board,” start with device identity and an intact private backup.

| Working on | Open first | Result to obtain |
| --- | --- | --- |
| Display, peripheral bring-up or Wi-Fi | [Board and bring-up](references/board.md) | A revision-matched baseline and the smallest physical observation that answers the question |
| AI voice streaming, silence, delayed replies or network stalls | [Streaming audio](references/voice.md) | Separate capture, transmission and playback, then measure latency and memory at peak load |
| Assigning BOOT/PWR shortcuts or reporting power | [Button and power behavior](references/buttons.md) | Preserve hardware recovery and prevent accidental actions during startup or a save |
| Building a web installer, updating a configured device, or designing phone and USB settings | [Installer and configuration design](references/setup.md) | A tested update path and one settings contract for both surfaces |
| Buffering, timing policy, UI state or memory fit | [Model before coding](references/verification.md) | An executable Lean invariant, implementation agreement and a budget split by memory capability |
| Browser backup, blank screen after reset, several USB devices or preserving settings | [USB diagnosis and release](references/usb.md) | Identify the correct board, locate the first failing boundary, and verify the installed result |

For private networking or a roaming device, use the [ESP32 Tailscale companion skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-tailscale). Use the audio and display checks above when measuring reconnects under load.

Run the included audio-buffer example on the host with `python3 scripts/check_audio_budget.py` from this skill directory. It needs Lean 4 and a C11 compiler, and never opens USB. Adapt its inputs and production function to the proposed feature. When a new result changes a design decision, record the board revision, build, host or browser, workload and measured outcome so the next agent can reproduce it.
