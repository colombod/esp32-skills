# Check the P4 knob on the bench

The packaged ESP-IDF 6.1 starter compiled to an app of 0xDF3C0 bytes. Its vendor partition table leaves about 13% of the 1 MiB app slot free, even on a board with 32 MiB of flash. Check the partition budget before adding fonts, media or another framework component. Physical input, brightness and radio operation require the corresponding board checks below.

Use the smallest example that can answer the question. The observations below are expected results for physical tests. Record what you saw alongside the image revision, plug orientation and battery configuration. [Native example index](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/tree/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf)

| Example | Observation |
| --- | --- |
| `01_system_info`, `11_display_touch` | The first reports flash, PSRAM and heap over serial. The second cycles red, green and blue, then draws dots at contact positions. Check center and four points inside the rim, then clear the dots. A correct RGB sequence checks the panel separately from touch alignment. |
| `07_limit_switches` | Turn five detents clockwise, then three counterclockwise. Expect increments only in the corresponding counter. If a reversal counts twice, log raw edges and settled transitions for each pin. The default example confirms the level 2 ms after the final edge. |
| `08_motor_drive` | Hold the on-screen vibration button, then release. Exercise a hold that exceeds the guard timeout. Check that the motor stops in both cases. The sample limits its maximum pulse to 500 ms. |
| `03_wifi`, `04_bluetooth`, `16_a2dp_sink` | First verify coprocessor initialization and scan completion. A completed Wi-Fi or BLE scan can find zero devices. For audio, connect a phone to the A2DP sink, play a known track, turn the ring and listen for the volume change. |
| `12_mic_spectrum`, `13_speaker_output` | Speak near each microphone and watch the spectrum. Play the standalone test tone through the speaker. Qualify full-duplex capture and echo handling separately if the app needs them. |
| `05_axp2101`, `09_rtc`, `10_qmi8658` | Use the read-only PMU example to compare USB-only with an installed cell. Check advancing time on the RTC and changing axes under tilt. The -EN units ship without a cell. |
| `06_sd_card`, `14_usb_display` | The card example writes, verifies and removes a temporary file before unmounting. The USB example needs the native plug orientation and a Windows host with the display driver. Verify a host image appears on the glass and touch reaches the host. |

For UI input changes, replay a ring reversal and a touch-release while focus is moving, then repeat on the knob. Keep the logical navigation result, the counted electrical detents and the felt motor pulse as distinct observations. [Direction switch demo](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/tree/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/07_limit_switches) · [Motor demo](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/tree/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/08_motor_drive)
