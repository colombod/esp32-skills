# Set up and use HTTPS OTA on ESP32-S3

An app update needs three working pieces. The installed bootloader and partition table must support OTA, the running application must be able to fetch an update, and the candidate must decide whether it is healthy on its first boot. Ordinary application OTA writes an inactive app slot and the boot selection in `otadata`. The bootloader, partition table and shared data are installed separately. [ESP-IDF v5.4.5 OTA lifecycle](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/ota.html) · [HTTPS OTA API](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-reference/system/esp_https_ota.html)

## Make a first update on a development board

This exercise starts a fresh development installation with Espressif's `simple_ota_example` as the USB-installed factory app. It downloads the included [candidate app](../examples/ota_candidate), which reports its version and slot and exercises bootloader rollback. The candidate ends the exercise after its health check. A production release needs to carry its own updater so it can receive the following release.

**1. Prepare two projects.** Activate ESP-IDF **v5.4.5**. From the installed skill directory, run the following in a shell. Use a new workspace so the resulting `sdkconfig` and artifacts belong to the exercise.

```sh
skill_dir="$PWD"
ota_lab=$(mktemp -d)
cp -R "$IDF_PATH/examples/system/ota/simple_ota_example" "$ota_lab/updater"
cp -R "$skill_dir/examples/ota_candidate" "$ota_lab/candidate"
cd "$ota_lab/candidate"
idf.py set-target esp32s3
idf.py build
```

**2. Set up HTTPS.** Choose the host's LAN IPv4 address reachable from the board. Set `ota_host` below to that address. OpenSSL 1.1.1 or newer can create a short-lived self-signed development certificate containing that IP in the subject alternative name. Copy only the public certificate into the updater. Use a hostname or IP that matches the certificate, and synchronize the device clock when the TLS configuration checks validity dates. For a production endpoint, trust its CA and arrange certificate renewal.

```sh
cd "$ota_lab"
ota_host=192.168.1.20
openssl req -x509 -newkey rsa:2048 -nodes -days 7 \
  -subj "/CN=$ota_host" -addext "subjectAltName=IP:$ota_host" \
  -keyout server.key -out server.crt
cp server.crt updater/server_certs/ca_cert.pem
```

**3. Configure the updater and its bootloader.** In `"$ota_lab/updater"`, run `idf.py set-target esp32s3` then `idf.py menuconfig`. Set the following and run `idf.py build`. Use `idf.py partition-table` to inspect the selected layout and check that both apps fit before flashing.

| Setting | Value for this exercise |
| --- | --- |
| Partition Table | Choose **Factory app, two OTA definitions** (`CONFIG_PARTITION_TABLE_TWO_OTA=y`). This example uses a 4 MiB layout with a 1 MiB factory app, two 1 MiB OTA slots and 8 KiB of `otadata`. The SDK example ships with a different default. |
| Bootloader config | Enable **App rollback support** (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`) in the bootloader used for the first USB install. |
| Example Connection Configuration | Choose Wi-Fi station and set the test SSID and password locally. |
| Example Configuration | Set **firmware upgrade url endpoint** to `https://<your-LAN-IP>:8070/candidate.bin`. For this local certificate, disable **Enable certificate bundle** so the example uses the embedded `ca_cert.pem`. Leave hostname checking enabled. |

If the Wi-Fi build exceeds a 1 MiB app slot, use a board-sized custom partition CSV with a factory slot, two sufficiently large OTA slots and the actual flash size. Preserve a deployed product's NVS, filesystems and offsets. A factory layout change needs its own backed-up USB migration. [Partition tables](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/api-guides/partition-tables.html) · [v5.4.5 example source and settings](https://github.com/espressif/esp-idf/tree/v5.4.5/examples/system/ota/simple_ota_example)

**4. Serve the app and start the update.** From the same shell, run the helper below. It serves exactly one successful GET of `candidate.bin` and exits. HEAD requests are available for testing the certificate and content length. The application binary is the output named for the project. A merged flash image includes other artifacts and cannot be used as the OTA app payload.

```sh
python3 "$skill_dir/examples/serve_ota.py" \
  "$ota_lab/candidate/build/ota_candidate.bin" \
  --cert "$ota_lab/server.crt" --key "$ota_lab/server.key" --bind "$ota_host" &
curl --fail --head --cacert "$ota_lab/server.crt" "https://$ota_host:8070/candidate.bin"
```

On a designated development board with its previous contents backed up if needed, run `idf.py -p PORT flash monitor` **from the updater project** for the first installation, replacing `PORT` with the board's serial port. This writes the bootloader, partition table, initial OTA metadata and factory app. The factory demo starts its download on boot and can erase NVS on initialization errors. Use the product's own settings and update handling for an existing installation. The demo connects to Wi-Fi, fetches the candidate, verifies the image and restarts on success. Record the boot logs. In this layout the first candidate reports `Running ota_candidate 2.0.0 from ota_0` followed by `Candidate marked valid`. Reset once more and confirm that the same image boots.

**5. Exercise rejection.** In the candidate project's `menuconfig`, enable **ESP32-S3 OTA candidate → Reject the pending image to exercise rollback**, then rebuild. Start from the initial factory state on a separate test unit or a fresh emulator flash image. Serve the rebuilt candidate once. Expect `Candidate rejected`, a reboot and the factory updater running again. A new pending app that resets before marking itself valid also triggers bootloader rollback when an eligible fallback exists. [Candidate health-check implementation](../examples/ota_candidate/main/ota_candidate.c)

## Integrate OTA into an existing product

1. **Read the installed layout.** Find the running slot with `esp_ota_get_running_partition()`, the inactive destination with `esp_ota_get_next_update_partition(NULL)` and confirm the destination size. Check rollback support in the *installed* bootloader. A stock single-app deployment needs an initial wired migration to gain slots. On the 1.8 LCD knob, the existing skill includes a separate first-install kit for its two-slot layout and stricter previous-image policy. [Knob first-install and restore recipe](https://github.com/colombod/esp32-skills/blob/main/skills/waveshare-esp32-s3-knob-touch-lcd-1-8/references/ota.md)
2. **Admit an appropriate image.** Give the feed a board/product identifier, version, image size and digest. Verify the feed's HTTPS certificate and hostname. Check the offered product, board revision, version and space before installation. All three boards accept S3 machine code, so chip compatibility alone cannot identify the right display or power wiring. If the product requires firmware publisher authentication independent of the server, configure signed app verification or Secure Boot for that deployment. [IDF security guides](https://docs.espressif.com/projects/esp-idf/en/v5.4.5/esp32s3/security/index.html)
3. **Use one update worker.** For a direct approved HTTPS image, call `esp_https_ota()` with a verified `esp_http_client_config_t` and restart only on `ESP_OK`. For preflight inspection/progress, use `esp_https_ota_begin()`, inspect the image descriptor, loop on `esp_https_ota_perform()`, check completeness and call `esp_https_ota_finish()`. Abort rejected or failed in-progress handles. For a custom stream with an exact expected digest, write using `esp_ota_begin/write/end`, verify the digest, and select the boot partition only after all checks succeed. Serialize installs and keep the product out of deep sleep during the update.
4. **Validate the pending image.** Read the running partition's OTA state. For `ESP_OTA_IMG_PENDING_VERIFY`, perform a bounded check of settings and the peripherals essential to the product. Confirm with `esp_ota_mark_app_valid_cancel_rollback()`. On failure, call `esp_ota_mark_app_invalid_rollback_and_reboot()` and handle its return if no fallback is eligible. The bundled candidate checks NVS initialization as a minimal demonstration. An app with a screen and saved profiles should also prove it can render a frame and read its saved profile.
5. **Verify shared data and interruption.** Test a truncated download and a network loss before boot selection. The old app should still boot. Then test A writing settings → B reading and updating them → A reading the new values after rollback. Record both app versions, slots, reset reason and observable state. Rolling back the application leaves changes to shared NVS and filesystems in place.
