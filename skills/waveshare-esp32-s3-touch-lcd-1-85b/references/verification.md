# Check the badge on the bench

The packaged ESP-IDF 5.5.4 starter compiled to an app of 0x9DF40 bytes, leaving about 58% of its 0x177000-byte app partition free. The physical touch count, backlight response and microphone playback still need observation on a badge.

Choose the row that exercises the feature in question. Record the board label, firmware revision, power source and actual result. The checks below describe expected observations from the vendor examples. [Example source and operating notes](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/tree/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf)

| Example | Observation and interpretation |
| --- | --- |
| `01_lvgl_demo` | Tap the central button twice and look for two increments. Drag the slider to both ends and watch the light level. If adding rotation, draw targets just inside the circle at 12, 3, 6 and 9 o'clock and verify the reported contact lands on each one. |
| `06_mic_test` | Observe both level meters, record a short phrase and play MIC1 and MIC2 separately through a connected speaker. The five-second recording lives in PSRAM. This tests local 16 kHz stereo PCM capture and playback. Echo cancellation and wake-word detection need their own end-to-end checks. |
| `03_qmi8658` | Read serial output while tilting and turning the badge. Expect gravity on the stationary accelerometer and changing gyro readings during the turn. The reported temperature is from the sensor die. |
| `04_pcf85063` | Read consecutive RTC timestamps, then restart with the RTC powered. Preserve a valid time by leaving `SET_TIME_ON_BOOT` false for normal use. |
| `05_bq27220` | Use the supplied 500 mAh cell for the factory-profile test. The BSP can program the gauge when its profile differs. For an unknown cell or a read-only inspection, use a read-only gauge path. USB-only operation can report 100% and battery present with an empty socket. |
| `02_sd_card` | Insert a writable FAT32 test card before boot. This example overwrites `/test.txt` on the card. Check write, readback and unmount in sequence. A restart repeats the test. |

The IMU, RTC and gauge examples report over serial and leave the LCD dark. When diagnosing a combined app, first reproduce the symptom with the relevant example, then repeat with the actual concurrent workload. [Vendor troubleshooting](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B/FAQ) · [Battery profile implementation](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf/05_bq27220/components/esp32_s3_touch_lcd_1_85B/bsp_board.cpp)
