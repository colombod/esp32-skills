# A consistent touchscreen gesture language

For menus with parent screens and peer pages, agree on the physical directions before drawing the screens. This pattern works on a small touch display. Preserve a product's established gesture convention when it already has one.

| Finger movement on the glass | Meaning in this pattern |
| --- | --- |
| Slide toward twelve o’clock, then lift | Return one level or dismiss a preview. Remember the actual opener when a screen has several entry points. At the root, stay put. |
| Slide left / right | Next / previous peer page or option. Keep the order consistent with the page indicator and optional encoder. A single-page detail may ignore horizontal travel. |
| Slide downward | Leave unused unless there is a coherent product-wide destination for it. |
| Tap / hold | Open the labeled target or explicitly confirm an action. A hold owns its contact once it fires. Release before beginning another action. |

Show where a gesture leads. For example, in a device with several saved profiles, sliding left through the picker shows the next profile. Tapping a profile opens its details. Sliding up returns to that same profile in the picker. From an update confirmation, sliding up abandons the preview. Applying the update requires its own labeled tap. Offer a visible, reachable back control. In a flat list with native continuous scrolling, assign a separate edge or control for dismissal so the same motion has only one owner.

**Implementation.** Classify a contact once by dominant axis, distance and release. Leave a gap between tap slop and swipe travel. For one 360 px dial, taps allowed ±18 px and swipes required at least 42 px with a dominant axis. These are reference values to tune on the target glass. A drag that returns to its start must not become a tap. Cancel pending holds once the finger drifts. Ignore the remainder of a contact across a screen transition. Consume the entire wake contact before enabling navigation.

**Acceptance.** Map each screen's parent, peers, explicit actions and busy states. Test both horizontal directions, upward dismissal, downward motion, a short diagonal and a swipe starting on a confirmation, slider or selectable image. Verify that dismissal preserves the selection, avoids a transaction, and that the next intentional tap still works. Test modal screens reached by two paths, the top screen, and temporary input locks such as flash writes. Capture the display and replay production input on hardware; distinguish a USB-replayed gesture from a human touch. Keep the illustrated manual tied to the firmware version.
