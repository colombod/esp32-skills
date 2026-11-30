# Diagnose USB at the first failing boundary

For sensor checks on a configured replacement V2, the [RAM probe](imu-diagnostics.md#test-a-replacement-from-ram) can exercise the accelerometer before any flash write.

**Identify the board.** Multiple ESP32-S3 units can have the same USB vendor/product ID. Match the setup name or hardware MAC to the intended physical device. On older firmware with no identity command, unplug just that unit, observe its disappearance, reconnect to the same socket and require a unique returning port. Check the ROM identity again before updating. Port numbers and a previous browser permission alone do not identify the board.

**Preserve recovery.** For an authorized update of an already configured board, inspect the real layout, image, security mode and flash size. For a 16 MiB unencrypted layout, check that both the running image and partition table are among those the updater can preserve. Write a new private backup, compare its contents with a checksum calculated by the chip and reopen the file to verify its SHA-256. Raw flash contains credentials. Keep images and logs containing secrets out of Git and browser telemetry. Separately qualify a factory install or an encrypted board.

| Symptom | Discriminating check | Action supported by the result |
| --- | --- | --- |
| Read times out or returns a short frame | Read a known public range. Tap the sole Web Serial reader **before** SLIP decoding. Retain chunk boundaries and the partial tail. Independently decode the capture and compare it with the reference at the exact address. | If raw delivery is intact, repair the parser. If both decoders agree on a missing span, changing the decoder, increasing a timeout, or lowering a packet size alone cannot reconstruct it. Use an addressed read and verify the bytes. |
| Blank screen and Wi-Fi absent immediately after a read | Check whether the selected board is still in download mode. Distinguish “port reopened” from a fresh application boot after reset. | Following a read-only operation, release BOOT, perform the revision-appropriate normal reset and look for a **new** application-ready log. Then verify Wi-Fi and tap a visible control. Following an uncertain write, preserve the backup and inspect what was written before any retry. |
| A setting appears lost after reboot | Compare the pre-flash image to unaffected flash **before** reboot. After boot, compare active application namespace/key values privately. | NVS can change internally during normal operation. Check the effective settings and a real reconnect. Report counts or equality without printing values. |
| Local tests pass but a published installer fails | Run the actual published URL in the intended browser on the named board. Verify the deployed firmware digest and downloaded installer archive. | Keep flash disabled until backup verification succeeds. Test cancellation and recovery separately from the successful write. Link users to the qualified installer when an older archive remains available. |

## Compare an actual failing frame offline

On a public region, wrap the existing stream reader once. Immediately after its native `read()` resolves, copy each unchanged `value` and record its length before forwarding it to the original transport. Keep capture enabled until failure or completion. Reassemble across Web Serial chunks, starting at the READ_FLASH command response. Exclude that command acknowledgement, count data frames from the requested start address, and keep the raw SLIP delimiters and escapes. Save any unfinished tail separately. Avoid opening a second reader or collecting credential-bearing sectors.

Run the included [frame comparator](../scripts/compare_slip.py) on **one data frame**. For example, frame 52 of a read starting at the application image corresponds to file offset `51 × 4096 = 0x33000`. With the app at flash address `0x10000`, the corresponding device address is `0x43000`.

```sh
python3 scripts/compare_slip.py public-app.bin frame-52.slip --offset 0x33000 --length 4096
```

It reports offsets and lengths, returns zero for an exact match and exits nonzero for a mismatch or incomplete frame. A matching capture size alone cannot establish byte equality. If the captured input already differs from the reference, preserve that failing example and choose a transport change with a measurable prediction before another full-board run.

## A known-good route for this board

On a V2 in Edge on macOS, a streamed read returned 3,447 bytes of a 4,096-byte frame. Comparison at flash address `0x43000` showed a contiguous 649-byte gap already present at Web Serial delivery. Smaller frames and an upgraded library still failed on this setup. The precise layer below the browser API was undetermined. A native-tool backup succeeding did not qualify the browser path.

The working installer used the S3 ROM’s `ESP_READ_FLASH_SLOW` (`0x0e`) with explicit address and length. The ROM returns a 64-byte data field even for a shorter final request. It verified each 64 KiB range against the device MD5, the complete image against the device, then reread the saved file for SHA-256. Bounded retries were confined to reads. The full 16 MiB passed in local Edge and again from the live Pages site. Use this as a fallback when qualifying a browser transport for the S3. [Espressif serial protocol](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/serial-protocol.html)

For an application-only upgrade, obtain its offset and extent from the recognized partition layout. Check the published image digest, write once, read the app back, compare surrounding flash, then restart. Qualify the new version, the actual touchscreen, station IP and saved settings as separate observations.
