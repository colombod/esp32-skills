# Give the dial one settings editor over phone Wi-Fi and USB

Use a temporary local access point when a phone has no USB interface. Use Web Serial when a desktop is already connected. Both surfaces should be able to **read the current configuration back**, make an edit and see the same stored result. The board owns validation, mutation and persistence.

## Wire the device once

Use `scripts/start_project.py NEW_DIRECTORY --with-setup` or copy the [native setup component](../assets/knob_setup) and the [browser module](../assets/web-setup/dial.mjs) into your project. The setup and OTA flags can be combined. Supply a stable unit label, a product name, a physical setup-window predicate, a short motor pulse callback and one operations handler for your data store. The service configuration must live as long as the server. Marshal callbacks onto your settings task or guard the store against overlapping phone/USB operations.

```c
// Application callbacks own the board driver, setup window and storage.
static const knob_setup service = {
    .product = "countdown-timer", .unit = "Timer-A1",
    .setup_open = setup_window_is_open, .pulse = pulse_motor,
    .settings = handle_setting
};
knob_setup_register_http(http_server, &service);   // POST /api/setup
// For each complete line in your existing USB command parser:
char *reply = knob_setup_usb_line(&service, line);
if (reply) { send_serial_line_bytes(reply); free(reply); }
```

Replace the example unit label with your device's stable identifier. The component implements protocol validation, hello, locate, the setup-window gate and AP-interface checks. Your firmware owns the actual radio/AP lifecycle, serving the form, issuing QR codes and persisting settings. USB hello and locate remain available while configuration is closed. Reject unknown operations and return current public state through the same handler. The HTTP and USB paths use that handler before responding.

## Adopt the browser adapter

Copy [dial.mjs](../assets/web-setup/dial.mjs) into the web project. Serve the desktop editor over HTTPS or localhost in a browser with Web Serial. Use a normal local HTTP page served by the dial on the temporary AP. Both frontends call the same function signature, `request(op, args)`.

```js
// Phone, on the dial's own setup network
const request = overHttp();
const state = await request("status");

// Desktop, inside the user's Choose dial action
const port = await navigator.serial.requestPort();
const session = await overUsb(port);
const identity = await identify(session.request, "your-product-id");
// A separate Pulse this dial action can now target identity.device.
```

These examples import `overHttp`, `overUsb` and `identify` from the module. The module sends HTTP JSON `{op,args}` to `POST /api/setup`. Over serial it sends `KNOB/1 {"seq":1,"op":"hello","args":{}}` followed by a newline at 115200 baud. Return `{"ok":true,"result":…}` over HTTP. For serial, add the matching numeric `seq`, prefix the JSON with `KNOB/1 ` and terminate the line. Errors return `ok:false` and a short safe message. This is a starter protocol for new apps. The original Companion and Pocket Pet use their own wire formats.

| Operation | Implement once in the device’s settings service |
| --- | --- |
| `hello` / `locate` | Return board, protocol 1, your product ID, a stable unit label and optionally version/build. Locate requests a brief DRV2605L pulse and returns `{acknowledged:true}` only if the driver accepted it. |
| `status` / `wifi.scan` | Return saved network names, connected SSID and radio status. Scan asynchronously. Keep passwords and tokens out of replies, logs and URLs. |
| `wifi.save` / `wifi.connect` / `wifi.forget` | Distinguish storing credentials, attempting association and deleting a record. Validate and persist in the common backend. Make “reuse saved password” explicit and scoped to that SSID. Confirm Forget in the UI and reread status on success. |
| Your product's settings | Read the effective value at editor entry. A timeout leaves a write's outcome unknown. Reconnect and read it back before offering a retry. Use bounded, sequenced, acknowledged chunks and commit a replacement only after complete validation for larger assets. |

Pass each approved transport to that handler. The adapter serializes outstanding USB commands, matches only its reply sequence and ignores unrelated log lines. On timeout or disconnect it closes the session. The caller must dispose of that session on disconnect and clear stale controls. Opening settings or a haptic location cue confers no firmware-install permission. [Shipped device dispatch](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/usb_setup.cpp) · [Original browser adapter](https://github.com/colombod/dnd-companion/blob/v0.1.10/usb/settings-api.mjs)

## Make the local AP intentional

Open setup from the glass. Generate a per-session random password, start AP+station mode, and display a join-network QR first, then a second QR for the local address. Serve the UI on the AP interface during that session. Check the local interface and intended host, return 404 for unknown probe paths and avoid wildcard DNS/captive redirects when designing for two QR codes. End the AP on Done or timeout. Companion used ten minutes. Test the delayed captive assistant on a real iPhone. Its absence from desktop tests establishes little about iOS. [Shipped routes, address and timeout](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/setup_wifi.cpp)

On boot or link loss, scan visible 2.4 GHz networks and rank matching saved entries by RSSI. Try the next match on failure, handle hidden networks separately, back off and respect a persisted radio-off switch. A user's explicit Connect action outranks a background retry. Test one remembered AP on a physical reboot and deliberately present two remembered APs of differing strengths for the ranking check. [Network state machine](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/networks.cpp)

Run `node --test scripts/test_dial.mjs` for an offline phone-save → USB-read → USB-forget → phone-read test, a lost acknowledgement and identity/pulse tests. Run `python3 scripts/feature_lab.py setup ../knob-lab` to inspect the original UI and run its real serial and transfer tests. Before shipping, make a benign change on each surface and read it from the other on your populated dial. Finger-test the phone browser and check after reboot.
