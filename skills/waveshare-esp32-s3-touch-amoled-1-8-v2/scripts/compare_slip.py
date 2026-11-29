"""Compare one pre-decoder SLIP data frame against a known public binary range."""
import argparse
from pathlib import Path


def decode(frame):
    if len(frame) < 2 or frame[0] != 0xC0 or frame[-1] != 0xC0:
        raise ValueError("Incomplete frame: need both SLIP delimiters")
    data = bytearray()
    escaped = False
    for value in frame[1:-1]:
        if escaped:
            if value not in (0xDC, 0xDD):
                raise ValueError("Invalid SLIP escape")
            data.append(0xC0 if value == 0xDC else 0xDB)
            escaped = False
        elif value == 0xC0:
            raise ValueError("Interior delimiter: select exactly one data frame")
        elif value == 0xDB:
            escaped = True
        else:
            data.append(value)
    if escaped:
        raise ValueError("Incomplete escape before closing delimiter")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path, help="public reference image")
    parser.add_argument("frame", type=Path, help="raw bytes of one framed response payload")
    parser.add_argument("--offset", required=True, type=lambda s: int(s, 0), help="offset into the reference file")
    parser.add_argument("--length", required=True, type=lambda s: int(s, 0), help="expected payload length")
    args = parser.parse_args()
    if args.offset < 0 or args.length <= 0:
        parser.error("offset must be nonnegative and length positive")
    with args.binary.open("rb") as reference:
        reference.seek(args.offset)
        expected = reference.read(args.length)
    if len(expected) != args.length:
        parser.error("range extends past reference image")
    try:
        got = decode(args.frame.read_bytes())
    except ValueError as exc:
        parser.exit(1, f"{exc}\n")
    print(f"Expected {len(expected)} bytes. Received {len(got)}.")
    if expected == got:
        print("Exact match.")
        return
    start = next((i for i, (a, b) in enumerate(zip(expected, got)) if a != b), min(len(got), len(expected)))
    loss = len(expected) - len(got)
    if loss > 0 and got[start:] == expected[start + loss:]:
        print(f"Consistent with one missing span of {loss} bytes at reference offsets "
              f"[{args.offset + start:#x}, {args.offset + start + loss:#x}).")
    else:
        print(f"First difference at reference offset {args.offset + start:#x}.")
    raise SystemExit(1)


if __name__ == "__main__":
    main()
