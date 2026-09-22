#!/usr/bin/env python3

import subprocess
import sys
from pathlib import Path


EXPECTED_SYMBOLS = {
    "TemplateXLoad",
    "TemplateXDispatch",
    "TemplateXDispatchEvent",
    "TemplateXUpdateData",
    "TemplateXRender",
    "TemplateXRenderWithTextMeasurer",
    "TemplateXEngineCreate",
    "TemplateXEngineDestroy",
    "TemplateXGetVersion",
}


def exported_symbols(binary: Path) -> set[str]:
    if sys.platform == "darwin":
        command = ["nm", "-gUj", str(binary)]
        result = subprocess.run(command, check=True, capture_output=True, text=True)
        return {line.strip().removeprefix("_") for line in result.stdout.splitlines() if line.strip()}
    command = ["nm", "-D", "--defined-only", "--format=posix", str(binary)]
    result = subprocess.run(command, check=True, capture_output=True, text=True)
    return {line.split()[0] for line in result.stdout.splitlines() if line.strip()}


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: check_exported_symbols.py <binary>", file=sys.stderr)
        return 2
    binary = Path(sys.argv[1])
    actual = exported_symbols(binary)
    if actual != EXPECTED_SYMBOLS:
        print(f"unexpected exported symbols: {sorted(actual)}", file=sys.stderr)
        return 1
    print(f"exported symbols verified: {sorted(actual)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
