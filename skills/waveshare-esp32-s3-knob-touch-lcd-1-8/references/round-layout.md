# Compose the character and landing screens around the portrait

Use this reference when designing a picker, profile or landing screen on the 360 × 360 knob. Its worked example is D&D Companion's character picker and active character sheet. The reusable decision is to arrange identity and supporting information in concentric bands around a central subject. The radii and D&D fields below describe that implementation; adapt them to the content and interactions of another product.

![Schematic of a character picker and landing screen: a central portrait, large curved name above, classes below, status at the top rim and an action at the bottom. The landing screen adds level and proficiency, cache status and two side shortcuts.](character-layout.svg)

This is an original schematic with fictional content, not a firmware capture. It illustrates the composition and the continuity between the two screens. The production sources linked below establish the exact geometry and behavior.

## Place the subject first, then allocate the surrounding arcs

Keep the portrait centered at (180, 180), with the character's own background filling the circular face. Treat the portrait and background as separate layers. In Companion the portrait is a 128 × 128 image clipped to a circle, with a thin frame; a missing portrait becomes a centered initial. The picker can show both layers, the icon alone or the background alone. The active sheet uses both. Preserve a legible hierarchy in each supported mode.

Wrap the largest text, the character name, closely above the portrait. Wrap class names and their individual levels below it. Place total level and proficiency on the next arc out above the name, and cache or refresh status on the next arc out below the classes. Device information belongs at the top rim and the main setup or refresh action at the bottom rim. Open spaces at the left and right leave room for play shortcuts on the active sheet.

This allocation lets a long class description use the available curved baseline while keeping the portrait visible. Use spacing, type size and contrast to distinguish the bands. Leave arc ends open; omit decorative ticks, end strokes and line dividers between captions. Keep the illustration visible around the content and check its contrast beneath every caption. Roll totals and other values that need an immediate reading stay horizontal on their own screens.

### Keep selection and the active character visually continuous

| State | What stays or changes | What the player does |
| --- | --- | --- |
| Empty library | Top status and bottom setup arcs remain. The center explains how to add the first character. | Open setup directly; avoid presenting an empty dashboard of play controls. |
| Character picker | Central portrait, large upper name and lower classes establish identity. Top status includes position in the library; the bottom action is **Phone setup**, or **Wi-Fi settings** when the radio is off. | Turn or swipe horizontally to browse, then tap the central disk to select. Browsing alone does not change the active character. |
| Character landing screen | Keep the portrait, name and class arrangement. Add level/proficiency, cache or relevant health status, and two side landmarks. The bottom action becomes **Refresh sheet**. | Tap a landmark, swipe sideways or turn to change the pair, and use the labeled **Dice** shortcut. Swipe up opens Health; swipe down returns to the picker. |

The sheet shows one pair at a time: Checks/Saves, Spells/Actions, Magic/Rest, Health/Effects, or Pack/Turn. Its portrait and name remain available for swipes; tapping the portrait does not open a generic profile menu. Decide a gesture before committing a tap so a swipe starting on a control reaches its intended destination. Horizontal swipes on this landing screen page its landmarks; swipe-right-to-parent is used on detail screens. Preserve this distinction when borrowing the pattern.

## Fit text to its arc before shrinking it

Measure actual glyph advances with the selected font, including kerning and spacing. Allocate a baseline length, center that measured run on its arc, and map each glyph's advance to an angle (`angle = advance / radius`, in radians). Keep both upper and lower text upright and readable left to right. A character count cannot predict the width of a name or class list.

Companion starts names at 36 px and classes at 20 px. Its renderer tries name sizes 36, 28, 20, 18 and 14, and class sizes 20, 18 and 14. Only then does it truncate at a UTF-8 character boundary with an ellipsis. Review a short name and a long name, plus short and long multiclass descriptions; retain every class level where it fits. Expanding useful arc space is a layout decision to consider before reducing the type.

The status arc reserves space for power and picker position before fitting the SSID beside the Wi-Fi icon. Shorten the SSID first and expose the full name through Device status. The name, classes and descriptive metadata do not each become independent buttons merely because their text is curved.

### Geometry in the reference implementation

These are pixel dimensions for the 360 × 360 face, centered at (180, 180). A text baseline radius is distinct from a touch region.

| Caption | Baseline radius | Maximum text advance along the arc |
| --- | --- | --- |
| Top device status | 158 | 238 |
| Level and proficiency | 131 | 206 |
| Character name | 93 | 232 |
| Classes and individual levels | 106 | 294 |
| Cache, refresh or health status | 130 | 236 |
| Bottom setup or refresh action | 158 | 238 |

The class baseline allows about 159° of text. This is how the longer build gets useful space around the portrait. Keep adjacent bands clear of glyph ascenders and descenders, the portrait frame and side controls; fitting the baseline length alone does not establish visual clearance.

## Give the visible composition matching touch geometry

On the picker, top and bottom actions each own a 90° sector with radii 132–180. The central selection disk has radius 116, leaving a gap before the rim targets. A player can tap the sector rather than aiming at a letter. Only the actionable status and bottom captions own those rim sectors.

On the active sheet, the two side landmarks and labeled Dice control have their own hit regions. Do not carry the picker's central selection action into this screen. Keep the portrait and name available for swiping, and check that the rendered control and hit region agree. A detail screen's return control is a separate rounded arc: radius 136, 44 px thick, with its outer edge 22 px inside the glass. Use the product’s shared back gesture for this same parent. In the upward-dismissal pattern, swipe up or tap the arc.

Touch selects an explicit destination; the ring browses candidates or landmark pairs in these screens. No encoder push-button is assumed. Keep ring-driven browsing separate from the spin-to-roll behavior on an armed roll screen.

## Carry the composition through implementation and review

Companion's shared LVGL 8 renderer caches a small alpha mask for each curved caption in PSRAM and regenerates it when text or font changes. This followed an early attempt that drew arc markers on the device but lost the lettering. Preserve glyph metrics and UTF-8 handling when adapting it; verify the actual flushed pixels rather than trusting a concept image. Budget the masks alongside the portrait, background and internal DMA strips. See [graphics and device verification](verification.md).

Before accepting a layout, review the picker and landing screen together inside the native 360-pixel circle. Exercise the empty library, missing portrait, all supported artwork modes, short and long records, longest localized labels, long SSID, offline state and refresh progress. Check that each band remains readable, each class level is visible, the artwork still contributes, and every action is reachable without overlap. Start swipes on the portrait, name and actionable regions, then confirm each gesture commits only its intended action.

Compare a production framebuffer capture with the physical display. Record which build and records were exercised. Companion's original on-dial review fitted both a short two-class build and a longer three-class build with 36 px names and 20 px class text. That evidence supports this example; a new product still needs its own font, artwork and thumb-reach review. Keep real character pictures, SSIDs, links and captures private; use fictional content for shared examples.

## Production references

All links below are pinned to Companion v0.1.10 so the example remains inspectable:

- [Project typography and screen conventions](https://github.com/colombod/dnd-companion/blob/v0.1.10/AGENTS.md#round-screen-typography): the placement, fitting and interaction rules earned during the design work.
- [Picker and sheet composition](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/app.cpp): `render()`, `browse()`, `openSheet()`, `gesture()` and `turnWheel()`; distinguish the candidate from the selected character.
- [Arc layout and cached glyph renderer](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/rim_text.cpp): `tracks`, `renderMask()`, `connectionArc()` and `arcText()`.
- [Rim, hub and return hit regions](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/rim.h), and [sheet landmarks](https://github.com/colombod/dnd-companion/blob/v0.1.10/firmware/Companion/play.cpp): the actual touch geometry.
- [Graphics costs and physical verification](https://github.com/colombod/dnd-companion/blob/v0.1.10/docs/HARDWARE.md): the separate flash, PSRAM and DMA budgets and qualification boundaries.
