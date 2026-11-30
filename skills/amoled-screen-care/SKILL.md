---
name: amoled-screen-care
description: Design and test screen care for embedded OLED and AMOLED interfaces with persistent status indicators, always-on displays, idle animation or wake gestures. Use for image retention and uneven pixel aging across panels.
---

# AMOLED screen care

Identify the panel from the full board model, revision and fitted display. Find the brightness and display-power operations in its working board support package (BSP). OLED pixels emit their own light. Prolonged high output at the same positions can cause differential aging and permanent burn-in. A temporary afterimage can also occur. An IPS LCD with a backlight needs its own retention and power checks. [OLED behavior](https://support.apple.com/en-ie/109039) · [LCD afterimages](https://www.eizoglobal.com/support/db/faq/20)

## Decide what stays visible

- Inventory fixed pixels across the **whole composition**, including the clock separator, battery icon, header, border, logos and charging or pairing screens. A moving highlight over a bright stationary outline leaves most of the outline continuously lit. Small position shifts help thin details but leave the middle of wide shapes exposed.
- For a device people must recognize as awake, use an opaque black idle layer with a small, dim moving subject. Give it a path that moves the brightest core around the panel. Avoid a stationary orbit outline, centre star or permanent wake hint. Place the layer above normal redraws. If a QR code must stay readable, give scanning a bounded window and restore the code on wake.
- Use the panel's supported brightness control and preserve the user's active setting separately. Choose the idle timeout, luminance, lit area and update rate for the product. A deliberate long-break or power-off action can coexist with a visible idle scene. Use compensation or pixel-refresh commands only where the exact module documents them.
- Let intentional input reset the idle clock. Charging, network polling and animation ticks can continue while idle. Consume the first waking contact through release, or encoder motion through its settling interval. Redraw the current page with any changes received during idle. In a partial renderer, invalidate the old and new bounds of moving content, including the glow.

## Check the rendered result

Capture one complete, evenly sampled idle loop **after compositing all layers**. The script accepts consecutive row-major RGB24 frames without headers or padding. Run it from this skill directory, replacing the dimensions and threshold with those for the capture. Use `--round` for a circular visible area.

```sh
python3 scripts/check_idle_frames.py idle.rgb --width 368 --height 448 --threshold 96 --fail-on-fixed
```

The output counts pixels with any channel at or above the chosen code value for the entire loop. It also reports the most frequently lit coordinate and how often it is lit. Run a lower threshold to find persistent dim graphics. A loop can pass the fixed-pixel check even when a hotspot is bright for most of each pass. A completely dark loop has zero frames with highlights. For a visibly awake design, inspect the animation and verify the cue stays visible on the glass.

Seed the underlying page with conspicuous text, update it while covered, and compare partial redraws with a clean full repaint over the loop. Then wake over a consequential control and confirm the updated page, saved brightness and zero unintended actions. On the board, record panel revision, firmware, visibility in intended lighting and wake behavior. Measure supply current with stated power source, brightness and radio load if claiming savings. Frame counts and RGB code values describe the rendered workload. A short visual test cannot establish a safe exposure threshold, years of panel life or recovery of permanent burn-in.
