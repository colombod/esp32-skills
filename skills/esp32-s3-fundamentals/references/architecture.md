# Cores, scheduling and memory

The ESP32-S3 has two 32-bit Xtensa LX7 application cores running at up to 240 MHz. Its 128-bit vector instructions can accelerate kernels such as audio filtering. Both cores share application memory. The S3 also has integrated 2.4 GHz 802.11b/g/n Wi-Fi and Bluetooth LE. On the 1.8 LCD knob, Classic Bluetooth is provided by a separate ESP32-U4WDH.

For periodic sensing during deep sleep, choose either the ultra-low-power finite-state machine (ULP-FSM) or the ULP RISC-V engine. Load a separate program into RTC slow memory, choose an accessible RTC peripheral and set its sampling interval. A threshold crossing can wake the LX7s. Compare the energy used by periodic ULP samples with waking the application on a timer. [ULP hardware workflow, §2.4](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=298) · [ULP programming in IDF 5.4.5](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/ulp.html)

The FreeRTOS scheduler runs application tasks on the application CPUs. ULP programs and companion firmware have separate entry points. Read `esp_chip_info(&chip)` for physical core count, `configNUMBER_OF_CORES` for the scheduler count and the selected board's SDK configuration for clock speed. A dual-core S3 built with `CONFIG_FREERTOS_UNICORE=y` can correctly report two physical cores and one scheduler core. [S3 datasheet](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf) · [S3 vector instructions, ch. 1](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=36)

## Decide whether a second core helps

A full SPI transfer queue, an exhausted audio DMA ring and a CPU-bound filter need different fixes. Timestamp the producer, transfer completion and consumer. Give the display or shared bus one owner and use a queue to submit work. A second task can prepare the next strip while DMA transfers the first. Pin a task only when an affinity requirement or a latency measurement justifies it. Guard any CPU1-specific path when the scheduler has only one core.

On dual-core FreeRTOS, disabling interrupts on the current core leaves the other core running. Use a mutex for task-level shared state, a queue for ownership transfer, or a short `portMUX_TYPE` critical section for data shared with an ISR. Defer blocking I/O out of the ISR. IDF task-creation APIs express stack sizes in bytes. [ESP-IDF FreeRTOS and SMP](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/freertos_idf.html)

## Budget memory by use

| Memory | What belongs there |
| --- | --- |
| Internal SRAM | The S3 has 512 KiB on-chip SRAM shared across uses including instructions, data and system reservations. Check both available bytes and the largest contiguous block with the capabilities the driver requests. Each core sees the same application memory. |
| External PSRAM | Large assets, decoded images or queues where the driver permits external memory. Read the board's package, bus mode and actual boot log. DMA access depends on peripheral, alignment, cache handling and IDF version. Use the driver's buffer allocator where available. |
| RTC SRAM | The S3 has 8 KiB fast and 8 KiB slow RTC SRAM. A small scalar or structure in `RTC_DATA_ATTR` can survive deep sleep when its domain is retained. Store a version or validity marker and handle cold boot. |
| Flash | Executable image, partitions and durable data. Write infrequently changed settings to NVS and check `nvs_commit()`. An RTC-retained variable suits a count between timer wakes. A setting needed after battery removal belongs in nonvolatile storage. |

For example, a 360 × 360 RGB565 badge frame requires 259,200 bytes. Two 360 × 16 draw strips need 23,040 bytes total, with a contiguous 11,520-byte block per strip plus any alignment required by the driver. Inspect `heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT)` with the radio and audio running before choosing a strip height. Keep each buffer owned by DMA until its completion callback. [S3 memory map, ch. 4](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=385) · [RTC SRAM, table 10-3](https://files.waveshare.com/wiki/common/Esp32-s3_technical_reference_manual_en.pdf#page=558) · [Capability-based allocation](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/mem_alloc.html) · [NVS](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/storage/nvs_flash.html)
