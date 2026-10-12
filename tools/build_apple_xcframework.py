#!/usr/bin/env python3
"""Build binary-only iOS Core and UIKit SDKs (device + Apple Silicon simulator)."""
import argparse
import json
import plistlib
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(command):
    subprocess.run([str(value) for value in command], cwd=ROOT, check=True)


def xcode(command):
    if command[0] == "-create-xcframework":
        run(["xcodebuild", *command])
        return
    # Preserve the real xcodebuild exit status, not the formatter's.
    build = subprocess.Popen(["xcodebuild", *map(str, command)], cwd=ROOT,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    formatter = subprocess.Popen(["xcsift", "-f", "toon"], stdin=build.stdout)
    build.stdout.close()
    formatter.wait()
    if build.wait() or formatter.returncode:
        raise RuntimeError("xcodebuild / xcsift failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", default="out/apple-sdk")
    args = parser.parse_args()
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    for tool in ("cmake", "ninja", "xcodegen", "xcsift"):
        if not shutil.which(tool):
            raise RuntimeError(f"Required tool missing: {tool}")
    run(["python3", "tools/generate_component_properties.py", "--check", "--native-check"])
    with tempfile.TemporaryDirectory(prefix="templatex-apple-") as temp:
        staging = Path(temp)
        headers = staging / "Headers"
        files = ["platform/apple/templatex_swift.h", "core/document/text_measure.h",
                 "platform/common/templatex_c_api.h", "platform/common/templatex_export.h",
                 "platform/common/templatex_logging.h"]
        for name in files:
            destination = headers / name
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, destination)
        (headers / "module.modulemap").write_text(
            'module TemplateXCore { requires cplusplus\n'
            '  header "platform/apple/templatex_swift.h"\n  export *\n}\n')
        spec = {
            "name": "TemplateXSDK", "options": {"deploymentTarget": {"iOS": "15.0"}},
            "targets": {"TemplateXApple": {
                "type": "framework", "platform": "iOS",
                "sources": [{"path": str(ROOT / "platform/apple/swift")}],
                "settings": {"base": {
                    "PRODUCT_BUNDLE_IDENTIFIER": "com.templatex.apple",
                    "MACH_O_TYPE": "staticlib", "DEFINES_MODULE": "YES",
                    "BUILD_LIBRARY_FOR_DISTRIBUTION": "YES", "SKIP_INSTALL": "NO",
                    "GENERATE_INFOPLIST_FILE": "YES", "CODE_SIGNING_ALLOWED": "NO",
                    "SWIFT_VERSION": "5.9", "SWIFT_OBJC_INTEROP_MODE": "objcxx",
                    "ARCHS": "arm64", "ONLY_ACTIVE_ARCH": "NO",
                    "CLANG_CXX_LANGUAGE_STANDARD": "c++20",
                    "SWIFT_INCLUDE_PATHS": str(headers), "HEADER_SEARCH_PATHS": str(headers),
                }},
            }},
        }
        spec_path = staging / "project.json"
        spec_path.write_text(json.dumps(spec))
        run(["xcodegen", "generate", "--spec", spec_path])
        libraries, frameworks = [], []
        for platform, sdk in (("ios-device", "iphoneos"), ("ios", "iphonesimulator")):
            run(["python3", "tools/build_demo.py", platform, "--config", "Release"])
            library = ROOT / "out/cmake" / platform / "lib/libTemplateX.a"
            run(["python3", "tools/check_yoga_symbols.py", library])
            libraries += ["-library", str(library), "-headers", str(headers)]
            archive = staging / f"{sdk}.xcarchive"
            xcode(["archive", "-project", staging / "TemplateXSDK.xcodeproj",
                   "-scheme", "TemplateXApple", "-configuration", "Release",
                   "-destination", "generic/platform=" + ("iOS" if sdk == "iphoneos" else "iOS Simulator"),
                   "-archivePath", archive])
            framework = archive / "Products/Library/Frameworks/TemplateXApple.framework"
            triple = "arm64-apple-ios" + ("-simulator" if sdk == "iphonesimulator" else "")
            interface = framework / "Modules/TemplateXApple.swiftmodule" / f"{triple}.swiftinterface"
            sdk_path = subprocess.check_output(["xcrun", "--sdk", sdk, "--show-sdk-path"], text=True).strip()
            # Swift/C++ archive builds can skip automatic interface verification.
            # Load the textual interface using only exported headers, not Core source paths.
            run(["xcrun", "swift-frontend", "-typecheck-module-from-interface", interface,
                 "-module-name", "TemplateXApple", "-target", "arm64-apple-ios15.0" +
                 ("-simulator" if sdk == "iphonesimulator" else ""), "-sdk", sdk_path,
                 "-I", headers, "-cxx-interoperability-mode=default", "-Xcc", "-std=c++20"])
            frameworks += ["-framework", str(framework)]
        for name, inputs in (("TemplateXCore", libraries), ("TemplateXApple", frameworks)):
            bundle = staging / f"{name}.xcframework"
            xcode(["-create-xcframework", *inputs, "-output", bundle])
            destination = output / bundle.name
            if destination.exists():
                if destination.is_symlink() or plistlib.loads((destination / "Info.plist").read_bytes()).get("CFBundlePackageType") != "XFWK":
                    raise RuntimeError(f"Refusing to replace a non-XCFramework output: {destination}")
                # Keep the previous generated bundle recoverable; do not merge stale slices.
                backup = Path(tempfile.mkdtemp(prefix="previous-", dir=output))
                shutil.move(destination, backup / destination.name)
            shutil.move(bundle, destination)
        shutil.copytree(ROOT / "catalog/a2ui", output / "catalogs", dirs_exist_ok=True)
        (output / "manifest.json").write_text(json.dumps({
            "sourceRevision": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
            "sourceDirty": bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True).strip()),
            "platforms": ["ios-arm64", "ios-arm64-simulator"],
            "modules": ["TemplateXCore", "TemplateXApple"],
            "xcode": subprocess.check_output(["xcodebuild", "-version"], text=True).strip(),
        }, indent=2) + "\n")
    print(f"iOS binary SDK exported to {output}")


if __name__ == "__main__":
    main()
