# ESP32 skills

Agent skills for developing and testing ESP32 firmware, with board guides and reusable networking workflows. Match the full model printed on your board before using its pin map, display driver or USB instructions.

| Device | Skill | Hardware documentation |
| --- | --- | --- |
| Waveshare ESP32-S3-Knob-Touch-LCD-1.8 | [Bring-up, round-screen graphics, USB identification and verification](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/SKILL.md) | [Waveshare board wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) |
| Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 | [Voice streaming, BOOT/PWR, phone and USB settings, verified firmware updates and Lean bounds](skills/waveshare-esp32-s3-touch-amoled-1-8-v2/SKILL.md) | [Waveshare board wiki](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) |
| Waveshare ESP32-S3-Touch-LCD-1.85B | [Round LCD badge, touch, dual microphones and battery gauge](skills/waveshare-esp32-s3-touch-lcd-1-85b/SKILL.md) | [Waveshare board guide](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B) |
| Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 (1.75X family) | [AMOLED knob, direction switches, haptics, USB and wireless coprocessor](skills/waveshare-esp32-p4-knob-touch-amoled-1-75/SKILL.md) | [Waveshare family guide](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X) |

## ESP32-S3 fundamentals

Use [ESP32-S3 fundamentals](skills/esp32-s3-fundamentals/SKILL.md) with any of the three S3 board guides for dual-core scheduling, memory, peripherals and battery-powered firmware. Follow the [timer-wake probe](skills/esp32-s3-fundamentals/references/verification.md) to check deep sleep or the [HTTPS OTA walkthrough](skills/esp32-s3-fundamentals/references/ota.md) for a first USB install, over-the-air update and rollback on ESP-IDF 5.4.5.

## ESP32-P4 fundamentals

Use [ESP32-P4 fundamentals](skills/esp32-p4-fundamentals/SKILL.md) for HP and LP cores, memory and DMA, multimedia peripherals and power management. The [wake-input guide](skills/esp32-p4-fundamentals/references/sleep-and-power.md) traces the knob's ring, touch and RTC signals. The [HTTPS OTA walkthrough](skills/esp32-p4-fundamentals/references/ota.md) builds a P4 updater that uses the knob's SDIO radio and a candidate that can exercise rollback on ESP-IDF 6.1.

## Cross-board design verification

[Embedded design proofs](skills/embedded-design-proofs/SKILL.md) walks from an acceptance trace to a Lean theorem, a host replay and a physical test. Start with its runnable power-loss example before designing a durable selection or retry protocol.

## Display care

Use [AMOLED screen care](skills/amoled-screen-care/SKILL.md) for emissive displays. It covers fixed HUD elements, visibly awake idle scenes and safe wake. Its frame checker locates pixels that stay bright throughout an animation. For the round Waveshare knob, start with [IPS retention and backlight control](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/power.md#protect-a-static-round-screen).

## Cross-board networking

[ESP32 Tailscale](skills/esp32-tailscale/SKILL.md) covers access through a subnet router, an application gateway, or a native client for a roaming board. Use it alongside the matching hardware skill. For a handheld AI app, follow the [hotspot-to-home model walkthrough](skills/esp32-tailscale/references/home-inference.md).

## Install in your project

From your firmware project, run the command for the skill you need. The CLI lets you choose your coding agent.

```sh
# ESP32-S3 chip features, power and OTA
npx skills add colombod/esp32-skills --skill esp32-s3-fundamentals

# ESP32-P4 chip features, power and OTA
npx skills add colombod/esp32-skills --skill esp32-p4-fundamentals

# Knob Touch LCD
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-knob-touch-lcd-1-8

# Touch AMOLED V2
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-touch-amoled-1-8-v2

# 1.85B touch LCD badge
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-touch-lcd-1-85b

# P4 knob with 1.75-inch AMOLED
npx skills add colombod/esp32-skills --skill waveshare-esp32-p4-knob-touch-amoled-1-75

# OLED / AMOLED screen care across boards
npx skills add colombod/esp32-skills --skill amoled-screen-care

# Tailscale networking across boards
npx skills add colombod/esp32-skills --skill esp32-tailscale
```

To see the available devices before installing one, run `npx skills add colombod/esp32-skills --list`. For CLI prerequisites and agent options, see the [skills CLI](https://github.com/vercel-labs/skills).

## What you can reuse on the 1.8-inch knob

- **A native starting project.** Generate the manufacturer's display/touch sample with its panel commands intact, reproducible driver versions and matching 16 MiB settings. [Build recipe](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/board.md)
- **Character and landing screens composed for the circle.** Keep the portrait central, fit the name and classes on surrounding arcs, and give status and actions their own rim regions. Follow the worked picker-to-character layout, fictional schematic and production references. [Round layout guide](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/round-layout.md)
- **Opt-in OTA with a return path.** Add a native component for verified HTTPS streaming, two app slots and a saved previous-image identity. Use the first-install and rollback checks before enabling an update in your product. [OTA guide](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/ota.md)
- **Find and configure the right dial.** Reuse the browser adapter for HTTP or Web Serial, unit identification and a haptic “Pulse this dial” action. Follow the two-QR phone flow, USB-C orientation check and saved-network lifecycle. [Setup](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/setup.md) · [USB and haptics](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/usb.md)
- **Regression tests you can run without a board.** Replay mixed USB devices and settings changes, missed acknowledgements, a candidate writing saved data before rollback, and timing-sensitive touch input. [Session lessons and their regression checks](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/field-notes.md)

Try asking “Start an ESP-IDF app for my knob with two OTA slots. Show me where to connect my own update feed and test how the browser identifies a second dial before we plug anything in.”

For the AMOLED V2, try “Use $waveshare-esp32-s3-touch-amoled-1-8-v2 to budget my audio queue and display buffers before coding, then show me how to check touch latency during Wi-Fi reconnect.” For a failed update, ask it to compare a captured public flash frame with the expected bytes before another hardware attempt.

Community contributions are welcome. Give each board a folder named for its manufacturer and full model, with the decimal point normalized to a hyphen. Include the manufacturer's hardware reference and distinguish your measurements from published specifications. [MIT license](LICENSE)
