# Badge wiring and driver choices

The ESP32-S3R8 has 8 MiB octal PSRAM and this board adds 16 MiB flash. The S3 handles 2.4 GHz Wi-Fi, BLE and the native USB connection. GPIO numbers below refer to the S3. Match the connector signals to the schematic when using the expansion headers. [Rev 1.1 schematic](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/hardware/ESP32-S3-Touch-LCD-1.85B%20Rev1.1.pdf) · [BSP pin definitions](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf/01_lvgl_demo/components/esp32_s3_touch_lcd_1_85B/include/bsp/esp32_s3_touch_lcd_1_85B.h)

| Function | Board connection |
| --- | --- |
| ST77916 LCD | QSPI clock 40, CS 21, D0/D1/D2/D3 on 46/45/42/41, reset 3, PWM backlight 5 |
| Shared I²C | SDA 11, SCL 10, also routed to the I²C header. Share one bus instance between touch, sensors and codecs. |
| CST816S touch | Address `0x15`, reset 1, interrupt 4 |
| QMI8658, PCF85063, BQ27220 | IMU `0x6B`, RTC `0x51` with interrupt 6, fuel gauge `0x55` |
| ES8311 playback and ES7210 microphone capture | Seven-bit addresses `0x18` and `0x40`. I²S MCLK 2, BCLK 48, WS 38, MCU data out 47, MCU data in 39. Speaker amplifier enable 9. |
| TF card | Four-bit SDMMC, CLK 15, CMD 14, D0/D1/D2/D3 on 16/17/12/13 |
| USB and UART | Native USB D− 19, D+ 20. The separate UART0 header exposes TX 43 and RX 44. |
| Buttons | BOOT on GPIO0 is active low and sampled at reset. PWR operates the power circuit. Use touch or a released-then-pressed BOOT for app input. |

**Codec addressing.** The hardware page labels `0x30` and `0x80` as seven-bit addresses. Those values include a left shift. For `Wire` or a seven-bit IDF probe, use the values in the table above. For the codec abstraction, retain its own address constants and let that driver perform the conversion. [ES8311 example header](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/Arduino-V3.2.0/examples/03_audio_out_no_tf/es8311.h) · [ES7210 example](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/Arduino-V3.2.0/examples/06_esp_sr/06_esp_sr.ino)

**Display bring-up.** The BSP reads the panel ID at a low clock rate, selects an initialization table, then uses its configured QSPI transfer speed. Keep that path when moving to a new UI. The example uses RGB565 with two internal 16-row draw buffers. At 360 pixels wide, each strip uses 11,520 bytes. A full frame uses 259,200 bytes. When a redraw fails under audio or Wi-Fi load, measure the largest available DMA-capable block as well as free PSRAM. [Panel and touch implementation](https://github.com/waveshareteam/ESP32-S3-Touch-LCD-1.85B/blob/5a98b8da1948340c07032a408ac0d93c47ca558f/examples/esp-idf/01_lvgl_demo/components/esp32_s3_touch_lcd_1_85B/esp32_s3_touch_lcd_1_85B.cpp)
