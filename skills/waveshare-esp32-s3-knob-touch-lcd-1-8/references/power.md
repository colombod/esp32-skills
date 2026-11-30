# Battery display and idle dimming

On the ESP32-S3-Knob-Touch-LCD-1.8, the S3 measures the **system rail** on GPIO1 through R62/R63, a 10 kΩ / 10 kΩ divider. Double the calibrated ADC millivolts. A USB supply can lift that same node toward 5 V. The S3 can also detect a native USB host. A wall charger and the opposite cable orientation can power the device without a host on the S3. There is no charger-state or fuel-gauge input on the S3. [Vendor wiki and ADC example](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) · [Exact-board schematic, sheet 4](https://files.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8/ESP32-S3-Knob-Touch-LCD-1.8-schematic.zip)

| Observation | Player-facing example | Firmware behavior |
| --- | --- | --- |
| USB host present or high supply rail | On charger | Exclude every such sample from the battery filter, including a cell-range reading while the USB host is present. Active charging, full charge and battery presence cannot be distinguished here. |
| Two settled battery-range samples | Battery ~80% | Average calibrated samples, then smooth successive readings. Use a curve for the installed cell chemistry. A typical single-cell Li-ion open-circuit curve gives a coarse estimate under load. Round visibly and characterize the actual pack for accuracy. |
| USB reconnect after a battery reading | On charger · Last on battery ~80% | Freeze the last battery estimate in RAM. Keep its historical label throughout charging. On a USB-only boot, offer “Unplug for level” until an unplugged sample exists. |
| Invalid or transitional rail | Reading battery / Power unclear | Clear the live filter. Wait for settled samples before displaying another estimate. Raw millivolts are useful in diagnostics. |

One implementation averages eight calibrated samples, tests every five seconds, treats a rail over 4.35 V as external, and accepts 2.80–4.25 V for a single-cell estimate with no host present. These thresholds are application choices. A wall supply that sags into the cell range is inherently ambiguous with only this input. Temperature, display duty and radio load affect the estimate. [Zephyr typical cell curve and original characterization reference](https://github.com/zephyrproject-rtos/zephyr/blob/main/include/zephyr/dt-bindings/battery/battery.h)

## Drive the physical backlight

Hold GPIO47 low at startup. Transfer the entire first frame, send display-on, then attach an available LEDC channel at the saved duty. On this S3, low-speed LEDC at 5 kHz with 8-bit resolution drove the reference LCD. With the timer configured this way, 60% duty read back as 154 counts, and 8% as 20. Store the chosen active level after adjustments settle. Idle dimming is temporary and should never overwrite that setting.

Count physical touch samples and encoder motion as activity. Network polling, display redraws and status requests must allow the timer to expire. Consume the waking contact until release and the tail of a waking spin until quiet so a finger over an action cannot commit it while restoring brightness. Use unsigned elapsed-time subtraction to survive the millisecond counter wrapping.

## Protect a static round screen

The 360 × 360 knob uses a backlit IPS LCD. A stationary high-contrast rim or portrait can leave an afterimage. GPIO47 PWM reduces backlight power, but the same picture can still drive the panel. For an idle dial that should look awake, cover the **entire face** with an opaque scene. Move a small luminous subject against a dark field and keep the old rim, labels and icons fully covered. A sparkle passing over the live sheet leaves those features in place. [Waveshare display specifications](https://www.waveshare.com/esp32-s3-knob-touch-lcd-1.8.htm) · [Sharp/NEC LCD guidance](https://business.sharpusa.com/Portals/0/downloads/Misc/24-7_operationalguidelines.pdf)

A development dial used a two-minute idle timeout, 8% backlight and a gold flare with three moving trails. Its LVGL renderer produced 192 distinct frames in 24 seconds. In the host test the hidden sheet changed during idle, the first input restored the page at its saved 20% brightness, and partial redraws matched full repaints. Only the old and new trail bounds were invalidated on ordinary animation frames. At an RGB channel threshold of 96/255, every frame had a highlight, zero visible pixels stayed bright for the entire loop, and the most frequently bright location crossed the threshold in 38 frames. These are example settings and host results. The flare's visibility on the physical dial, current draw and long-term retention remain unmeasured.

To reproduce the check in another app, render a high-contrast test page behind the saver, exercise a whole loop, and look for stationary features and old trails. Exercise the first touch over an action and a coasting wheel. On the dial, check idle visibility at table distance on battery and USB. On an emissive panel, use the [standalone AMOLED screen-care skill and frame checker](https://github.com/colombod/esp32-skills/tree/main/skills/amoled-screen-care) and the brightness controls for that board.

## Qualify it on a dial

1. Feed host fixtures for USB cold boot, wall power, invalid rail, battery, and USB reconnect. Assert that a 5 V reading never produces a fresh 100% battery value.
2. Identify the correct S3 port, preserve the user's data, then compare commanded duty with the LEDC register at each level. Let one real idle interval expire for a touch wake and a second for a spin wake. Verify that waking does not activate the touched control.
3. Disconnect USB with the battery attached and read the glass. USB telemetry disappears during this test. Reconnect to inspect the captured last estimate. Reboot and check that the saved brightness returns and any stale battery estimate clears.
4. To claim battery runtime or gauge accuracy, measure an actual discharge under a stated brightness and radio load. A framebuffer capture shows layout. The PWM register confirms the duty setting. Neither measures cell capacity.
