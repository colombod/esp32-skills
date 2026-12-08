# Install and roll back a P4 application over HTTPS

The factory application runs on the P4, connects through the knob's ESP32 radio over SDIO, downloads a P4 `.bin`, writes the inactive P4 app slot and restarts. The P4 bootloader selects and verifies the new app. The OTA partition table and rollback state belong to the P4. Updates to the companion's firmware, when needed, have their own compatibility and recovery procedure. On a different P4 board, replace the network bring-up with its working Ethernet or radio transport. The P4 slot selection and pending-image checks still apply. [P4 OTA lifecycle](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/ota.html) · [HTTPS OTA](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-reference/system/esp_https_ota.html)

## First update on a development knob

This exercise replaces the previous factory app. For a knob with a working UI or saved profiles, follow the [existing-product recovery steps](#carry-the-workflow-into-a-product) before the first USB install.

**1. Set up the projects.** Start in this installed skill directory with ESP-IDF v6.1 active. Copy the whole examples directory so both projects can read the same partition CSV and configuration. For the knob's network driver, use the `common` directory from the pinned board starter or fetch it below. The included lock pins the managed components for the updater.

```sh
skill_dir="$PWD"
lab=$(mktemp -d)
cp -R "$skill_dir/examples" "$lab/examples"
git init -q "$lab/waveshare"
git -C "$lab/waveshare" remote add origin https://github.com/waveshareteam/ESP32-P4-Knob-Touch-AMOLED-1.75.git
git -C "$lab/waveshare" sparse-checkout set examples/esp-idf/common
git -C "$lab/waveshare" fetch --depth=1 --filter=blob:none origin 7671170de4f5fe04ae9c9a9273f6b6119eb7fb0b
git -C "$lab/waveshare" checkout -q --detach FETCH_HEAD
export KNOB_COMMON="$lab/waveshare/examples/esp-idf/common"
export ESP_BOARD_MANAGER_SKIP_GEN_CHECK=1
```

The board's CMake component generates Board Manager tables during the build. The environment setting above allows this upstream build-directory generation. The factory app uses `esp-extconn` and the Waveshare wireless defaults for this board. [Factory updater source](../examples/knob_ota/main/updater.c) · [Pinned board setup](https://github.com/colombod/esp32-skills/blob/main/skills/waveshare-esp32-p4-knob-touch-amoled-1-75/references/setup.md)

**2. Build the candidate and establish TLS trust.** Replace `192.168.1.20` with the host LAN address the knob can reach. Use OpenSSL 1.1.1 or newer. The short-lived certificate identifies this test server. Embed its public certificate in the updater and keep the private key on the host.

```sh
cd "$lab/examples/ota_candidate"
idf.py -DIDF_TARGET=esp32p4 build
ota_host=192.168.1.20
openssl req -x509 -newkey rsa:2048 -nodes -days 7 \
  -subj "/CN=$ota_host" -addext "subjectAltName=IP:$ota_host" \
  -keyout "$lab/server.key" -out "$lab/examples/knob_ota/main/server.crt"
```

**3. Configure the factory updater.** In `"$lab/examples/knob_ota"`, run `idf.py -DIDF_TARGET=esp32p4 menuconfig`. Under **P4 knob OTA lab**, enter development Wi-Fi credentials, the URL `https://<host-LAN-IP>:8070/candidate.bin` and an NTP server reachable from that network. The sample waits up to 30 seconds for a station IP and then for time synchronization before validating the server certificate. Use a local NTP server on an isolated LAN. Build with `idf.py build` and inspect `idf.py partition-table`. The lab credentials are compiled into this development image.

The examples use a **32 MiB** device, a partition table at **0x10000**, a factory app plus **two 4 MiB OTA slots**, and **8 KiB of otadata**. Both projects target the same P4 revision range and enable `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`. Check the compiled CSV and image sizes. The Waveshare Wi-Fi scan demo normally uses a single app partition. Migrating an existing product to an OTA layout requires a separate, backed-up wired installation that preserves the data the product needs. [Lab partition table](../examples/partitions.csv) · [IDF partition tables](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/api-guides/partition-tables.html)

**4. Serve the candidate and perform the initial USB install.** In the shell where the variables above are set, run the following. The helper serves one full download. A HEAD request checks reachability, certificate and byte count without consuming the download.

```sh
python3 "$lab/examples/serve_ota.py" "$lab/examples/ota_candidate/build/p4_ota_candidate.bin" \
  --cert "$lab/examples/knob_ota/main/server.crt" --key "$lab/server.key" --bind "$ota_host" &
curl --retry 4 --retry-connrefused --fail --head \
  --cacert "$lab/examples/knob_ota/main/server.crt" "https://$ota_host:8070/candidate.bin"
```

For the first install on a designated development knob, use the P4's CH343P UART orientation. From the **knob_ota** project run `idf.py -p PORT flash monitor` with the verified port. This writes the bootloader, partition table, initial selector and factory app. The factory app automatically attempts one update when the network is ready. Serve the candidate's application binary alone. The factory USB artifacts and the merged flash image are for the wired path.

**5. Check acceptance and rollback.** A successful transfer prints `P4 application selected for next boot`. Look for `Running p4_ota_candidate 2.0.0 from ota_0` and `Candidate marked valid`. Power-cycle and confirm that the same candidate starts again. To exercise rejection, use the candidate's **ESP32-P4 OTA candidate → Reject the pending image to exercise rollback** setting, rebuild and serve that image once from a fresh lab factory state. Expect the candidate rejection followed by the factory app on the next boot. Capture the running slot and version on each side. The candidate ends after its health check. A product build must carry the updater needed for its next release. [Candidate implementation](../examples/ota_candidate/main/ota_candidate.c)

## Carry the workflow into a product

**Keep the working UI recoverable.** Record the installed UI version, partition layout, active slot, saved settings and the device's Secure Boot/flash-encryption state. If it already supports OTA, keep that layout and qualify an update from the actual working UI. For a single-app layout, export user state and preserve a restorable matching image before a wired migration. On an ordinary unencrypted development unit that permits flash reads, read the detected flash capacity through UART, repeat the read and compare hashes. Keep the backup with the identified unit and layout. On a secured unit, use its provisioned backup and recovery process. Exercise a restore on a suitable test unit or run the factory exercise on a spare. The lab's fallback boots the demonstration updater. To qualify a release, make the preceding working UI the fallback and verify that its settings still open after rollback. [P4 esptool flash commands](https://docs.espressif.com/projects/esptool/en/latest/esp32p4/esptool/basic-commands.html)

- **Admission.** Verify board/product identity, P4 revision bounds, version, available inactive-slot space and release digest. Check that running and candidate firmware support the installed radio transport. Use a trusted HTTPS endpoint with hostname verification. Configure signed-image verification or Secure Boot if the release policy requires independent publisher authentication. [IDF security guides](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32p4/security/index.html)
- **Install.** Start a single worker after the transport has a usable IP. Complete the transfer, validate the image and select the boot slot only on success. For progress and preflight, use `esp_https_ota_begin()`, inspect the image descriptor, drive `esp_https_ota_perform()`, check completeness and call `esp_https_ota_finish()`. Abort a rejected in-progress update. Keep the network and flash available and defer deep sleep until the operation has finished.
- **First boot.** When `esp_ota_get_state_partition()` returns `ESP_OTA_IMG_PENDING_VERIFY`, run bounded checks before `esp_ota_mark_app_valid_cancel_rollback()`. The sample checks that NVS initializes. A knob product may also need to read an existing profile, show a frame and initialize the companion. On failure call `esp_ota_mark_app_invalid_rollback_and_reboot()` and handle a return when no eligible fallback exists.
- **Recovery.** Test a truncated response, a lost SDIO/IP connection, a failed candidate health check and a normal reboot after acceptance. Check the actual slot and version. Exercise both firmware versions against saved data after real writes. Reverting an app slot leaves shared NVS and filesystem contents in their current state.
