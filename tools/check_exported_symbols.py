#!/usr/bin/env python3

import subprocess
import sys
from pathlib import Path


EXPECTED_SYMBOLS = {
    "TemplateXSetLogCallback",
    "TemplateXLoad",
    "TemplateXLoadBinary",
    "TemplateXCompileTemplateToBinary",
    "TemplateXValidateBinary",
    "TemplateXCompileTemplateToBinaryCached",
    "TemplateXRegisterComponent",
    "TemplateXDispatch",
    "TemplateXDispatchEvent",
    "TemplateXUpdateData",
    "TemplateXUpdateTheme",
    "TemplateXSetListWindow",
    "TemplateXRender",
    "TemplateXRenderWithTextMeasurer",
    "TemplateXRenderWithTypedTextMeasurer",
    "TemplateXEngineCreate",
    "TemplateXEngineDestroy",
    "TemplateXGetVersion",
    "TemplateXA2UICreate",
    "TemplateXA2UIDestroy",
    "TemplateXA2UIApply",
    "TemplateXA2UIEvent",
}


def is_libcxx_symbol(symbol: str) -> bool:
    # The static libc++ archive may weakly define this stringbuf ABI symbol.
    # It is unrelated to Yoga or TemplateX's public API.
    return symbol.startswith("_ZNKSt3__115basic_stringbuf")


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
    missing = EXPECTED_SYMBOLS - actual
    unexpected = {symbol for symbol in actual - EXPECTED_SYMBOLS if not is_libcxx_symbol(symbol)}
    if missing or unexpected:
        print(f"missing exports: {sorted(missing)}; unexpected exports: {sorted(unexpected)}", file=sys.stderr)
        return 1
    print(f"exported symbols verified: {sorted(EXPECTED_SYMBOLS)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
