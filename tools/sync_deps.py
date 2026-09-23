#!/usr/bin/env python3

import hashlib
import re
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request
from pathlib import Path


YOGA_VERSION = "3.2.1"
YOGA_SHA256 = "86b399ac31fd820d8ffa823c3fae31bb690b6fc45301b2a8a966c09b5a088b55"
YOGA_URL = f"https://github.com/facebook/yoga/archive/refs/tags/v{YOGA_VERSION}.tar.gz"
YOGA_PATCH_LEVEL = "templatex-symbols-v3"
YOGA_MARKER = f"{YOGA_VERSION}+{YOGA_PATCH_LEVEL}"
ANTLR_VERSION = "4.13.2"
ANTLR_MARKER = f"{ANTLR_VERSION}+templatex-minimal-v1"
ANTLR_SOURCE_SHA256 = "9f18272a9b32b622835a3365f850dd1063d60f5045fb1e12ce475ae6e18a35bb"
ANTLR_TOOL_SHA256 = "eae2dfa119a64327444672aff63e9ec35a20180dc5b8090b7a6ab85125df4d76"
ANTLR_SOURCE_URL = f"https://github.com/antlr/antlr4/archive/refs/tags/{ANTLR_VERSION}.tar.gz"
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

        source = extracted / f"yoga-{YOGA_VERSION}"
        write_symbol_prefix(source)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(source), str(destination))
        marker.write_text(f"{YOGA_MARKER}\n", encoding="utf-8")
        print(f"Synced Yoga {YOGA_MARKER} to {destination}")


def write_antlr_sources(source: Path) -> None:
    sources = sorted((source / "runtime" / "src").rglob("*.cpp"))
    lines = ["antlr4_runtime_sources = ["]
    for path in sources:
        relative = path.relative_to(source).as_posix()
        lines.append(f'  "source/{relative}",')
    lines.extend(["]", ""])
    (source / "templatex_sources.gni").write_text("\n".join(lines), encoding="utf-8")


def apply_antlr_patch(repository_root: Path) -> None:
    patch_file = repository_root / "third_party" / "antlr4" / "minimal-runtime.patch"
    parser_header = repository_root / "third_party" / "antlr4" / "source" / "runtime" / "src" / "Parser.h"
    if parser_header.exists() and "compileParseTreePattern" not in parser_header.read_text(encoding="utf-8"):
        return
    command = ["git", "apply", "--unidiff-zero", "--directory=third_party/antlr4/source"]
    check = subprocess.run(command + ["--check", str(patch_file)],
                           cwd=repository_root, capture_output=True, text=True)
    if check.returncode != 0:
        raise RuntimeError(f"ANTLR minimal-runtime patch does not apply: {check.stderr.strip()}")
    subprocess.run(command + [str(patch_file)], cwd=repository_root, check=True)


def sync_antlr(repository_root: Path) -> None:
    dependency_root = repository_root / "third_party" / "antlr4"
    source_destination = dependency_root / "source"
    tool_destination = dependency_root / "tool" / f"antlr-{ANTLR_VERSION}-complete.jar"
    marker = source_destination / ".templatex-version"
    source_version = marker.read_text(encoding="utf-8").strip() if marker.exists() else ""
    source_ready = source_version in (ANTLR_VERSION, ANTLR_MARKER)
    tool_ready = tool_destination.exists() and sha256(tool_destination) == ANTLR_TOOL_SHA256
    if source_ready and tool_ready:
        apply_antlr_patch(repository_root)
        marker.write_text(f"{ANTLR_MARKER}\n", encoding="utf-8")
        print(f"ANTLR {ANTLR_MARKER} already synced")
        return
    if source_destination.exists() or tool_destination.exists():
        raise RuntimeError(f"refusing to overwrite existing ANTLR dependency: {dependency_root}")

    with tempfile.TemporaryDirectory(prefix="templatex-antlr-") as temp_directory:
        temp = Path(temp_directory)
        archive_path = temp / "antlr4.tar.gz"
        tool_path = temp / tool_destination.name
        urllib.request.urlretrieve(ANTLR_SOURCE_URL, archive_path)
        urllib.request.urlretrieve(ANTLR_TOOL_URL, tool_path)
        source_actual = sha256(archive_path)
        tool_actual = sha256(tool_path)
        if source_actual != ANTLR_SOURCE_SHA256:
            raise RuntimeError(
                f"ANTLR source checksum mismatch: expected {ANTLR_SOURCE_SHA256}, got {source_actual}"
            )
        if tool_actual != ANTLR_TOOL_SHA256:
            raise RuntimeError(
                f"ANTLR tool checksum mismatch: expected {ANTLR_TOOL_SHA256}, got {tool_actual}"
            )

        extracted = temp / "extracted"
        extracted.mkdir()
        with tarfile.open(archive_path, "r:gz") as archive:
            safe_extract(archive, extracted)
        upstream = extracted / f"antlr4-{ANTLR_VERSION}"
        source_destination.mkdir(parents=True)
        shutil.move(str(upstream / "runtime" / "Cpp" / "runtime"), str(source_destination / "runtime"))
        shutil.copy2(upstream / "LICENSE.txt", source_destination / "LICENSE.txt")
        write_antlr_sources(source_destination)
        apply_antlr_patch(repository_root)
        marker.write_text(f"{ANTLR_MARKER}\n", encoding="utf-8")
        tool_destination.parent.mkdir(parents=True)
        shutil.move(str(tool_path), str(tool_destination))
        print(f"Synced ANTLR {ANTLR_MARKER} runtime and generator")


if __name__ == "__main__":
    repository_root = Path(__file__).resolve().parents[1]
    sync_yoga(repository_root)
    sync_antlr(repository_root)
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
