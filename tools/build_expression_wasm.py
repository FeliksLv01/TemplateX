#!/usr/bin/env python3
"""Build and export the browser-facing TemplateX expression WASM module."""

import argparse
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def run(args: list[object]) -> None:
    subprocess.run([str(value) for value in args], cwd=ROOT, check=True)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True, help="Directory that receives the JS and WASM files")
    parser.add_argument("--out-dir", default="out/cmake/expression-web")
    args = parser.parse_args()

    output = ROOT / args.out_dir
    run(["emcmake", "cmake", "-S", ROOT, "-B", output, "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DTEMPLATEX_BUILD_TESTS=OFF"])
    run(["cmake", "--build", output, "--target", "templatex_expression_wasm", "--parallel", "8"])

    destination = Path(args.output).expanduser().resolve()
    destination.mkdir(parents=True, exist_ok=True)
    for name in ("templatex_expression_wasm.js", "templatex_expression_wasm.wasm"):
        shutil.copy2(output / "bin" / name, destination / name)
    print(f"Exported TemplateX expression WASM to {destination}")


if __name__ == "__main__":
    main()
