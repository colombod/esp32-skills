# Multiple dials at one table

Use this recipe for a design where nearby dials join saved groups and relay addressed actions. The desktop scenarios below exposed interaction and state-model gaps before a second board was available. Physical BLE discovery, bond persistence, latency and simultaneous connection limits still need measurement on the target build.

## Make two nearby groups the first fixture

Give host A and host B different persistent group IDs, then give both the same visible name. Guest X can belong to both. Put recipient Y in both rosters too. This catches bugs that a pair of boards with distinct names will hide.

| At the dial | In the model |
| --- | --- |
| X explicitly opens a short invitation window. A and B both invite. Show the host and group on each card. Provide a visible short dial identifier for people comparing devices with identical labels. | Keep the currently displayed card pinned by identity while the finger is down. Key pending invitations by host and group. Declining A leaves B reachable and suppresses A’s repeats for this window. Expire pending invitations on close or reboot. |
| X joins B and later saves A. The ring browses groups. A tap opens a named switch confirmation. | Keep the cursor, pending destination and durable active group separate. A new membership must not silently switch a running session. Cancel, wake, turning on the confirmation screen and reboot before commit must leave B active. Reboot after commit must recall A with empty live presence. |
| Y receives an action that originated on X and travelled through host A. The host needs no extra tap. | Preserve origin through relay. Scope a receipt to group, actor, operation ID, target board and target profile if applicable. Commit the originating state change and addressed outbox together. Persist recipient decision and effect together. Retrying after a lost acknowledgement should only repeat the receipt. |

For small amounts of text, offer a suggested group name first. A wheel-based editor can preview one glyph per detent, with a tap to append, separate Space and Delete targets and a labeled character-set switch. Save a separate draft so cancelling a rename preserves both label and identity. Measure entry time and correction errors on glass before choosing character sets and limits.

## Replay against the application

Use the application's real selection, serialization and routing handlers when available. Give each simulated dial its own persistent store. Restart by constructing a fresh process or object from storage. Keep transport presence volatile. Vary both invitation orders, both reconnect orders, both switch directions and every subset of three possible recipients.

The most revealing delivery test is an outstanding action for Y in B. Switch X and Y to A while the old action is still live, then deliver the old packet through each host. Y must have zero effects in A. Now originate an action in A, drop its acknowledgement, restart the relay and resend. Inspect the origin's state, the relay's outgoing destinations and every receiver's journal separately. Only selected receivers should gain one effect. Repeat with the host included as a target. Membership alone must never grant delivery.

For a Lean model, prove that a rejected switch is the identity transition, authenticated recall requires the active group, successful relay preserves the envelope and updates to an actor's resources leave other actors unchanged. Connect those properties to implementation tests by feeding identical events through both paths. Record any assumed guarantees such as atomic persistence or authenticated sender identity.

## Move the experiment onto the board

Use the knob board's ESP32-S3 BLE path. Validate discovery and bonded reconnection with two dials first. With three, put two hosts beside the same guest and reverse their advertising order. For selective delivery, include an unselected physical observer. Compare saved identities and actual user-visible prompts across power cycles. Repeat with Wi-Fi running and measure internal heap, reconnect time and input responsiveness before setting a supported group size. A desktop pass establishes expected transitions; report BLE measurements and on-glass usability separately.
