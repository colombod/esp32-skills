# Verify CPU configuration, timer wake and board power

Copy the [sleep probe](../examples/sleep_probe) to a fresh directory. Activate ESP-IDF **v6.1**. The example selects the P4 v3.x family with minimum revision v3.0. Check the physical chip revision against that build, or select the correct family in menuconfig before any installation.

```sh
idf.py set-target esp32p4
idf.py build
```

The default probe reads the target, SDK, silicon revision (major × 100 + minor), physical HP cores, scheduler cores, reset reason and largest free internal DMA and PSRAM blocks. PSRAM reads as zero when it has not been enabled and initialized. The LP core has no FreeRTOS application task count. To compare a one-core build, enable `CONFIG_FREERTOS_UNICORE` in a separate project copy.

To exercise sleep, enable **ESP32-P4 fundamentals probe → Run one timer light-sleep and deep-sleep cycle on power-up** in `idf.py menuconfig`, then build again. Use the board's verified USB install and recovery path on a development unit, or port the diagnostic into the existing BSP. A standalone probe has its own partition table. For the knob, use the CH343P/UART0 plug orientation to capture logs through sleep. [Knob USB and recovery](https://github.com/colombod/esp32-skills/blob/main/skills/waveshare-esp32-p4-knob-touch-amoled-1-75/references/setup.md)

| Check | Expected observation on hardware |
| --- | --- |
| Core count | A two-core scheduler reports `HP_cores=2 scheduler_cores=2`. A unicore scheduler reports `HP_cores=2 scheduler_cores=1`. |
| Light sleep | On power-on, the optional trial arms the RTC timer for about two seconds. The call returns to the same boot and prints elapsed microseconds. The probe checks the timer cause before continuing. |
| Deep sleep | After about five more seconds, startup runs again. `Deep wake: timer=1 marker_ok=1` checks both the timer wake bit and the retained value. The probe then stays awake. |

The probe sets no display, SDIO, PMIC or external GPIO state. A build proves the APIs link for the selected target. On a board, a timer-wake log tests the timer path. Qualify the actual product's wake gesture, radio reconnect and screen restore separately. [IDF sleep API](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/sleep_modes.html) · [P4 RTC timer](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=1568)

## Measure a complete usage cycle

1. Record the chip and board revisions, build, battery or USB source and current measurement point. For a battery-life claim, measure at the battery input and remove a parallel USB feed. A logging adapter or debugger can keep hardware powered.
2. Capture active rendering, dimmed idle, ordinary light sleep, deep sleep, wake, radio association and first useful action. Change one load at a time. On the knob, check AMOLED brightness, DSI supply, touch, amplifier, PMIC rails and the ESP32 companion alongside HP CPU activity.
3. Integrate current over the whole cycle and divide by cycle length. For example, a hypothetical 2 seconds at 120 mA and 58 seconds at 2 mA averages 5.93 mA. Use measured values, including reconnect peaks, when estimating runtime.
4. Record the actual wake cause and wake-to-ready latency for a short tap, held input, timer and cold power-on. If the indicator shows a successful wake while input or networking is still unavailable, record when the first interaction or request actually succeeds.
