---
name: waveshare-esp32-s3-knob-touch-lcd-1-8
description: Use when developing for the Waveshare ESP32-S3-Knob-Touch-LCD-1.8, including ESP-IDF bring-up, round-screen layout and curved typography, touch and ring input, multi-dial BLE group design, battery estimation, LCD image retention and idle backlight dimming, USB identification, phone/browser setup, and reversible Wi-Fi OTA.
---

# Waveshare ESP32-S3-Knob-Touch-LCD-1.8

Match the model printed on the board. The dial-end USB-C orientation selects one of two processors. The 1.85-inch and AMOLED models use different hardware. Start with the user's feature and current firmware. Run the matching recipe on the host before asking for the board. Paths below are relative to this installed skill. [Waveshare board wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)

For ESP32-S3 core count, sleep and wake sources, memory or HTTPS OTA, use the [ESP32-S3 fundamentals skill](https://github.com/colombod/esp32-skills/tree/main/skills/esp32-s3-fundamentals).

| Next task | First useful action |
| --- | --- |
| Start a new native application | Run `python3 scripts/start_project.py /path/to/new-app`. Build the output with ESP-IDF 5.3.2. It contains the actual Waveshare display/touch BSP, locked components and corrected 16 MiB defaults. Use the existing project's qualified framework when extending an app. [Build and pin map](references/board.md) |
| Design a landing screen, character picker or profile | Read the [portrait-led round layout](references/round-layout.md) before drawing controls. Compose from the central subject outward: curved name and identity text, peripheral status and action arcs, and matching touch regions. Reuse the composition between selection and the active profile. Review short and long records at native size. |
| Offer Wi-Fi updates and a way back | For a new project add `--with-ota`. For an existing native app use the [OTA component](assets/knob_ota). Integrate a verified feed, on-dial confirmation, boot health and previous-version handling. Run `python3 -m unittest discover -s scripts/tests` for the OTA writer and first-install kit. Exercise old and new save readers before admitting an update pair. [OTA implementation and acceptance](references/ota.md) |
| Choose one of several ESPs or pulse the dial | Start with application identity. Offer a pulse on that selected session. For factory firmware use the cable observation, then an explicit processor probe. Run `node --test scripts/test_dial.mjs` for ambiguous replug and identity cases. [USB decision path](references/usb.md) |
| Set up Wi-Fi from a phone and desktop | Generate with `--with-setup` or copy the [native dispatcher](assets/knob_setup). Use an expiring AP, two QR steps and one settings service for both transports. Copy the [HTTP/Web Serial adapter](assets/web-setup/dial.mjs). Wire both to the same read/write operations. [Protocol, UI and reconnection](references/setup.md) |
| Show battery level, charger status or save display power | Read the [power and backlight recipe](references/power.md). Distinguish USB supply from battery samples, preserve a labeled last estimate through reconnect, and verify the backlight duty and wake gesture on the dial. |
| Reduce image retention or keep an idle dial visibly awake | Follow the [IPS screen-care recipe](references/power.md#protect-a-static-round-screen). Cover the fixed artwork, dim the backlight and consume the wake gesture. |
| Plan touchscreen navigation, gestures or menu dismissal | Use the [touch navigation recipe](references/touch-navigation.md). Map every parent and sibling, classify one contact once, and test a swipe that begins on a control. |
| Design discovery, saved groups or addressed actions between dials | Use the [multi-dial simulation recipe](references/grouped-dials.md). Start with two nearby groups sharing a member, then reproduce discovery and reconnect on the S3. |
| Diagnose a reconnect timeout or panic, or resume an interrupted multi-dial test | Use the [reconnect qualification recipe](references/reconnect-qualification.md). Separate request retries from transport teardown, retain diagnostics before restore, and check boot continuity alongside exact delivery. |
| Debug a screen, gesture, animation or algorithm | Measure separate flash, PSRAM and DMA allocations. Replay the raw input and compile the production handler on the host. For bounded mathematical properties run the bundled Lean/C++ reference, then measure on the glass. [Verification](references/verification.md) |

To inspect a proven implementation and replay its original host regressions, run `python3 scripts/feature_lab.py FEATURE /path/to/reference` with `ota`, `setup`, `identify`, `input` or `all`. Requires Git, plus Node 22+ for browser tests and a C++17 compiler for native tests. The script checks out fixed public revisions in a separate directory and uses synthetic data. Its first run needs the network or `--source /path/to/local/clone`. Use it as a porting reference for your own app.

When work resembles an earlier failure, consult the [field notes](references/field-notes.md). A useful new lesson includes a reproducible symptom, the change and the test that would have caught it. Keep build, host-fixture and physical results explicit.
