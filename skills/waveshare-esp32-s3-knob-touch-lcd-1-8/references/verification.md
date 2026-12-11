# Prove the algorithm, then measure the device

## Budget before drawing

For RGB565, a 360 × 360 face costs **259,200 bytes decoded**. Two 360 × 24 transfer strips cost **34,560 bytes together**. In one working design the face lived in PSRAM and the transfer strips in internal DMA-capable RAM. Account separately for flash-compressed art, decoded images, strips, stacks, network/TLS buffers and decoder workspace. The nominal chip SRAM figure is never the available application heap. Inspect the largest contiguous allocation as well as free bytes. [ESP-IDF heap capabilities](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/mem_alloc.html)

Render at native resolution inside the circle. For a picker or landing screen, start with the [portrait-led composition and curved text fitting](round-layout.md). Size and hit-test rim controls by angle and radius, inset them enough to touch, and check actual glyph widths for long names. Keep key numbers horizontal. Indexed sprites, a shared palette and a bounded dirty rectangle can give several objects motion without several full framebuffers. Gate the panel/backlight until the first complete transfer. Inspect power-on with a camera or a person's eyes to catch light or noise before firmware initialization.

## Run an executable specification

When a bug could cost many flashing cycles, model a narrow property first. The bundled example models how many rows a drawing operation may submit when the last strip crosses the 360-row boundary. It proves for every natural row that the strip stays within bounds or returns zero at/past the end, and that two configured buffers need 34,560 bytes. It also compares the Lean oracle with a host-compiled C++ implementation at every display row, the end and integer boundaries.

From this skill directory, with Lean 4 (tested with 4.24.0), Python 3 and a C++17 compiler on the path:

```sh
python3 scripts/check_strips.py
```

In your own firmware, compile the **actual production function** in the host harness. Choose meaningful invariants for the change, such as at most one action per gesture or “commit selects a fully written and verified bank.” Include interruption points and test migrations in both directions when rollback is supported. Use the model for mathematical guarantees, host tests for implementation agreement, and the target for observed timing, DMA eligibility and peak heap usage. A proof over natural numbers needs an explicit bridge to bounded C or C++ integer types. [Lean documentation](https://lean-lang.org/learn/) · [Worked application rules model](https://github.com/colombod/dnd-companion/blob/v0.1.10/rules/Dice.lean)

## Debug in short loops

| Question | Technique and evidence |
| --- | --- |
| Did the state machine commit once? | Replay timestamped down/move/up and encoder traces against the production input handler. Include tap, fast swipe across a button, stationary hold/repeat, release and coasting detents. Check both resulting state and number of commits. Exercise timer wrap when using unsigned tick counters. |
| Will the layout work on the glass? | Review a native-size, circular host preview first. On an instrumented build, capture the flushed RGB565 pixels over serial, accounting for byte order and strip coordinates. Run the host decoder, compare with the physical screen at four quadrants and inspect clipping under long labels. Companion's CAPTURE protocol is application instrumentation. [Example decoder](https://github.com/colombod/dnd-companion/blob/v0.1.10/tools/dial_capture.py) |
| Did the board receive the input? | Log raw touch coordinates, gesture resolution, encoder direction and app transitions with timestamps. Verify edges, a slow single detent, a fast spin and a swipe that starts on a control. Feel a haptic pulse with audio disconnected. Record human confirmation separately from the driver's acknowledgement. |
| What caused a reset or hitch? | Capture boot output and reset reason. Keep the exact build's ELF and map privately for symbolication with IDF Monitor. Log minimum free internal/PSRAM bytes, largest DMA-capable block and flush/feedback timings while Wi-Fi is active. Compare cold boot, warm reset and battery operation. [IDF Monitor](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/tools/idf-monitor.html) |
| Does it survive offline use and configuration? | Cold boot without the AP or SD card. Reintroduce a known 2.4 GHz network and verify reconnection. Test clashing saved SSIDs/weak signals, Wi-Fi disabled, dropped transfers, safe retries and interrupted saves. A phone AP with two QR steps can use its local page directly. Test captive-portal behavior on a real phone. Test browser setup over the serial transport independently. |

A useful result names the board, build ID and condition, gives one measurable observation, and states the open question. For example, “The host and Lean agree on all 360 visible row positions. The transfer-strip allocation succeeds on cold boot. Peak internal RAM during TLS is still unmeasured.”

For delayed replies, reconnect panics or an interrupted multi-dial bench, use
the [reconnect qualification recipe](reconnect-qualification.md). It separates
request lifetime from interface teardown and covers boot continuity, console
framing, diagnostic capture and coordinated restoration.
