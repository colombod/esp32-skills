# Choose an ESP32-S3 power mode

| What the application must do | Mode and firmware behavior |
| --- | --- |
| Render or process samples continuously | Keep the CPU active. Use dynamic frequency scaling when the minimum clock can still meet deadlines. Dim the LCD backlight or AMOLED independently. |
| Remain reachable over Wi-Fi with idle gaps | Use station modem sleep, for example `esp_wifi_set_ps(WIFI_PS_MIN_MODEM)`. For longer idle gaps, enable automatic light sleep with the Wi-Fi driver. Measure incoming message latency against the AP's DTIM interval. BLE connections likewise need controller-managed sleep. |
| Resume the current workflow after a short offline pause | Configure a wake source and call `esp_light_sleep_start()`. On success, execution continues after the call and ordinary RAM is available. Handle a rejected sleep request and examine the actual wake cause. Stop active radio stacks before entering explicit sleep. |
| Sample infrequently or wake for a user action | Save the minimum state, arm a wake source and call `esp_deep_sleep_start()`. The LX7s and digital peripherals power down. Wake starts a new boot. Recreate tasks, drivers, timers and connections. |
| Power off a board with a PMIC | Consult the board's PMIC and schematic. Cutting the S3 supply also cuts its RTC wake path. Determine which physical switch, charger event or external RTC can restore the supply. |

The hardware table shows which domains are powered in each mode. IDF selects the domains required by enabled wake sources. Start with its automatic domain policy. Forcing off a domain used by a pull resistor, retained state or ULP program can break wake. [Power domains, §10.4.1](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=555) · [Mode table 10-4](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=559) · [IDF 5.4.5 sleep APIs](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/sleep_modes.html)

## Dynamic frequency scaling and automatic light sleep

Enable `CONFIG_PM_ENABLE`. For automatic light sleep, also enable `CONFIG_FREERTOS_USE_TICKLESS_IDLE`. Configure `esp_pm_config_t` with a supported minimum and maximum CPU frequency and `light_sleep_enable`, then check the return from `esp_pm_configure()`. Event-driven tasks can block on queues until needed. A renderer waking every few milliseconds can consume nearly the entire available idle interval. Prebuilt Arduino cores inherit their IDF configuration. Inspect those flags before assuming an API call enables the feature.

The S3 provides `ESP_PM_CPU_FREQ_MAX`, `ESP_PM_APB_FREQ_MAX` and `ESP_PM_NO_LIGHT_SLEEP` locks. Check the driver's own lock before adding one. For a timing-sensitive transfer, acquire the needed lock before starting and release it on completion or failure. To debug a board that stays awake, inspect `esp_pm_dump_locks(stdout)`, enable `CONFIG_PM_PROFILING` for statistics, and inspect periodic timers. With automatic sleep, deferrable `esp_timer` callbacks can use `skip_unhandled_events` to avoid waking the system for every interval. [IDF 5.4.5 power management](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/power_management.html) · [ESP Timer](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/esp_timer.html)

## Decide what can wake the device

| Source | What to check |
| --- | --- |
| RTC timer | `esp_sleep_enable_timer_wakeup(5ULL * 1000000)` requests five seconds in microseconds. Accuracy depends on the selected slow clock. Works with both light and deep sleep and needs no external pin. |
| One or more external signals | EXT0 uses one RTC IO at a selected level. EXT1 can monitor multiple RTC IOs. On S3, GPIO0–21 have RTC IO capability. Check the actual package, chosen polarity, pull supply, pad ownership and strapping role. Use the IDF version's documented EXT1 mask and level mode. |
| Ordinary digital GPIO | For explicit light sleep, configure a level using `gpio_wakeup_enable()` and enable GPIO wake via `esp_sleep_enable_gpio_wakeup()`. Use the IDF deep-sleep wake sources and eligible pads when the digital domain powers down. |
| On-chip capacitive pad or ULP threshold | Use touchpad wake for electrodes connected to the S3 touch peripheral. A ULP program can monitor supported RTC-side inputs during deep sleep and wake the application when a condition is met. An external I²C touchscreen signals through its IRQ wiring. |

When reusing the same boot after light sleep, wake sources stay enabled until disabled. Read `esp_sleep_get_wakeup_cause()` and, for EXT1, `esp_sleep_get_ext1_wakeup_status()` before reconfiguring. Release any RTC pad hold or RTC routing the driver requires when returning to digital GPIO. [Wake sources, table 10-5 and notes](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=560) · [IDF wake configuration by source](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/sleep_modes.html#wakeup-sources)

## Can a tap wake the device?

On the **1.85B badge**, the CST816S touch interrupt goes to S3 GPIO4, an RTC-capable pad. This makes EXT0 or EXT1 a candidate. Power the touch controller and its pull supply through sleep, confirm its low-power gesture mode and observe IRQ polarity and duration during a tap. Arm a timer fallback while testing. Clear any stale interrupt before entry and wait for release where the controller holds the line. A line already at its wake level can cause an immediate wake loop. Measure tap-to-first-frame and verify whether the wake tap should also activate a control. [Badge schematic and pins](https://github.com/colombod/esp32-skills/blob/main/skills/waveshare-esp32-s3-touch-lcd-1-85b/references/board.md)

For the **AMOLED V2**, the PWR button operates the AXP2101. Decide whether the product needs a PMIC power-on, a sleep wake interrupt or a dark-screen UI action. For the **LCD knob**, the ring is a quadrature input. A deep-sleep wake indicates a level, while reliable direction decoding requires the sequence of transitions. If the first detent only wakes the UI, start decoding subsequent detents from the levels observed after wake. [V2 power and input](https://github.com/colombod/esp32-skills/tree/main/skills/waveshare-esp32-s3-touch-amoled-1-8-v2) · [LCD knob hardware](https://github.com/colombod/esp32-skills/blob/main/skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/board.md)

## Cross the deep-sleep boundary

Finish storage and DMA transactions, quiet peripherals, then stop radio services. Leave any wake sensor powered. Put a small validated value in retained RTC memory when needed. Write settings that must survive supply loss to flash and commit them before sleep. On the next boot, use the reset reason and wake cause to select the recovery path. Reinitialize the board's buses, panel, touch and audio in BSP order. Reopen settings and rejoin the network only when the workflow needs them. [Timer example and measurement procedure](verification.md)
