# Processors, memory and silicon revision

| Resource | Firmware decision |
| --- | --- |
| HP CPU | Two 32-bit RISC-V application cores, rated up to 400 MHz in the P4 series datasheet and TRM. Check the clock settings supported for the actual chip revision and SDK. Call `esp_chip_info(&chip)` and read `chip.cores` for the physical count and `configNUMBER_OF_CORES` for the FreeRTOS scheduler count. A unicore build schedules on one of the two. |
| LP CPU | A separate 32-bit RISC-V core rated up to 40 MHz. It can sample supported LP peripherals, exchange data with the HP application and request an HP wake. Code, clocks and accessible peripherals must survive the chosen power mode. |
| Board radio | The knob's ESP32-D0WD-V3 is a separate chip. It communicates with the P4 over SDIO. Its cores, memory and firmware are outside the P4 FreeRTOS scheduler. |

On a busy display/audio app, timestamp data arrival, submission, DMA completion and presentation. A second HP core can prepare a frame while a transfer runs, but pinning a task cannot shorten a saturated bus transfer. Use a queue or a mutex to protect shared resources across cores, a short ISR to signal work, and task affinity where measured latency warrants it. [HP CPU, ch. 2](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=70) · [LP CPU, ch. 5](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=635) · [System and memory, ch. 9](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=903) · [ESP-IDF FreeRTOS SMP](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/freertos_idf.html)

## Design an LP sampling job

For example, to wake the UI only after a sensor crosses a threshold, first trace the sensor to a bus and supply available in deep sleep. A sensor on an HP I²C bus may instead use a programmable onboard threshold and a wired LP-capable interrupt. Compare its draw and wake latency with periodic HP timer wakes.

To run LP firmware, enable `CONFIG_ULP_COPROC_ENABLED`, select the LP core, reserve memory for its code and data and embed the LP image with `ulp_embed_binary()`. From the HP application, use `ulp_lp_core_load_binary()` and `ulp_lp_core_run()` with the desired LP wake source. If the LP program must wake the HP application, arm `esp_sleep_enable_ulp_wakeup()` on the HP side and call `ulp_lp_core_wakeup_main_processor()` when the LP condition is met. Keep deep-sleep routines and data in LP memory. The optional HP SRAM placement for larger LP programs requires HP memory to stay powered. Use a sequence number or a mailbox protocol when exchanging samples across processors. [LP core programming](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/ulp-lp-core.html) · [LP mailbox, ch. 25](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=1890) · [IDF LP examples](https://github.com/espressif/esp-idf/tree/v6.1/examples/system/ulp/lp_core)

To exercise both toolchains without assigning a board pin, build the SDK's mailbox example in a scratch directory. Its component compiles the LP source and embeds it into the HP application. On hardware, the example's final sum checks that data reached the other core. [IDF v6.1 mailbox example](https://github.com/espressif/esp-idf/tree/v6.1/examples/system/ulp/lp_core/lp_mailbox)

```sh
lp_lab=$(mktemp -d)
cp -R "$IDF_PATH/examples/system/ulp/lp_core/lp_mailbox" "$lp_lab/"
cd "$lp_lab/lp_mailbox"
idf.py -DIDF_TARGET=esp32p4 build
```

## Place and size buffers

The chip includes 768 KiB HP L2 memory, 8 KiB HP scratchpad and 32 KiB LP SRAM. IDF reserves parts of these for code, stacks and system use. The knob's NRW32X package adds 32 MiB PSRAM, and its board has 32 MiB flash. Check the other board's part number and boot log before reusing this budget. [Internal memory, §9.3.2](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=907) · [External memory and cache, §9.3.3](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=911) · [P4 datasheet](https://documentation.espressif.com/esp32-p4_datasheet_en.pdf)

One 466 × 466 RGB565 frame takes 434,312 bytes. Two take 868,624 bytes before alignment or driver overhead. Decide whether the panel and driver require a full scanout buffer, or can accept strips, before choosing double buffering. Use the driver's allocator for its DMA alignment and memory-capability rules. Inspect `heap_caps_get_largest_free_block()` with the required caps during concurrent display, audio and network activity. A total free-heap reading can conceal a failed contiguous allocation.

When sharing cached PSRAM with DMA, determine who owns each buffer. Complete CPU writes before DMA reads and wait for transfer completion before reading, modifying or recycling it. Use driver-managed cache synchronization where provided. For raw buffers follow the alignment and direction requirements of `esp_cache_msync()`. [DMA address space, §9.3.4](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=913) · [IDF memory synchronization](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/mm_sync.html) · [Capability-based heap allocation](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/mem_alloc.html)

## Choose a compatible image

IDF 6.1 builds P4 revisions below v3.0 and v3.x as separate families. Its default minimum for the newer family is v3.1. The bundled examples select v3.0 as their minimum for the knob lab. Use the board's observed silicon revision and inspect the binary with `esptool --chip esp32p4 image-info APP.bin`. Check its minimum/maximum revision, product and flash layout before publishing an update. [IDF 6.1 P4 revision configuration](https://github.com/espressif/esp-idf/blob/v6.1/components/esp_hw_support/port/esp32p4/Kconfig.hw_support) · [ROM boot control, ch. 13](https://www.espressif.com/sites/default/files/documentation/esp32-p4_technical_reference_manual_en.pdf#page=1213)
