#!/usr/bin/env python3
"""Build and export the browser-facing TemplateX expression WASM module."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess



ROOT = Path(__file__).resolve().parents[1]


def find_java_home() -> str | None:
    configured = os.environ.get("JAVA_HOME")
    if configured:
        return configured
    brew = shutil.which("brew")
    if brew:
        for formula in ("openjdk@17", "openjdk"):
            result = subprocess.run(
                [brew, "--prefix", formula], capture_output=True, text=True, check=False
            )
            if result.returncode == 0:
                candidate = Path(result.stdout.strip()) / "libexec/openjdk.jdk/Contents/Home"
                if (candidate / "bin/java").exists():
                    return str(candidate)
    return None


def run(args: list[object], env: dict[str, str]) -> None:
    subprocess.run([str(value) for value in args], cwd=ROOT, env=env, check=True)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", required=True, help="Directory that receives the JS and WASM files")
    parser.add_argument("--out-dir", default="out/cmake/expression-web")
    args = parser.parse_args()

    env = os.environ.copy()
    java_home = find_java_home()
    if not java_home:
        raise RuntimeError("Java 17 is required; set JAVA_HOME before building expression WASM")
    env["JAVA_HOME"] = java_home

    output = ROOT / args.out_dir
    run(["emcmake", "cmake", "-S", ROOT, "-B", output, "-G", "Ninja",
         "-DCMAKE_BUILD_TYPE=Release", "-DTEMPLATEX_BUILD_TESTS=OFF"], env)
    run(["cmake", "--build", output, "--target", "templatex_expression_wasm", "--parallel", "8"], env)

    destination = Path(args.output).expanduser().resolve()
    destination.mkdir(parents=True, exist_ok=True)
    for name in ("templatex_expression_wasm.js", "templatex_expression_wasm.wasm"):
        shutil.copy2(output / "bin" / name, destination / name)
    print(f"Exported TemplateX expression WASM to {destination}")


if __name__ == "__main__":
    main()
