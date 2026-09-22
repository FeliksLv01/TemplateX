#!/usr/bin/env python3

import subprocess
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_yoga_symbols.py <static-library>", file=sys.stderr)
        return 2
    library = Path(sys.argv[1])
    raw = subprocess.run(["nm", str(library)], check=True, capture_output=True, text=True).stdout
    demangled = subprocess.run(
        ["c++filt"],
        input=raw,
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    failures = [line for line in raw.splitlines() if " _YG" in line]
    failures.extend(line for line in demangled.splitlines() if "facebook::yoga::" in line)
    if failures:
        print("unprefixed Yoga symbols found:", file=sys.stderr)
        print("\n".join(failures[:20]), file=sys.stderr)
        return 1
    print("Yoga symbol namespace verified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
