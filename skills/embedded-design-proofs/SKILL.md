---
name: embedded-design-proofs
description: Use Lean 4 and host replay to de-risk embedded designs before firmware implementation, especially resource bounds, power-loss recovery, retries and state-machine invariants.
---

# Prove a firmware design before implementing it

Pick one question whose answer could change the design. Ask what observation on a real device would contradict it. For example, after browsing profile B and losing power before confirmation, boot must reopen profile A. If the question is about antenna range or whether a gesture feels natural, go straight to a physical experiment.

Before modeling a complex requirement, establish that its scenario exists in the
product. Name the user's action, affected feature, reachable initial state and
failure observed or permitted by the implementation. Trace the actual handler
and persistence boundary. If the scenario is only proposed, label it as such;
do not invent extra roles or event combinations just to enlarge the proof.
Define what successful completion looks like as well as what must never
happen. A protocol that never delivers anything can satisfy “no duplicates.”

## Decide whether Lean buys anything

Read the target board profile and the build configuration first. Extract only facts the decision depends on. Tag each input as a published capability, a configured limit, a measured value (with build and conditions), or an assumption. Give quantities explicit units and memory classes. A board with 8 MiB PSRAM does not thereby have an 8 MiB contiguous internal DMA buffer. Where a value is unknown, prove a conditional bound and measure the missing input.

| Design question | Where Lean first pays off | Where to spend the next hour |
| --- | --- | --- |
| Can a display strip extend beyond the final row or exceed its byte budget? | The knob strip example proves a bound at every starting row. For RGB565, two 360 × 24 strips require 34,560 bytes. The same formula can take another board's width, strip height and pixel format. | Compare the host-compiled production arithmetic against the oracle, including integer limits. Measure contiguous DMA allocation during the real workload. |
| Can a retry debit twice or deliver to an unselected peer? | The multi-dial design proves idempotence for a cast ID and that issued offers correspond to selected targets. This is valuable before choosing the transaction boundary. | Reorder, duplicate and drop messages in separate persistent stores. Measure physical discovery and reconnect. Eventual delivery needs explicit connectivity and retry assumptions. |
| Can browsing and reboot select something the user never confirmed? | A volatile preview and a durable selection yield a short induction over arbitrarily many wheel events. A counterexample exposes a misplaced write immediately. | Cut power around the real persistence boundary. Ask a person to distinguish preview from confirmation on the actual screen. |
| Will dimming feel right, the radio reach across a room, or a touch feel responsive? | A proof can bound a configured timeout or verify that wake consumes one event. Perceived brightness, RF range and latency depend on measurements. | Start with a physical observation or bench trace. Feed measured bounds back into the model only if a remaining design decision depends on them. |
| Does an SDK callback arrive in the order the design assumes? | Enumerating the allowed orders helps *after* the contract is known. Proving one guessed order can mask a bug. | Check the pinned API contract and instrument the actual driver first. Use captured traces plus allowed adverse schedules. |

Prefer an ordinary unit test for a simple fixed mapping. Consider Lean when many inputs or arbitrary-length event sequences share one invariant, when a retry or interruption is expensive to recover from, or when proving the claim could change a buffer size, storage format or commit boundary. Stop if the key premise is exactly the hardware behavior you need to discover.

## Work from the chosen property

1. **Write an acceptance trace first.** Give the initial durable and volatile state, input sequence, expected durable state, and observable effects. Include a near miss: loss of power one event earlier, one byte over budget, a duplicate confirmation, or the right recipient in the wrong group. Include the intermediate observations that distinguish a clean completion from recovery after an unintended reset. For example, one matching delivered result and unchanged boot identity are separate requirements in a reconnect test.
2. **Make assumptions executable or visible.** Define the smallest pure transition function in Lean and state a theorem over its inputs. Model the actual failure boundary. An atomic commit assumption only covers interruptions before and after the write. If a torn write matters, model partial records, validation and recovery. For a capacity proof use the actual allocation class, buffer lifetime and simultaneous consumers; relate Lean naturals to the firmware’s integer widths and overflow semantics.
3. **Try to break the claim.** Change the transition to make the known mistake and check that the theorem or trace fails. Restore it and run Lean with the project's toolchain. Distinguish a universally quantified theorem from particular examples checked with native execution. Keep unfinished proofs and new unreviewed axioms out of qualification evidence.
4. **Connect the proof to code.** Feed the same inputs to the executable model and the production function compiled for the host. Compare state *and* effects after each event. When firmware does not exist yet, simulate separate devices with independent stores, discard volatile state on restart, and label this as design evidence. Once an implementation exists, retain the model as an oracle rather than treating two handwritten models agreeing as firmware verification.
5. **Hand off one discriminating bench test.** For each unproved assumption, give the physical stimulus, what to record, and the pass condition. Examples include cutting power during the actual flash write and measuring the largest contiguous DMA block during simultaneous radio and display activity. Stop extending the model when the remaining uncertainty requires measurement.

## Small worked example

Run `lean examples/Selection.lean` from this skill directory (Lean 4.24.0, standard library only). The example proves that browsing any sequence of choices leaves the durable selection unchanged and that a confirmed choice survives restart. It emits sample traces. Change the browse step to update the saved value and rerun: the first theorem should fail. The assumption to verify on hardware is that committing the selected ID really is atomic and durable before the UI confirms success.

Report three results separately: theorem and assumptions, implementation or simulator replay with its inputs, and measurements from the named board/build. Record “pending” wherever that layer has not run.
