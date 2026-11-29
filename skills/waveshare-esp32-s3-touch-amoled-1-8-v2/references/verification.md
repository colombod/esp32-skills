# Model the decision before coding the driver

Write down a falsifiable requirement, its units and the workload. For example, “a producer may enqueue a complete 20 ms PCM block only if all its bytes fit, and input handling must remain responsive while playback and Wi-Fi run.” The first clause is arithmetic. The second needs a deadline, a measurement point and a real workload. Agree on those before optimizing.

## Run a small worked proof

Start a new model with the decision the firmware must make. For example, for motion input use events for read failure, repeated timestamp and fresh sample. Specify that a duplicate cannot count toward a quiet window and that a release can be emitted only from the moving state. Try a trace that repeats the final sample many times. Specify when a prolonged sensor outage resets the detector as a separate transition. These are candidate properties for a gesture implementation. The executable proof below covers queue admission.

From the skill folder, run the following with Python 3, a C11 compiler and Lean 4. The example was checked with Lean 4.19.0 and 4.24.0 and has no Lake or mathlib dependencies. Set `LEAN` or `CC` to select a toolchain.

```sh
python3 scripts/check_audio_budget.py
```

[AudioBudget.lean](../scripts/AudioBudget.lean) models an all-or-nothing admission decision. For **every** valid initial occupancy it proves that a fitting block is accepted, an oversized block leaves occupancy unchanged, and the resulting count stays within capacity. A separate theorem bounds that result to 32 bits when the capacity fits. [pcm_queue.h](../scripts/pcm_queue.h) checks the available space before adding, which avoids wraparound at `UINT32_MAX`. The host check compares that C function with 210 Lean-generated vectors, including exact fits, zero capacity and 32-bit boundaries. When applying the pattern, compile your firmware’s actual function into the harness. The shared counter still needs a single owner or appropriate synchronization.

| Example allocation | Calculation | Payload |
| --- | --- | ---: |
| One mono signed 16-bit PCM block | 16,000 samples/s × 20 ms × 2 bytes/sample | 640 B |
| Twelve queued blocks | 12 × 640 B, equivalent to 240 ms of sound | 7,680 B |
| Two RGB565 transfer strips | 2 × 368 pixels × 16 rows × 2 bytes | 23,552 B |
| Both allocations live | 7,680 + 23,552 | 31,232 B |

These are **example parameters**. Establish the actual I²S slot width, number of copies and DMA descriptor layout. The proof covers payload only. List descriptors, alignment, codec buffers, stacks, networking/TLS workspaces, UI objects and allocator overhead in the implementation budget. If a full framebuffer is needed, add 329,728 B per RGB565 frame separately.

## Carry the proof through to hardware

1. **Model ownership and overload.** Decide what a full queue does. For a wake session, separate capture lifetime from a pending gateway turn. For a button, model press, debounce, release and reset. State assumptions about concurrency, clocks and event order.
2. **Connect the model to the implementation.** Export vectors from Lean and execute them through the real C/C++ transition, including fixed-width maxima, empty/full and just-over-limit values. For a decoder taking two PMIC status bytes, enumerate all 65,536 pairs and check the production decoder against the specified state table.
3. **Budget simultaneous peaks.** For each phase, identify which components are live and where each allocation must reside. Compare flash image size to the target app partition. Compare each contiguous DMA request to the largest free block with its required capabilities. Compare simultaneous allocations to free space in the same capability pool. Capability totals can overlap. Measure after display, codec, Wi-Fi and TLS initialization and during reconnect or playback. [ESP-IDF capability allocator](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/mem_alloc.html)
4. **Measure the remaining claim.** Time touch event to visible response under combined load, track audio queue high-water mark and underruns, and record minimum free heap and per-task stack high-water marks. Repeat with the radio disconnected and reconnecting. Record observed worst case and test duration. A measured maximum describes that run; a hard deadline also needs justified bounds on service times and scheduling.

For a new defect, keep the smallest nonsecret failing input as a regression case. For a truncated USB frame, use public firmware bytes. For an audio overrun, queue sizes and timing are usually sufficient. This leaves the next agent a repeatable host test and one well-defined physical acceptance check.
