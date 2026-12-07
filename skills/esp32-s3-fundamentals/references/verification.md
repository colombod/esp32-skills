# Verify cores, wake and board current

Copy the [sleep probe project](../examples/sleep_probe) to a scratch directory. With the ESP-IDF v5.4.5 environment active, run these commands in the copy. The default build only reports the target, IDF version, hardware and scheduler core counts, reset reason and largest free internal DMA and PSRAM blocks. Zero PSRAM can also mean the build has no PSRAM support enabled.

```sh
idf.py set-target esp32s3
idf.py build
```

To exercise the timer, run `idf.py menuconfig` and enable **ESP32-S3 fundamentals probe → Run one timer light-sleep and deep-sleep cycle on power-up**. Rebuild. On a board designated for this test, use its established serial port, flash layout and recovery procedure. For an existing product, integrate the diagnostic into its own firmware if you need to retain its BSP, partitions and stored state. Native USB can disappear during sleep. A separate UART capture can keep the wake logs visible.

| Observation | Expected behavior |
| --- | --- |
| Power-on | A standard dual-core build reports `chip_cores=2 scheduler_cores=2`. A unicore build reports `2` and `1`. The trial runs once on a power-on reset. |
| Light-sleep timer | About two seconds later, the call returns and reports elapsed microseconds. The program checks that the timer woke it before proceeding. |
| Deep-sleep timer | About five seconds later, the startup log appears again. `Deep wake: timer=1 marker_ok=1` verifies the wake cause and retained value. The probe stays awake for inspection. |

An unexpected reset reason, a missing wake log or a failed marker check changes the diagnosis. Check the power rail, reset source and console separately. The probe configures no board GPIOs. Qualify touch, radio, display and audio wake with the product firmware. [IDF v5.4.5 sleep APIs](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/sleep_modes.html)

## Measure the board as used

1. Identify the board revision, firmware, power source and measurement point. Put an instrument with sufficient range and sample rate in the supply path. For a battery-use claim, measure at the battery input and remove any parallel USB feed. Characterize USB-powered operation separately if it matters.
2. Record active, display-dimmed, radio-connected idle, explicit light-sleep and deep-sleep intervals as applicable. Change one load at a time. Record panel or backlight state, audio amp, sensors, external pull-ups, companion chips and regulator rails. These can draw current while the S3 sleeps.
3. Capture the whole cycle, including boot, screen restore, radio association and first useful action. Measure time and charge per cycle. For example, one second at 100 mA followed by 59 seconds at 1 mA averages 2.65 mA. Those numbers illustrate the arithmetic. Replace them with a measured trace for a battery estimate.
4. Test the configured wake source repeatedly, including a held button, a quick tap and a cold power-on. Record wake cause, wake-to-ready time and the first user-visible action. A datasheet sleep current is measured under its stated chip-level conditions. Report your board result with its own conditions. [S3 datasheet](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf)
