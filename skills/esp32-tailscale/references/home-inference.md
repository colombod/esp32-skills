# Use a home-hosted model from a roaming ESP32

A handheld on a phone hotspot should be able to send a short prompt, show that the home computer accepted it, and display the answer even if loading the model takes longer than the microphone session. Keep the model, conversation history and any speech models on the home computer. Budget the ESP32 for input, a bounded stream and the UI.

## Choose the path that travels with the user

| What travels | Request path |
| --- | --- |
| ESP32 with its own tailnet identity | ESP32 → hotspot internet → tailnet → home application gateway → model on loopback |
| ESP32 plus an application on a phone or travel computer | ESP32 → reachable local endpoint on the companion → companion's tailnet connection → home application gateway → model |

A phone providing hotspot internet does not by itself establish a tailnet route for attached clients. For the companion design, first verify that the ESP32 can reach the companion's listener on that hotspot and that the companion can forward a real request while its screen is locked. If the board must work independently, qualify its native client against the application's memory budget first. A router left at home solves only the home side.

## Bring up one text turn before adding voice

1. **On the home computer**, verify generation using a model already installed locally. For example, choose the exact name from `ollama list`, then run the probe below. Use a non-sensitive test prompt. Record cold and warm time to first output so the firmware can distinguish model loading from a dead connection. [Ollama chat API](https://docs.ollama.com/api/chat)
2. **On the home gateway**, keep the inference server bound to loopback. Expose a small application API for submitting and retrieving turns. Select the model on the server, cap input and output, and give the device access only to the gateway. One option is a loopback gateway on port 8787 fronted by Tailscale Serve over HTTPS. Inspect existing Serve configuration before changing it. Limit tailnet access to the intended gateway port and check the effective policy, including any existing broader grants. Test that an unrelated identity cannot use it. [Private HTTPS with Tailscale Serve](https://tailscale.com/docs/reference/tailscale-cli/serve) · [Tailscale grants](https://tailscale.com/docs/features/access-control/grants)
3. **On the ESP32**, configure the gateway's tailnet hostname and connect using the chosen tailnet transport. Verify TLS with that hostname. Send a distinctive text prompt from the hotspot and correlate its turn ID on the home gateway with the answer on the display. A successful laptop test is a checkpoint along this path.

Run this probe in Bash on the model host with `jq`, `curl` and `MODEL` set to the installed model name. The probe exits unsuccessfully on a truncated stream or a server error. The request stays on loopback.

```bash
set -o pipefail
jq -nc --arg m "${MODEL:?Set MODEL to an installed local model name}" \
  '{model:$m,stream:true,messages:[{role:"user",content:"Name one tree."}]}' |
  curl --fail --silent --show-error --no-buffer --max-time 180 \
    -H 'Content-Type: application/json' --data-binary @- \
    http://127.0.0.1:11434/api/chat |
  jq --unbuffered -nr 'foreach (inputs, null) as $row
    (false;
     if $row == null then
       if . then . else error("incomplete stream") end
     elif $row.error then error($row.error)
     elif . then error("data after completion")
     else ($row.done == true) end;
     if $row == null then "[complete]" else ($row.message.content // "") end)'
```

A stream that ends without `[complete]` is incomplete even if the HTTP status was 200. Ollama emits newline-delimited JSON. Decode complete records across arbitrary network reads. A different runtime may use server-sent events and a different completion marker. Use the selected runtime's protocol at the gateway. [Ollama streaming format](https://docs.ollama.com/api/streaming)

## If tunnel startup competes with audio or display RAM

**Worked decision on an ESP32-S3 with a display and voice interface.** The board joined a cellular hotspot and acquired an IP address with wake listening off. After a display scratch allocation change, the two-second startup check reported:

| Memory available | Application floor | Final measured bytes |
| --- | ---: | ---: |
| Internal, byte-addressable | 204,800 | 188,983 |
| Largest contiguous internal block | 32,768 | 86,016 |
| External PSRAM | 3,145,728 | 8,279,588 |

The highest sampled internal total was also 188,983 bytes, **15,817 bytes short**. The application ruled out on-device Tailscale. The guard stopped before enrollment, the probe released its resources, and Wi-Fi stayed connected. These floors belong to this build. Derive floors for a different client, board and application from its startup demand, peak workload and required operating reserve. If a product rules out the native client, leave alternative routes for a separate design decision.

Record the physical board’s free internal heap, largest internal block, PSRAM and audio/UI state when the startup check fails. Follow the pinned allocator to find which objects actually occupy internal memory. On a portrait LVGL display, for example, the port may reserve a second RGB565 strip for software rotation. Calculate its payload as width × strip height × bytes per pixel. Check whether portrait flushes read it and whether it ever needs DMA before changing placement. Preserve the active draw strip and codec buffers.

Use Lean to compare the measured shortfall with the bytes a proposed move can reclaim. Include allocator fallback, other concurrent allocations and the contiguous-block requirement. Cross-check boundary decisions against the compiled C guard. Keep the original threshold and measure again after boot. A proof of the budget bounds does not establish actual placement, peak RAM during TLS or audio quality.

If the margin is too small, put the overlay on a gateway. One option is a stable public HTTPS/WSS endpoint forwarded by an outbound tunnel to an authenticated home adapter. Another is a hosted relay with a narrowly scoped Tailscale identity and a single private upstream. In both cases the device verifies the public certificate, sends its credential only to its configured origin, and preserves reply retrieval after mic-off. Keep private services behind the adapter, review what the TLS terminator can see, and qualify proxy timeouts, backpressure and reconnects with a provider-free duplex fixture. [ngrok WebSockets](https://ngrok.com/docs/using-ngrok-with/websockets) · [Tailscale container networking](https://tailscale.com/docs/concepts/userspace-networking)

## Keep an accepted turn alive across a disconnect

A minimal gateway contract is `PUT /turns/{id}` to submit and `GET /turns/{id}` to read state or the final answer. These are application endpoints you implement. Generate the ID before sending. Scope it to the device identity. A second submission with the same ID and payload returns the existing turn. Reject conflicting payloads for that ID. Retain the result for the reconnect window promised by the app. If a connection drops after submission, query that ID before creating another turn.

Close upstream audio on silence and keep waiting for the accepted turn independently. For voice, run transcription and optional speech synthesis at home, and stream audio in bounded blocks. Distinguish connecting, accepted/waiting, answering, and interrupted on the device. Use separate timeouts for connection, first output and stalled output. For sensitive recordings, make retention and any offline queuing an explicit product choice.

## Qualify away from home

Before starting a model turn, read the associated SSID and IP status from the board. A scan result establishes visibility only. On the gateway host, check the listener for the **gateway’s configured port** (on Linux, for example, `ss -ltn 'sport = :9443'`). A host can serve the model on its Tailscale address while its voice gateway listens only on the LAN address. Check the intended private binding or reverse proxy before investigating radio or tunnel failures.

After a USB backup or flash, verify the association again on the running board. A long flash read can leave a hotspot without a connected client. If the ESP32 reports Wi-Fi reason 201 (`NO_AP_FOUND`), use the board’s scan and check whether the hotspot is visible. For an iPhone, keep Personal Hotspot open near the board with Allow Others to Join on. Enable Maximise Compatibility if available. Keep the saved profile and retry association. Once the board reports the expected SSID and an IP address, run the gateway probe. [Espressif Wi-Fi reason codes](https://docs.espressif.com/projects/esp-idf/en/v5.4/esp32s3/api-guides/wifi.html) · [Apple Personal Hotspot troubleshooting](https://support.apple.com/en-us/119837)

Try a provider-free request from an existing tailnet client to the gateway FQDN and port with normal TLS verification, then repeat from the ESP32 over the hotspot. A verified HTTP authentication rejection establishes that the device reached the service. Record authenticated application behavior separately.

- **Cold model:** Send one turn from a cellular-backed hotspot with home Wi-Fi unavailable to the board. Record acceptance time, time to first visible output and completion. Check that touch remains responsive and the microphone closes on schedule.
- **Lost reply:** Disconnect the hotspot after acceptance, reconnect, and retrieve the same turn. Count model invocations and presentations of the final answer. Both should be one for this test.
- **Home host asleep or unavailable:** The board should show that it cannot reach the service and remain usable locally. After the host wakes, check recovery without re-enrolling the device.
- **Slow path:** If relay support is promised, repeat over an observed relay path. Record throughput, audio underruns and the largest free internal heap block. Test an oversized or truncated response using a local fixture before using hardware.
