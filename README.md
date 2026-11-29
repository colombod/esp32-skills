# ESP32 skills

Board-specific agent skills for developing and testing ESP32 firmware. Match the full model printed on your board before using its pin map, display driver or USB instructions.

| Device | Skill | Hardware documentation |
| --- | --- | --- |
| Waveshare ESP32-S3-Knob-Touch-LCD-1.8 | [Bring-up, round-screen graphics, USB identification and verification](skills/waveshare-esp32-s3-knob-touch-lcd-1-8/SKILL.md) | [Waveshare board wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) |
| Waveshare ESP32-S3-Touch-AMOLED-1.8 V2 | [Voice streaming, BOOT/PWR, phone and USB settings, verified firmware updates and Lean bounds](skills/waveshare-esp32-s3-touch-amoled-1-8-v2/SKILL.md) | [Waveshare board wiki](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8) |

## Install in your project

From your firmware project, run the command for your board. The CLI lets you choose your coding agent.

```sh
# Knob Touch LCD
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-knob-touch-lcd-1-8

# Touch AMOLED V2
npx skills add colombod/esp32-skills --skill waveshare-esp32-s3-touch-amoled-1-8-v2
```

To see the available devices before installing one, run `npx skills add colombod/esp32-skills --list`. For CLI prerequisites and agent options, see the [skills CLI](https://github.com/vercel-labs/skills).

Try asking “Use the Waveshare knob skill to check whether my animation fits in memory, identify the correct USB connection, and plan the first on-device test.” The included example runs on your computer without a dial.

For the AMOLED V2, try “Use $waveshare-esp32-s3-touch-amoled-1-8-v2 to budget my audio queue and display buffers before coding, then show me how to check touch latency during Wi-Fi reconnect.” For a failed update, ask it to compare a captured public flash frame with the expected bytes before another hardware attempt.

Community contributions are welcome. Give each board a folder named for its manufacturer and full model, with the decimal point normalized to a hyphen. Include the manufacturer's hardware reference and distinguish your measurements from published specifications. [MIT license](LICENSE)
