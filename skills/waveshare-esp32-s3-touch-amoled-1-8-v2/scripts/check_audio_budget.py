"""Check the Lean theorems and compare the uint32 C decision with Lean's oracle."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
DRIVER = r"""
#include <inttypes.h>
#include <stdio.h>
#include "pcm_queue.h"

int main(void)
{
    uint32_t capacity, used, incoming;
    while (scanf("%" SCNu32 " %" SCNu32 " %" SCNu32, &capacity, &used, &incoming) == 3) {
        printf("%" PRIu32 "\n", pcm_next_used(capacity, used, incoming));
    }
    return feof(stdin) ? 0 : 1;
}
"""


def main():
    oracle = subprocess.check_output(
        [os.environ.get("LEAN", "lean"), "-DwarningAsError=true", "--run", str(HERE / "AudioBudget.lean")],
        text=True,
    )
    cases = [tuple(map(int, line.split())) for line in oracle.splitlines()]
    if len(cases) != 210 or (4294967295, 4294967295, 1, 4294967295) not in cases:
        raise SystemExit("Missing boundary vectors")
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        source, binary = root / "driver.c", root / "driver"
        source.write_text(DRIVER)
        subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra",
                        "-Werror", "-I", str(HERE), str(source), "-o", str(binary)], check=True)
        inputs = "".join(f"{cap} {used} {n}\n" for cap, used, n, _ in cases)
        results = subprocess.check_output([str(binary)], input=inputs, text=True).splitlines()
    if len(results) != len(cases):
        raise SystemExit("Incomplete C trace")
    for (cap, used, incoming, expected), result in zip(cases, results):
        if int(result) != expected:
            raise SystemExit(f"Mismatch at {cap=}, {used=}, {incoming=}: expected {expected}, got {result}")
    print(f"Lean checked the bounds and byte costs. C matched all {len(cases)} boundary vectors.")


if __name__ == "__main__":
    main()
