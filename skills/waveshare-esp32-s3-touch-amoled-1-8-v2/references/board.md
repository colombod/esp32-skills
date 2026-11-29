# Bring up the V2

Start with the manufacturer's V2 demo for the peripheral under investigation. Preserve a known-good lockfile and partition table when extending a working application. For a new project, check the current V2 schematic and pin definitions before configuring GPIO or selecting a panel driver. The generic screen-description paragraph on the vendor page also describes the older touch controller. [Waveshare wiki and resources](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)

| Subsystem | Design consequence | First useful check |
| --- | --- | --- |
| 368 × 448 AMOLED and CST820 touch | Keep panel rotation and the touch coordinate transform paired. A full RGB565 frame occupies 329,728 bytes. Bound the transfer buffers independently. | Draw distinct corner targets and verify their physical taps. A serial “UI ready” message establishes initialization. The normal USB console provides no screen mirror. |
| 16 MiB flash and 8 MiB octal PSRAM | Read the real partition map. Flash capacity, free PSRAM, contiguous internal heap and DMA-capable memory are separate budgets. | Capture image and partition sizes, largest free block by capability, and allocation results under peak load. Check the display and I²S driver's actual buffer requirements. |
| ES8311, microphone and speaker | Match sample rate, format, channels, slot width and buffer lifetime at the codec, I²S and network boundaries. Network writes and TLS handshakes belong off the audio and UI callbacks. | Start with local capture and local playback. Count missing input frames, playback underruns and queue high-water marks, then add Wi-Fi. Confirm sound at the speaker. |
| 2.4 GHz Wi-Fi | Joining a provisioning AP, saving credentials, station association, receiving an IP and reaching a gateway are distinct transitions. | Verify the station reconnects after cold boot and AP loss. To test saved settings, leave existing secrets blank under the app’s keep-existing contract and verify an actual reconnect. |
| BOOT and PWR | BOOT is GPIO0 and a reset strap. A held button across reset can select download mode. PWR is handled through the AXP2101 in the reference app. | Exercise press, release, hold at boot and warm restart separately. Release the boot strap before a normal reset. |
| AXP2101, USB power and optional cell | Distinguish VBUS present, battery present, charger state and failed PMIC read. USB power with an empty battery socket is a real operating state. | Exercise USB-only first. Return “unknown” after a bus error. Battery-only operation and charging need an attached compatible cell and their own observations. |
| QMI8658 IMU, PCF85063 RTC and TF slot | Budget their bus, storage or interrupt work only if the feature uses them. The RTC backup pad serves a different purpose from the main battery connector. | Start each peripheral with its matching vendor example before combining it with rendering or audio. |

For streaming audio, budget the producer and consumer independently and measure with the display and Wi-Fi active. [Streaming audio](voice.md)

## Known-good display and touch baseline

On one V2, Waveshare's unmodified `examples/esp-idf/00_bsp_quickstart` at commit `01fd320` passed with ESP-IDF 5.5.5 and Waveshare BSP 2.0.3. Open the example directory in an activated ESP-IDF PowerShell. Keep its target, PSRAM settings and partition table. [Pinned quickstart source](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/tree/01fd3200370a4417b257e8a4c185a04ef931342a/examples/esp-idf/00_bsp_quickstart)

1. Run `idf.py --version` and `idf.py build`.
2. Run `Get-PnpDevice -PresentOnly -Class Ports` and identify the physical board. When replacing firmware you need to recover, follow the [backup and identity checks](usb.md) first.
3. Close serial monitors. Run `idf.py -p COMx flash`, replacing `COMx` with the identified port. Check that esptool verifies each written image and completes its reset.

Leave the serial monitor closed for the first visual check. On the **ESP32-S3 AMOLED BSP** dashboard, drag the brightness slider and check that the displayed percentage and actual panel luminance both change. Both were observed on the tested unit. Its boot log identified the touch driver as `Touch CST816S 0x15 found`, the compatible driver path for the fitted CST820. For [bands during redraws](display-motion.md#display-transfers-under-radio-load) or a [dark screen after flashing](display-motion.md#dark-screen-after-a-flash), follow the corresponding field check.
