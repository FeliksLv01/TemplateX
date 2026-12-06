#!/usr/bin/env python3

import hashlib
import re
import shutil
import argparse
import tarfile
import tempfile
import urllib.request
from pathlib import Path


YOGA_COMMIT = "403c3632a198eac10694c6ec6ba6676fb43dcb76"
YOGA_SHA256 = "8bb8bc681556298c444a37b51dd8453b2c914ff7aa1672348897e86a7e23f9a9"
YOGA_URL = f"https://codeload.github.com/facebook/yoga/tar.gz/{YOGA_COMMIT}"
YOGA_PATCH_LEVEL = "templatex-symbols-v3"
YOGA_MARKER = f"{YOGA_COMMIT}+{YOGA_PATCH_LEVEL}"
ANTLR_VERSION = "4.13.2"
ANTLR_TOOL_SHA256 = "eae2dfa119a64327444672aff63e9ec35a20180dc5b8090b7a6ab85125df4d76"
ANTLR_TOOL_URL = f"https://www.antlr.org/download/antlr-{ANTLR_VERSION}-complete.jar"


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def safe_extract(archive: tarfile.TarFile, destination: Path) -> None:
    root = destination.resolve()
    for member in archive.getmembers():
        target = (destination / member.name).resolve()
        if root not in target.parents and target != root:
            raise RuntimeError(f"unsafe archive path: {member.name}")
    archive.extractall(destination)


def write_symbol_prefix(source: Path) -> None:
    symbol_pattern = re.compile(r"\bYG[A-Za-z0-9_]*\b")
    macro_pattern = re.compile(r"^\s*#\s*define\s+(YG[A-Za-z0-9_]*)", re.MULTILINE)
    symbols: set[str] = set()
    macros: set[str] = set()
    for extension in ("*.h", "*.hpp", "*.c", "*.cc", "*.cpp", "*.inc"):
        for path in (source / "yoga").rglob(extension):
            contents = path.read_text(encoding="utf-8")
            symbols.update(symbol_pattern.findall(contents))
            macros.update(macro_pattern.findall(contents))

    symbols.difference_update(macros)

    prefix = source / "templatex_yoga_prefix.h"
    lines = [
        "#pragma once",
        "",
        "#include <yoga/YGMacros.h>",
        "",
        "#undef YG_EXPORT",
        "#if defined(_WIN32)",
        "#define YG_EXPORT",
        "#else",
        "#define YG_EXPORT __attribute__((visibility(\"hidden\")))",
        "#endif",
        "",
        "#define yoga templatex_yoga",
    ]
    lines.extend(f"#define {symbol} TemplateX{symbol}" for symbol in sorted(symbols))
    lines.append("")
    prefix.write_text("\n".join(lines), encoding="utf-8")


def sync_yoga(repository_root: Path) -> None:
    destination = repository_root / "third_party" / "yoga" / "source"
    marker = destination / ".templatex-version"
    if marker.exists() and marker.read_text(encoding="utf-8").strip() == YOGA_MARKER:
        print(f"Yoga {YOGA_MARKER} already synced")
        return
    if destination.exists():
        raise RuntimeError(f"refusing to overwrite existing dependency: {destination}")

    with tempfile.TemporaryDirectory(prefix="templatex-deps-") as temp_directory:
        temp = Path(temp_directory)
        archive_path = temp / "yoga.tar.gz"
        urllib.request.urlretrieve(YOGA_URL, archive_path)
        actual = sha256(archive_path)
        if actual != YOGA_SHA256:
            raise RuntimeError(f"Yoga checksum mismatch: expected {YOGA_SHA256}, got {actual}")

        extracted = temp / "extracted"
        extracted.mkdir()
        with tarfile.open(archive_path, "r:gz") as archive:
            safe_extract(archive, extracted)

        source = extracted / f"yoga-{YOGA_COMMIT}"
        write_symbol_prefix(source)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(source), str(destination))
        marker.write_text(f"{YOGA_MARKER}\n", encoding="utf-8")
        print(f"Synced Yoga {YOGA_MARKER} to {destination}")


def sync_web_generator(repository_root: Path) -> None:
    jar = repository_root / "third_party/antlr4/tool" / f"antlr-{ANTLR_VERSION}-complete.jar"
    if jar.is_file() and sha256(jar) == ANTLR_TOOL_SHA256:
        return
    jar.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=jar.parent) as directory:
        download = Path(directory) / jar.name
        urllib.request.urlretrieve(ANTLR_TOOL_URL, download)
        if sha256(download) != ANTLR_TOOL_SHA256:
            raise RuntimeError("Web parser generator checksum mismatch")
        download.replace(jar)


if __name__ == "__main__":
    repository_root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser()
    parser.add_argument("--web-parser", action="store_true", help="also fetch the TypeScript parser generator")
    if parser.parse_args().web_parser:
        sync_web_generator(repository_root)
    sync_yoga(repository_root)
    destination = repository_root / "third_party/rapidjson/source"
    if not destination.exists():
        with tempfile.TemporaryDirectory(prefix="templatex-json-") as directory:
            archive_path = Path(directory) / "rapidjson.tar.gz"
            revision = "24b5e7a8b27f42fa16b96fc70aade9106cf7102f"
            urllib.request.urlretrieve(f"https://github.com/Tencent/rapidjson/archive/{revision}.tar.gz", archive_path)
            if sha256(archive_path) != "2d2601a82d2d3b7e143a3c8d43ef616671391034bc46891a9816b79cf2d3e7a8":
                raise RuntimeError("RapidJSON checksum mismatch")
            with tarfile.open(archive_path) as archive:
                safe_extract(archive, Path(directory))
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(Path(directory) / f"rapidjson-{revision}"), str(destination))
