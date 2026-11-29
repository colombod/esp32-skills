# Ship a browser installer and settings that survive upgrades

Start with the board's actual flash layout, the versions people already have, and what they should keep. A factory install, an in-place application update, and a settings edit have different write scopes. Show separate entry points. A user picking a Wi-Fi network should stay in the running application throughout.

## Install and update

| Stage | Design for the user | Test before enabling writes |
| --- | --- | --- |
| Select | Serve the installer over HTTPS. Detect Web Serial and any file-save API the backup requires. Open the port chooser from a user gesture. Display a setup name or short hardware identifier and recheck identity when changing modes. | Connect two units with identical USB IDs. Select the second one. Simulate the port disappearing, returning with a new name, and a different unit returning. An ambiguous selection must never enable a write. |
| Preflight | Pin the image hash, supported chip/revisions, flash size, security mode, partition layout and compatible source images in a release manifest. Show the installed and proposed versions. Offer separate first-install instructions for a factory board. | Supply a wrong target, unknown layout, oversized image, tampered download and already-current image. Expect zero writes. |
| Backup | For an in-place upgrade, verify the full image against the chip and reopen the newly saved private file to check its digest. Bind this result to the physical device, the original flash digest and the candidate image. | Cancel the picker, interrupt the read, truncate the file and alter the board after backup. Flash must remain unavailable or require a fresh backup. For short frames use the [USB diagnostic](usb.md). |
| Write and verify | For an app-only update, check the identity and original digest again. Write the allowed app region, account for sector rounding, read the app back and compare the untouched ranges with the backup before reboot. Keep the plan single-use. | Disconnect during a simulated write. An uncertain write ends with recovery instructions and the verified backup. A failed read before any write can return the device to its original app. Exercise each exit separately. |
| Boot and publish | Require a fresh boot signal, the intended version, working touch, station reconnect and preserved effective settings. Pin the site, installer bundle and firmware digests for the release. | Test the deployed URL in its supported browser. A headless fake serial device catches logic regressions. One real-board full-size backup checks browser delivery. Compare the shipped download with what the deployed page serves. |

For a project with two OTA app slots and OTA data, use the ESP-IDF inactive-slot workflow and test first-boot validation and rollback when enabled. Read the actual partition table before offering rollback. A single-slot USB update needs its own verified recovery route. [Espressif OTA guide](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html) · [Web Serial guide](https://developer.chrome.com/docs/capabilities/serial)

## Configure over phone or USB

On the phone, let the display show how to join the temporary setup network with a Wi-Fi QR and a human-readable local address. Test with cellular data enabled and a phone that warns the setup AP has no Internet. On the desktop, use the running app's serial protocol with a displayed pairing code or password. Report the firmware's supported setup operations so an older unit can use the features it has. Release the reader and clear the pairing session when disconnecting or switching devices.

Use one device-side schema, validator, persistence path and redacted status response for both adapters. Apply a patch scoped to the submitted section. Pre-fill nonsecret values. Return presence flags for secrets. For an endpoint, network or account picker, identify the selection by its stable identifier when available, and confirm which device or service owns the change.

| User action or failure | Required observable result for this design |
| --- | --- |
| Save an unrelated setting with a blank secret | Keep the existing secret. Reopen the other setup surface and check presence. Verify its dependent operation still works. |
| Change network with a blank password | Reuse a saved password only for its matching SSID. Support manual SSID entry and open networks explicitly. A failed candidate join should leave a route back to setup and the known-good configuration. |
| Replace or intentionally remove a credential | Treat replacement and explicit clear as separate operations. Check acknowledgements and reboot persistence. Keep secrets out of browser storage, logs and URL parameters. |
| Lose an acknowledgement or receive a stale status | Reconnect, query effective state and reconcile before retrying. Correlate a Wi-Fi join with its request or generation. Report saved, associated, IP acquired, and service reachable separately. |
| Upgrade from a previous settings format | Seed a realistic older fixture. Verify each effective value privately before and after boot. If fallback reads are supported, distinguish a missing record from a corrupt record or read error. |
| Two surfaces save at once, or a write fails partway | Serialize updates or reject stale revisions. Commit related fields together using a versioned record or equivalent recovery design. Restart and verify one complete old or new configuration. |

Exercise both directions with a fake store first, then on hardware: save on phone, read on USB, change one field on USB, restart and reconnect using the saved network. Record equality or counts without exporting credentials.
