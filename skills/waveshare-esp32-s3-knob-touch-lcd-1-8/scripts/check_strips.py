"""Check the Lean model and compare its vectors with a native C++17 build."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
HARNESS = """
#include "strip_rows.hpp"
#include <iostream>
int main() {
    std::uint32_t row;
    while (std::cin >> row) std::cout << strip_rows(row) << '\\n';
    return std::cin.eof() ? 0 : 1;
}
"""


def main():
    proof = subprocess.run([os.environ.get("LEAN", "lean"), "--run", str(HERE / "StripBounds.lean")],
                           stdout=subprocess.PIPE, text=True)
    if proof.returncode:
        raise SystemExit(proof.stdout or "Lean could not check the model.")
    output = proof.stdout
    vectors = [tuple(map(int, line.split())) for line in output.splitlines()]
    rows = [row for row, _ in vectors]
    if rows != [*range(362), 65535, 4294967295]:
        raise SystemExit("The oracle omitted a visible row or boundary case.")
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        source = root / "main.cpp"
        source.write_text(HARNESS)
        binary = root / ("check.exe" if os.name == "nt" else "check")
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-I", str(HERE),
                        str(source), "-o", str(binary)], check=True)
        observed = subprocess.check_output([str(binary)], input="".join(f"{r}\n" for r in rows),
                                           text=True).splitlines()
    if len(observed) != len(vectors):
        raise SystemExit("The native implementation returned an incomplete trace.")
    for (row, expected), actual in zip(vectors, observed):
        if int(actual) != expected:
            raise SystemExit(f"Row {row}: C++ returned {actual}, Lean expected {expected}")
    print(f"Lean proofs checked. C++ matched {len(rows)} row positions and boundary cases.")


if __name__ == "__main__":
    main()
