# Add reversible Wi-Fi firmware updates

A first install, an update, and recovery write different things. Decide which applies before assembling anything. The native example here is for a **new 16 MiB Waveshare ESP32-S3-Knob-Touch-LCD-1.8**. A deployed device keeps its existing flash layout unless you qualify a separate USB migration.

## Start a new native project

From the skill directory, run `python3 scripts/start_project.py ../my-dial --with-ota`, then build that directory with ESP-IDF 5.3.2. The generator extracts the pinned Waveshare QSPI/touch demo, keeps the panel command table, uses the reviewed component lock, enables bootloader rollback and supplies an 8 KiB OTA metadata partition, two 4 MiB app slots, NVS and a data partition. For an existing app, copy the [knob_ota component](../assets/knob_ota) into its IDF components directory. Check its real layout and bootloader first. Its API expects exactly two OTA slots and a valid running app. Keep your own stable project name and set the IDF project version per release. [ESP-IDF OTA lifecycle](https://docs.espressif.com/projects/esp-idf/en/v5.3.2/esp32s3/api-reference/system/ota.html)

**First boot matters.** On the original dial the factory install displayed the correct picker and still reported an undefined OTA slot state. That dial could play while its first Wi-Fi update was ineligible. For the generated new layout, run this from the installed skill directory after building:

```sh
python3 scripts/first_install_kit.py /path/to/project/build /path/to/new-factory-kit
```

Point the USB installer at the **kit's** `flasher_args.json`. Stock `idf.py flash` still points to the build's **blank** OTA selector. The kit builder checks the compiled partition table, S3 images, rollback configuration, flash geometry and offsets. It copies the bootloader, table and app unchanged, seeds app0 as NEW in the initial selector, and emits a checksum for each image. This kit is exclusively for a backed-up factory device or fresh board using this layout. Applying its selector to an installed dial can discard the active slot selection. The first installation has no previous app to restore. [Factory test and original failure](https://github.com/colombod/dnd-companion/blob/v0.1.10/docs/FIRMWARE-UPDATES.md#factory-usb-qualification-for-015)

## Connect your product

1. **Boot check.** Initialize NVS without erasing it. Open the settings and data your product promises to retain. Pass the result to `knob_ota_boot_health(readable)` on startup. Define what a legitimate empty first installation looks like. A pending app marks itself valid after this check. A failed pending app requests rollback. A healthy ordinary startup stays on its current slot.
2. **Check.** Fetch a small manifest using certificate-verified HTTPS. Include your product and board ID, candidate version, exact byte count, SHA-256, immutable HTTPS image URL, release note and the source versions which passed restore testing. Reject other products and boards, an unqualified starting version, an older or equal candidate and an oversized image. An initialized system clock is needed for certificate validation. Share the result with the UI. Checking and declining leave flash alone. [Example of the manifest and admission rules](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/ota.cpp)
3. **Install.** Show the target version, size and release note. Freeze the approved offer. On explicit confirmation, give `knob_ota_download(url, &offer)` the version, byte count and 32 **binary** digest bytes. Run it in a single worker, serialized with restore and edits to settings. Use the IDF certificate bundle. The helper follows up to five HTTPS redirects, streams to the inactive slot, checks byte count and SHA-256, validates the image and its IDF product/version, commits a restore record to NVS, then selects the new slot. Restart only on success. A custom transport can use `begin/write/finish/abort` with the same checks. [Public API](../assets/knob_ota/include/knob_ota.h)
4. **Go back.** Show **Previous firmware** when `knob_ota_previous(version)` succeeds. On confirmation, call `knob_ota_restore()`. It rechecks the previous valid slot's address and digest, the running candidate's ELF identity and the bootloader's rollback eligibility. It can restore offline. Reusing the inactive slot for a later download can consume the older fallback. Display what is currently restorable. A full USB backup returns both app and data to an earlier point in time.

The generated app is the vendor display demo with the component available to call. Wire in your settings reader, release feed, confirmation UI and the boot-health call before distributing it. A SHA-256 in a trusted HTTPS manifest verifies the downloaded bytes. Products requiring publisher signatures or anti-rollback need their own provisioning and recovery design.

## Earn an OTA offer for one pair of releases

Start the download from the actual source firmware with the saved network and
party state the product promises to preserve. A destination fix cannot repair
the source updater before that fix downloads. In one trial, private-party
reconnection pulled the old updater away from internet Wi-Fi; temporarily
suspending party records allowed a bench update but did not qualify the normal
player route. Record such interventions explicitly and qualify the supported
route separately. When USB and Wi-Fi distribute one product release, verify
that both serve the same application bytes even though their packaging differs.

| Exercise | Required observation |
| --- | --- |
| Old code saves A → candidate reads A, saves B → old code restores and edits B → restart | Both readers preserve meaningful state across real writes. Use two independent records to reveal accidental global state. The reference host test once found a restored count of 3 when only 1 remained. |
| Wrong board, invalid digest, truncated response or connection lost mid-write | Running app still boots and shared data remain intact. No boot switch for a failed payload. |
| Candidate deliberately fails its health check | Old app returns without a button press. Preserve its reset/slot evidence. |
| Candidate boots healthy, Wi-Fi is removed, operator selects Previous firmware | Old build ID reappears and reads the candidate's last compatible save. Verify selected network and data after a fresh restart. |
| Actual production feed | Record both app identities, release hashes, slots, logical settings and file hashes. Compare USB-kit app bytes to OTA bytes. Put only qualified version pairs in an offer. |

From this installed skill, run `python3 -m unittest discover -s scripts/tests` to inject failures into the native OTA writer and exercise the factory-kit builder. Run `python3 scripts/feature_lab.py ota ../knob-lab` to replay release packaging and two real storage implementations on a computer. The bundled native component is a separate port of that lifecycle. A build, a host simulation, and a round trip on the board establish different things. The physical evidence belongs to the original application and stated release pair. [Verified public round trip](https://github.com/colombod/dnd-companion/releases/tag/v0.1.10)
