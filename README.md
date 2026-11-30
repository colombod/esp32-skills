# ESP32 skills

Agent skills for developing and testing ESP32 firmware, with board guides and reusable networking workflows. Match the full model printed on your board before using its pin map, display driver or USB instructions.

| Device | Skill | Hardware documentation |
| --- | --- | --- |
| Waveshare ESP32-S3-Knob-Touch-LCD-1.8 | [Bring-up, round-screen graphics, USB identification and verification](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/SKILL.md) | [Waveshare board wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) |
| Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 | [Voice streaming, BOOT/PWR, phone and USB settings, verified firmware updates and Lean bounds](skills/waveshare-esp32-s3-touch-amoled-1-8-v2/SKILL.md) | [Waveshare board wiki](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) |

## Cross-board design verification

[Embedded design proofs](skills/embedded-design-proofs/SKILL.md) walks from an acceptance trace to a Lean theorem, a host replay and a physical test. Start with its runnable power-loss example before designing a durable selection or retry protocol.

## Display care

Use [AMOLED screen care](skills/amoled-screen-care/SKILL.md) for emissive displays. It covers fixed HUD elements, visibly awake idle scenes and safe wake. Its frame checker locates pixels that stay bright throughout an animation. For the round Waveshare knob, start with [IPS retention and backlight control](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/power.md#protect-a-static-round-screen).

## Cross-board networking

[ESP32 Tailscale](skills/esp32-tailscale/SKILL.md) covers access through a subnet router, an application gateway, or a native client for a roaming board. Use it alongside the matching hardware skill. For a handheld AI app, follow the [hotspot-to-home model walkthrough](skills/esp32-tailscale/references/home-inference.md).

## Install in your project

From your firmware project, run the command for the skill you need. The CLI lets you choose your coding agent.

```sh
# Knob Touch LCD
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-knob-touch-lcd-1-8

# Touch AMOLED V2
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-touch-amoled-1-8-v2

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
