# Reconnect without losing the request or hiding a reboot

Use this recipe when a saved peer returns after Wi-Fi loss, a delayed reply
never completes, or a successful result may have concealed a reset. These
lessons came from a three-dial application using Arduino NetworkUDP on ESP32-S3.
The lifecycle decisions transfer; its console commands and socket behavior
must be checked against the target application's pinned framework.

## Establish the actual scenario

Trace a reachable player action through the production handlers before adding
a model or patch. A useful example is: two players accepted a shared effect;
one switches Wi-Fi off; the coordinator requests a save from that player;
the player reconnects and rolls. The other player remains an observer.

Require the original request to complete with the same die and modifiers at
both ends, one new coordinator commit, no observer prompt, retained accepted
effects and no unintended reboot. A result eventually arriving proves only
part of that contract. Model relevant identity, persistence and stale-reply
rules; replay the same fault boundary against production code before flashing.

## Separate retry lifetime from connection lifetime

| Boundary | Design and discriminating replay |
| --- | --- |
| A request is still pending on the same valid connection | Keep its reply endpoint and correlation token across retries. In the observed failure, 1.25-second retries replaced them before 1.6-second replies arrived. Replay a reply slower than the retry interval and a lost result acknowledgement; require completion and one saved result. |
| Explicit Wi-Fi shutdown | Close dependent sockets and discard pending transport replies before stopping the interface. In the observed panic, the Bless receive socket survived teardown. Replay a queued reply at that boundary and reject a mutation that leaves the socket open. |
| Unexpected link loss or a changed route | Retire transport state when the application detects the invalid connection, then establish a fresh endpoint on return. Reject replies belonging to the retired request/session. Keep durable effects, paid costs and saved results intact. Instrument the target to verify the framework's actual callback and shutdown ordering. |
| An invalid datagram precedes a valid reply | Consume and reject the invalid packet, then continue servicing valid input within a bounded polling budget. Replay this ordering; leaving the bad packet buffered must not indefinitely block the real reply. |

Do not turn “preserve the endpoint during a retry” into keeping it through
interface destruction. Conversely, reopening on every ordinary retry can
prevent any delayed response from matching. A Lean transport model checks the
chosen ownership rules; it does not prove the SDK's buffer or driver lifetime.

## Make the harness an observable part of the experiment

Record the exact firmware identity on every dial. For a no-reboot scenario,
sample a boot identifier and uptime before the fault, during reconnect and
after completion on all affected dials. Fail on a changed identifier, decreased
uptime or observed panic. A final valid result and an empty crash partition do
not establish boot continuity. Retain available boot logs and reset reasons too.

Keep raw timestamped command/reply bytes before parsing them. A real bench
stopped because an unsolicited log ended with literal `\\n` and hid the next
status record from a line-anchored parser; the response still said the effect
was active. Test the parser with an ordinary record, that interleaved notice,
an explicitly inactive record and a missing record. Missing or malformed data
is an observation failure, not proof that the device lost its state. Recognize
the protocol's explicit boundaries; do not globally rewrite escapes inside
arbitrary JSON or accept any unrelated JSON object as a response.

After a harness or desktop interruption, inspect the retained transcript,
running process, request identity, firmware and saved checkpoint before issuing
more commands. If the failure occurred before the intended stimulus, correct
the reader and resume from verified state. Recasting, rerolling or starting a
new operation can erase the evidence or spend a resource twice. Keep a running
test wrapper immutable; use a new file or wait for exit before editing it.

## Preserve diagnosis and restore coordinated state

Follow the [unit identification and backup procedure](usb.md) before app writes.
Retain the exact candidate binary, ELF/map and build identity. If a panic may
have happened, capture the diagnostic partition before replacing firmware or
restoring a backup. Verify its saved bytes independently against the device and
record whether it was erased. Decode a captured panic with the matching ELF;
an overwritten dump remains unavailable, and a later failure does not establish
that the missing dump had the same cause.

When restoring several peers in a replicated session, hold restored devices
out of application networking until all original flash images have been
verified. Otherwise a still-running candidate can synchronize test state into
an already restored peer. Use the project's supported hold/reset method. Keep
the host's existing network configuration unless changing it is part of the
requested experiment.

Verify full-image equality before normal boot using the actual flash geometry.
After boot, compare logical state separately: firmware/build, profile library,
session and Undo, artwork references, saved networks, brightness, clocks,
roster, initiative and saved results as applicable. Full-image equality and
post-boot usability establish different parts of restoration. Keep credentials,
images, personal profiles, raw transcripts and crash artifacts private.

Report the scenario, tested build, independent radio count, exact observations
and restoration outcome. Name the remaining uncertainty. Two successful
reconnects qualify those runs; they do not establish arbitrary fault tolerance.
