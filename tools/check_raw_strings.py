#!/usr/bin/env python3
"""Ratchet check preventing new raw-string comparisons in renderer/component code."""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATTERN = re.compile(
    r"""(?:==|!=)\s*"[a-zA-Z_-]+"|case\s+"[a-zA-Z_-]+"|^\s*"[a-zA-Z_-]+"(?:\s*,\s*"[a-zA-Z_-]+")*\s*->"""
)
SCAN_ROOTS = [
    "core/renderer",
    "platform/ios/components",
    "platform/ios/renderer",
    "platform/ios/views",
    "platform/android/library/src/main/java/com/templatex/android/components",
    "platform/android/library/src/main/java/com/templatex/android/renderer",
    "platform/android/library/src/main/java/com/templatex/android/views",
]
SUFFIXES = {".cc", ".h", ".swift", ".kt"}

# Remaining comparisons at the legacy JSON template input boundary.
BASELINE = {
    "core/renderer/template_assembler_input.cc": 2,
}


def main() -> int:
    failures = []
    for rel_root in SCAN_ROOTS:
        for path in sorted((ROOT / rel_root).rglob("*")):
            if path.suffix not in SUFFIXES:
                continue
            rel = str(path.relative_to(ROOT))
            count = sum(1 for line in path.read_text().splitlines() if PATTERN.search(line))
            limit = BASELINE.get(rel, 0)
            if count > limit:
                failures.append(f"{rel}: found {count} raw-string comparisons (limit {limit})")
    if failures:
        print(
            "New raw-string comparisons detected. Define closed vocabularies as string-literal union "
            "types in catalog/shared/types.ts and use generated enums / core/base/string_enum.h:",
            file=sys.stderr,
        )
        print("\n".join(failures), file=sys.stderr)
        return 1
    print("Raw-string comparison ratchet check passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
