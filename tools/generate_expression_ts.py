#!/usr/bin/env python3
"""Generate the Web parser from the same grammar as the native expression parser."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
import shutil

ROOT = Path(__file__).resolve().parents[1]
GRAMMAR = ROOT / "core/expression/TemplateXExpression.g4"
JAR = ROOT / "third_party/antlr4/tool/antlr-4.13.2-complete.jar"
OUTPUT = ROOT / "platform/web/generated_expression"
FILES = ("TemplateXExpressionLexer.ts", "TemplateXExpressionParser.ts")
PRETTIER = ROOT / "examples/web/node_modules/.bin/prettier"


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


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if not JAR.is_file():
        raise SystemExit("ANTLR 4.13.2 tool missing; run python3 tools/sync_deps.py --web-parser")
    if not PRETTIER.is_file():
        raise SystemExit("TypeScript generation requires npm ci in examples/web (Prettier)")
    java_home = os.environ.get("JAVA_HOME") or find_java_home()
    java = str(Path(java_home) / "bin/java") if java_home else "java"
    with tempfile.TemporaryDirectory(prefix="templatex-expression-ts-") as temporary:
        destination = Path(temporary)
        subprocess.run([java, "-jar", str(JAR), "-Dlanguage=TypeScript", "-no-listener",
                        "-Xexact-output-dir", "-o", str(destination), str(GRAMMAR.relative_to(ROOT))],
                       check=True, cwd=ROOT)
        OUTPUT.mkdir(parents=True, exist_ok=True)
        for name in FILES:
            generated = destination / name
            checked_in = OUTPUT / name
            formatted = subprocess.run(
                [str(PRETTIER), "--stdin-filepath", str(checked_in), "--config", str(ROOT / ".prettierrc.json")],
                input=generated.read_text(), text=True, capture_output=True, check=True,
            ).stdout
            if args.check:
                if not checked_in.is_file() or formatted != checked_in.read_text():
                    raise SystemExit(f"stale generated parser: {checked_in}; run python3 tools/generate_expression_ts.py")
            else:
                checked_in.write_text(formatted)


if __name__ == "__main__":
    main()
