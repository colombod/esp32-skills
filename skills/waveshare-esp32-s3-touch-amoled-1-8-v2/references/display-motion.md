# V2 display and motion field checks

These observations come from one ESP32-S3-Touch-AMOLED-1.8 V2 running ESP-IDF 5.5.5, Waveshare BSP 2.0.3 and QMI8658 driver 2.0.0. Start from the [verified quickstart and slider check](board.md#known-good-display-and-touch-baseline) to isolate a change in application behavior.

## Display transfers under radio load

If white bands appear, compare a static screen with repeated redraws while the radio is active. On the tested V2, redraws during Wi-Fi scanning produced `setup_dma_priv_buffer: Failed to allocate priv TX buffer`, followed by `panel_co5300_draw_bitmap: send color data failed`. That sequence points to a failed pixel transfer. Retain the BSP's CO5300 gap and aligned update regions while testing buffer size. For a consistently displaced image on an idle board, check the corner targets and touch transform in the [bring-up guide](board.md).

At the native portrait width of 368 pixels, a 100-row RGB565 transfer can require a contiguous **73,600 bytes**. The working build set `CONFIG_BSP_DISPLAY_LVGL_BUF_HEIGHT=16`, which bounds one full-width transfer to **11,776 bytes**. Set the project default and update the active configuration for an existing build. Verify the resolved value in `build/config/sdkconfig.h`.

Measure `heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA)` with the display and radio active. After the first scan, this build logged 63,955 bytes of free internal heap and a largest DMA-capable block of 31,744 bytes. Subsequent scans completed without the transfer errors, and the operator confirmed a clear screen. These figures describe that workload. For a different application, repeat the measurement at peak load and select the ESP32-S3 documentation for the installed IDF version. [ESP-IDF 5.5.5 capability allocator](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/system/mem_alloc.html)

## Protect the AMOLED during idle

Confirm V2 on the rear label, then use the working BSP's CO5300 brightness path. Follow the [brightness-slider baseline](board.md#known-good-display-and-touch-baseline) and record the resolved BSP revision. GPIO47 backlight PWM belongs to the separate round IPS knob. This V2 has a 368 × 448 emissive display and uses capacitive touch and BOOT/PWR buttons. [Waveshare revision and panel specifications](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)

For an always-visible idle state, cover header, footer, icons and background with black and move a small dim cue across different panel locations. Preserve the user's active brightness. Let one ordinary touch restore the current page and consume that contact through release. Preserve the hardware power-button and boot-strap behaviors. Run the animation with the radio and any streaming audio active, then check idle readability and supply current on the actual board. The existing physical slider observation demonstrates brightness control only. The round LCD's flare, PWM readings and host timing do not qualify the AMOLED.

The [standalone AMOLED screen-care skill](https://github.com/colombod/esp32-skills/tree/main/skills/amoled-screen-care) includes an RGB24 loop checker for fixed bright content. Use this board's rectangular dimensions and the final composited output.

## Dark screen after a flash

After the flash tool finishes and verifies the writes, leave USB connected and the serial monitor closed. Observe the display. With a working battery attached, unplug USB and observe again **before pressing PWR**. Reconnect USB with the monitor still closed and test a visible control. On one V2 the image returned at unplug and remained visible after reconnect. The cause of that transition is unresolved. For a running-state capture on Windows, set DTR and RTS false before opening the port, read for a bounded interval and close it. Record any change at open or close. An intentional RTS pulse starts a separate boot test. [USB boot and recovery checks](usb.md)

If the app boots but the panel stays dark from cold start, inspect reset routing in the resolved BSP and the matching V2 schematic. BSP 2.0.3 sets `BSP_LCD_RST` to `GPIO_NUM_NC`. A working integration initialized the TCA9554 expander at `0x20` on the BSP I²C bus and sequenced its outputs before starting QSPI. Check which peripherals share those outputs before applying a reset sequence. [V2 panel-reset report and example sequence](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/issues/12)

## Motion samples and gestures

If touch works but motion input appears dead, slowly tilt the board while logging the three acceleration components, data-ready state and **three-byte sample timestamp**. On the tested V2, I²C reads succeeded while the reported magnitude stayed at 10.07 m/s² with zero vector change during movement.

If the timestamp advances while an axis stays at its digital limit, or if you need to qualify another board before wiping it, follow the [QMI8658 troubleshooting and RAM probe](imu-diagnostics.md).

1. Use the display BSP's I²C bus. The sensor answered at `0x6b` on this unit. After an MCU restart the IMU can remain powered in its previous mode.
2. The working initialization soft-reset the QMI8658 by writing `0xb0` to register `0x60`, waited 100 ms and set `CTRL1=0x40` for auto-increment with its low-byte-first reader. With the sensor idle, it selected ±8 g and 62.5 Hz, then enabled acceleration and converted readings to m/s². [QMI8658C datasheet](https://files.waveshare.com/wiki/common/QMI8658C_datasheet_rev_0.9.pdf)
3. Poll data-ready and the timestamp starting at `QMI8658_TIMESTAMP_L`. Advance gesture state only when data is ready, the timestamp has changed and the acceleration read succeeds. Keep bus I/O outside the LVGL lock. Repeat after a warm restart. Confirm advancing timestamps, a changing vector during tilt, and a recognized physical gesture.

For tilt, use gravity while the board is relatively still. Tilt each screen edge in turn and verify both axis signs. The QMI8658 gyroscope measures rotation rate. Absolute magnetic heading requires a magnetometer.

For shake detection, compare acceleration vectors as well as magnitude. A sideways impulse can keep the magnitude close to gravity. Detect release from consecutive fresh, quiet readings in the **new** resting orientation. Replay rest, sideways motion, duplicate timestamps and a tilted stop on the host. Check that one continuous gesture produces one start and one release. Then perform the sequence on the board while the UI redraws.

LVGL can call a draw callback several times per pose when using partial buffers. Update application state in the input handler and let the draw callback render that state. Invalidate the widget when its pose changes and pause its animation timer at rest. For a press-and-hold on moving content, hit-test the displayed geometry at press and retain that target until release.
