#!/usr/bin/env python3
"""Build and export the browser-facing TemplateX expression WASM module."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess

from sync_deps import apply_antlr_patch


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
    parser.add_argument("--gn", default=os.environ.get("GN", shutil.which("gn") or "/tmp/templatex-gn"))
    parser.add_argument("--out-dir", default="out/expression-web")
    args = parser.parse_args()

    env = os.environ.copy()
    java_home = find_java_home()
    if not java_home:
        raise RuntimeError("Java 17 is required; set JAVA_HOME before building expression WASM")
    env["JAVA_HOME"] = java_home

    apply_antlr_patch(ROOT)
    output = ROOT / args.out_dir
    options = " ".join(
        key + "=" + json.dumps(value)
        for key, value in {
            "target_os": "wasm",
            "target_cpu": "wasm32",
            "templatex_enable_tests": False,
            "templatex_enable_examples": False,
            "templatex_enable_yoga": False,
        }.items()
    )
    run([args.gn, "gen", output, "--args=" + options], env)
    run(["ninja", "-C", output, "templatex_expression_wasm"], env)

    destination = Path(args.output).expanduser().resolve()
    destination.mkdir(parents=True, exist_ok=True)
    for name in ("templatex_expression_wasm.js", "templatex_expression_wasm.wasm"):
        shutil.copy2(output / name, destination / name)
    print(f"Exported TemplateX expression WASM to {destination}")


if __name__ == "__main__":
    main()
