# P4 knob hardware

The ESP32-P4NRW32X has 32 MiB PSRAM and the board carries 32 MiB flash. Pin numbers below are on the P4. In a native build, inspect `managed_components/waveshare__waveshare_boards/boards/esp32_p4_knob_touch_amoled_1_75/` for the electrical configuration and panel setup. The starter locks that board pack to 0.2.0. [Board definition package](https://components.espressif.com/components/waveshare/waveshare_boards/versions/0.2.0) · [Vendor pin definitions](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/blob/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/arduino/libraries/board_config/pin_config.h)

| Function | Board connection and consequence |
| --- | --- |
| CO5300 AMOLED | One-lane MIPI-DSI, LDO channel 3 at 2.5 V for the PHY, reset 29. Retain the board's DSI power and timing setup. The BSP adjusts emitted brightness through `knob_board_display_brightness_set(percent)` (0–100). |
| CST9217 touch | Shared I²C SDA 7, SCL 8, seven-bit address `0x5A`. Interrupt 26 and reset 27 are active low. |
| Ring and motor | CW 20, CCW 21. Enable pull-ups and debounce each direction independently. Each switch closes once per detent. DRV8837 IN1 22 and IN2 23 drive haptics. The reference drives high/low for a pulse and low/low for idle. |
| Buttons | BOOT 35 is active low. PWR 2 reads high when pressed through an inverter and also operates the AXP2101 power input. Account for the hardware power action when handling a long press. |
| Audio | ES8389 codec `0x10`, ES7210 ADC `0x40`, both seven-bit. I²S MCLK 13, BCLK 12, WS 10, MCU out 9, MCU in 11. Speaker amp enable 53 is active high. MIC1/MIC2 feed the ADC. |
| Power, time and motion | AXP2101 PMU `0x34`, PCF85063 RTC `0x51` with IRQ 3, QMI8658 normally `0x6B` with IRQs 4/5. The vendor IMU demo also probes `0x6A`. All share the touch I²C bus. |
| TF card | SDMMC slot 0, CLK 43, CMD 44, D0–D3 on 39–42. The standalone card test acquires its I/O rail on LDO4. Coordinate rail ownership when integrating the wireless link. |
| Wireless | ESP32-D0WD-V3 handles 2.4 GHz Wi-Fi, Classic Bluetooth and BLE 4.2. Its SDIO link uses slot 1, CLK 18, CMD 19, D0–D3 on 14–17, enable 54 and BOOT 6. Use `common/knob_wireless` for the native Wi-Fi and BLE scan examples. |

Use the seven-bit addresses above for an I²C scan. The Board Manager device YAML stores shifted values for some drivers, including `0xB4` for touch. Preserve each API's address convention when porting. [Hardware connections](https://docs.waveshare.com/ESP32-P4-Knob-Touch-AMOLED-1.75X) · [Wireless transport configuration](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/blob/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/common/knob_wireless/sdkconfig.defaults.wireless)

For a persistent clock, status ring or fixed icon, lower panel brightness and give those pixels time off during idle. Exercise both ring and touch wake. If wake consumes the first event, verify it restores the saved brightness without moving focus or activating the item under the finger. [Board brightness implementation](https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75/blob/7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b/examples/esp-idf/common/knob_board/knob_board.c) · [AMOLED screen-care skill](https://github.com/colombod/esp32-skills/tree/main/skills/amoled-screen-care)
