---
name: esp32-tailscale
description: Design and verify Tailscale connectivity for ESP32 projects. Use when a device needs to reach a home-hosted AI model or private service, be reachable from a tailnet, or roam with its own identity. Covers routing, native ESP-IDF clients, provisioning and on-device qualification.
---

# Tailscale for ESP32 projects

Start with one acceptance sentence naming the initiator, the destination, the network each is on, and the application operation that must succeed. For example, “On a phone hotspot, the recorder uploads a clip to its private transcription service, then receives the result after the screen sleeps.” This choice determines where Tailscale runs.

For an AI app that travels, follow the [home-hosted inference walkthrough](references/home-inference.md). It covers a phone hotspot, a private home model endpoint, streaming, and recovering a turn if the connection drops.

| Deployment | Path to implement | First end-to-end check |
| --- | --- | --- |
| A remote operator needs an ESP32 service on a fixed LAN | Run Tailscale on an always-on subnet router on that LAN. Advertise the device address or required subnet, approve the route and grant the intended operator access to the service port. Check route acceptance on the remote client. The ESP32 keeps its LAN address and needs no enrollment key. | From a different network, use the actual device service through its LAN address. A ping to the router only checks the first hop. [Subnet routers](https://tailscale.com/docs/features/subnet-routers) |
| The ESP32 initiates requests through a known local computer | Put the Tailscale client on that computer. Expose a purpose-built, authenticated LAN endpoint for the ESP32 and forward the required operation to the private service. Scope tailnet access to the gateway identity. If using routed IP instead, configure forwarding, the ESP32's route to the destination and the return path. | Initiate the real request on the board. Disconnect the gateway and verify local features still work. A gateway left at home is unavailable to a roaming board without a separate path to it. |
| The device roams independently or needs its own tailnet identity | Evaluate a community embedded client against the exact chip, ESP-IDF version, RAM, required protocols and traffic direction. Pin its revision and record local patches. | From an unrelated Wi-Fi network, complete the application transaction using the device identity, reboot, and repeat without a new enrollment. |

## Integrate a native ESP-IDF client

TailTiny is one community implementation with a public ESP-IDF example. Check its compatibility table for the chosen revision. Upstream distinguishes results measured on the C3 from expectations for other chips. Start with the example's SDK configuration and compare its crypto, networking and memory settings with your project's existing settings. Add its component directory to the build and build for the intended target before integrating with the UI. [Pinned TailTiny example and integration guide](https://github.com/Asimmimx/tailtiny/tree/d1ec2ae45e252e8dc737452be0f6afe1ac2e3edb)

1. Bring up station Wi-Fi and obtain an IP. Establish valid time for certificate verification. Start the overlay from a worker with a deadline. Check the pinned implementation's socket API before attaching an HTTP, MQTT or voice client. Ordinary lwIP sockets and DNS may still use the LAN path.
2. For a persistent unit, provision a narrowly scoped, single-use enrollment key through authenticated setup. A blank field preserves existing state. Give enrollment a separate action. Keep credentials out of build artifacts, logs, QR URLs and support exports. Review node-key expiry and tag/grant policy with the tailnet owner. [Auth keys](https://tailscale.com/docs/features/access-control/auth-keys) · [Node key expiry](https://tailscale.com/docs/features/access-control/key-expiry)
3. Persist the device's own identity before sending an enrollment request. Track whether registration was attempted and acknowledged. If power fails or a reply is lost after transmission, reconcile using the same identity before requesting a replacement key. A corrupt identity record should surface a recovery state. Avoid silently erasing it or restoring another unit's identity from a flash backup. Remove the bootstrap secret once enrollment and durable restart are established.
4. Match the intended peer and port. Check grants, the peer's listening interface and any service credential. For TLS, use the service hostname for SNI and certificate validation even if the overlay socket connects by IP. Check relay TLS settings separately in the actual build. A qualifying negative test rejects an untrusted certificate. [Example relay TLS configuration](https://github.com/Asimmimx/tailtiny/blob/d1ec2ae45e252e8dc737452be0f6afe1ac2e3edb/components/tailtiny/src/ml_derp.c)

## Prove the feature on the device

Record the last completed stage: station IP, valid time, identity loaded, tailnet address assigned, peer discovered, transport connected, application authenticated, expected response received. Emit stage durations and error classes without secrets. A peer showing “online” can coexist with a broken application route.

- **Host tests.** Simulate blank settings, expired bootstrap credentials, a dropped registration response, reset after a successful registration, and an unavailable peer. Assert that recovery preserves the identity and Wi-Fi setup. For writes or uploads, test a lost application reply with the application's own request identifier.
- **Path tests.** From a separate network, test the real workload over a direct path and, when the product depends on it, a relay path. Record how the active path was observed. A small ping cannot establish streaming throughput. Repeat across AP loss, rejoin and cold boot. [Tailscale connection types](https://tailscale.com/docs/reference/connection-types)
- **Resource tests.** Record internal free heap, largest free internal block, PSRAM separately when present, task stack low-water marks and reconnect time. Sample after Wi-Fi, during enrollment and peer-map processing, during TLS, and under sustained application traffic. Exercise realistic peer counts. On a voice/display device also measure audio underruns and touch latency through repeated reconnects. Bound retries, cancel stale workers, and confirm local setup remains usable after failure.

Report the exact target, client revision, topology, workload and which paths were physically observed. This lets another project reuse the design and repeat only the checks that depend on its hardware or network.
