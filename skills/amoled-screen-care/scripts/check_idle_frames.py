"""Report persistent bright locations in a stream of equally spaced RGB24 frames."""
import argparse
import json
import re
from array import array
from pathlib import Path


def analyze(stream, width, height, threshold, round_face):
    pixel_count = width * height
    visible = bytearray([1]) * pixel_count
    if round_face:
        diameter = min(width, height)
        for y in range(height):
            for x in range(width):
                dx, dy = 2 * x + 1 - width, 2 * y + 1 - height
                visible[y * width + x] = dx * dx + dy * dy <= diameter * diameter

    counts = array("I", [0]) * pixel_count
    bright_channel = re.compile(rb"[\x%02x-\xff]" % threshold)
    frames = frames_with_highlights = 0
    while frame := stream.read(3 * pixel_count):
        if len(frame) != 3 * pixel_count:
            raise ValueError("Incomplete RGB24 frame. Check dimensions and row padding.")
        frames += 1
        previous_pixel = -1
        found = False
        for match in bright_channel.finditer(frame):
            pixel = match.start() // 3
            if pixel == previous_pixel:
                continue
            previous_pixel = pixel
            if visible[pixel]:
                counts[pixel] += 1
                found = True
        frames_with_highlights += int(found)
    if frames < 2:
        raise ValueError("Supply at least two frames of the idle loop.")
    peak = max(counts)
    location = counts.index(peak) if peak else None
    return {
        "frames": frames,
        "threshold": threshold,
        "visible_pixels": sum(visible),
        "frames_with_highlights": frames_with_highlights,
        "fixed_bright_pixels": counts.count(frames),
        "peak_bright_frames": peak,
        "peak_bright_fraction": round(peak / frames, 6),
        "peak_xy": [location % width, location // width] if peak else None,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path)
    parser.add_argument("--width", type=int, required=True)
    parser.add_argument("--height", type=int, required=True)
    parser.add_argument("--threshold", type=int, required=True, help="RGB code value, 1 to 255")
    parser.add_argument("--round", action="store_true", help="Use only the central inscribed circle")
    parser.add_argument("--fail-on-fixed", action="store_true", help="Exit 1 for any always-bright pixel")
    args = parser.parse_args()
    if min(args.width, args.height) < 1 or not 1 <= args.threshold <= 255:
        parser.error("Dimensions must be positive and the threshold must be in 1..255.")
    try:
        with args.file.open("rb") as stream:
            result = analyze(stream, args.width, args.height, args.threshold, args.round)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(json.dumps(result))
    return int(args.fail_on_fixed and result["fixed_bright_pixels"] > 0)


if __name__ == "__main__":
    raise SystemExit(main())
