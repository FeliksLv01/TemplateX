#!/usr/bin/env python3
"""Build one static iOS SDK for arm64 devices and arm64 simulators."""
import argparse
import json
import plistlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run(command):
    subprocess.run([str(value) for value in command], cwd=ROOT, check=True)


def xcode(command):
    if command[0] == "-create-xcframework":
        run(["xcodebuild", *command])
        return
    formatted_build(["xcodebuild", *command])


def formatted_build(command):
    # Preserve the compiler's exit status, not the formatter's.
    build = subprocess.run(list(map(str, command)), cwd=ROOT,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    # Successful standalone Swift checks may emit no text; xcsift rejects an
    # empty input stream. Report the actual exit status in that case.
    diagnostics = build.stdout or f"Compiler exit status: {build.returncode} (no diagnostics)\n".encode()
    formatter = subprocess.run(["xcsift", "-f", "toon", "-w"], input=diagnostics)
    if build.returncode or formatter.returncode:
        raise RuntimeError("Build / xcsift failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", default="out/apple-sdk")
    args = parser.parse_args()
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    for tool in ("cmake", "ninja", "xcodegen", "xcsift"):
        if not shutil.which(tool):
            raise RuntimeError(f"Required tool missing: {tool}")
    run([sys.executable, "tools/generate_component_properties.py", "--check", "--native-check"])
    with tempfile.TemporaryDirectory(prefix="templatex-apple-") as temp:
        staging = Path(temp)
        headers = staging / "Headers"
        files = ["platform/ios/templatex_swift.h", "core/layout/text_measure.h",
                 "platform/common/templatex_c_api.h", "platform/common/templatex_export.h",
                 "platform/common/templatex_logging.h"]
        for name in files:
            destination = headers / name
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, destination)
        (headers / "module.modulemap").write_text(
            'module TemplateXCore { requires cplusplus\n'
            '  header "platform/ios/templatex_swift.h"\n  export *\n}\n')
        spec = {
            "name": "TemplateXSDK", "options": {"deploymentTarget": {"iOS": "15.0"}},
            "targets": {"TemplateX": {
                "type": "framework", "platform": "iOS",
                "sources": [{"path": str(ROOT / "platform/ios" / layer)}
                            for layer in ("api", "renderer", "components", "views", "generated")],
                "settings": {"base": {
                    "PRODUCT_BUNDLE_IDENTIFIER": "com.templatex.sdk",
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
        frameworks = []
        for platform, sdk in (("ios-device", "iphoneos"), ("ios", "iphonesimulator")):
            run([sys.executable, "tools/build_demo.py", platform, "--config", "Release"])
            library = ROOT / "out/cmake" / platform / "lib/libTemplateX.a"
            run([sys.executable, "tools/check_yoga_symbols.py", library])
            archive = staging / f"{sdk}.xcarchive"
            xcode(["archive", "-project", staging / "TemplateXSDK.xcodeproj",
                   "-scheme", "TemplateX", "-configuration", "Release",
                   "-destination", "generic/platform=" + ("iOS" if sdk == "iphoneos" else "iOS Simulator"),
                   "-archivePath", archive])
            framework = archive / "Products/Library/Frameworks/TemplateX.framework"
            # A single static framework owns both Swift/UIKit and the C++ runtime.
            # Keep the Core Clang module private to compilation, not distribution.
            merged = staging / f"{sdk}-TemplateX.a"
            run(["xcrun", "libtool", "-static", "-o", merged, framework / "TemplateX", library])
            shutil.copy2(merged, framework / "TemplateX")
            triple = "arm64-apple-ios" + ("-simulator" if sdk == "iphonesimulator" else "")
            interface = framework / "Modules/TemplateX.swiftmodule" / f"{triple}.swiftinterface"
            if any(f"import {name}" in interface.read_text() for name in ("TemplateXCore", "CxxStdlib")):
                raise RuntimeError("The public Swift interface exposes a private C++ module")
            if "TemplateSynchronousEngine" in interface.read_text():
                raise RuntimeError("The public Swift interface exposes the synchronous testing engine")
            if "class TemplateView" not in interface.read_text() or "class TemplateRender" in interface.read_text():
                raise RuntimeError("The public Swift view boundary is incorrect")
            sdk_path = subprocess.check_output(["xcrun", "--sdk", sdk, "--show-sdk-path"], text=True).strip()
            # Swift/C++ archive builds can skip automatic interface verification.
            # Verify only the distributed framework. No Core headers or module paths.
            formatted_build(["xcrun", "--sdk", sdk, "swift-frontend", "-typecheck-module-from-interface", interface,
                 "-module-name", "TemplateX", "-target", "arm64-apple-ios15.0" +
                 ("-simulator" if sdk == "iphonesimulator" else ""), "-sdk", sdk_path,
                 "-F", framework.parent])
            validate_consumer(framework, sdk_path, sdk == "iphonesimulator", staging)
            frameworks += ["-framework", str(framework)]
        for name, inputs in (("TemplateX", frameworks),):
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
        # Retire the old two-bundle outputs only after the replacement is validated.
        for old_name in ("TemplateXCore", "TemplateXApple"):
            old_bundle = output / f"{old_name}.xcframework"
            if old_bundle.exists():
                if old_bundle.is_symlink() or plistlib.loads((old_bundle / "Info.plist").read_bytes()).get("CFBundlePackageType") != "XFWK":
                    raise RuntimeError(f"Refusing to move a non-XCFramework output: {old_bundle}")
                backup = Path(tempfile.mkdtemp(prefix="previous-", dir=output))
                shutil.move(old_bundle, backup / old_bundle.name)
        shutil.copytree(ROOT / "catalog/a2ui", output / "catalogs", dirs_exist_ok=True)
        (output / "manifest.json").write_text(json.dumps({
            "sourceRevision": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(),
            "sourceDirty": bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True).strip()),
            "platforms": ["ios-arm64", "ios-arm64-simulator"],
            "modules": ["TemplateX"], "linkage": "static",
            "validation": {"publicInterface": True, "isolatedSwiftConsumer": True,
                           "consumerCxxInteropRequired": False, "synchronousEngine": "Testing SPI",
                           "applicationEntry": "TemplateView"},
            "xcode": subprocess.check_output(["xcodebuild", "-version"], text=True).strip(),
        }, indent=2) + "\n")
    print(f"iOS binary SDK exported to {output}")


def validate_consumer(framework, sdk_path, simulator, staging):
    """Compile and link a pure Swift consumer from the public textual interface."""
    consumer = staging / ("consumer-simulator" if simulator else "consumer-device")
    consumer.mkdir()
    public_framework = consumer / framework.name
    shutil.copytree(framework, public_framework)
    for binary_module in (public_framework / "Modules/TemplateX.swiftmodule").glob("*.swiftmodule"):
        binary_module.unlink()
    source = consumer / "Consumer.swift"
    source.write_text('import TemplateX\nimport UIKit\n'
                      '@MainActor private struct ConsumerTheme: TemplateThemeTokenProvider {\n'
                      '  func snapshot() throws -> TemplateThemeTokens { TemplateThemeTokens(font: ["body": TemplateThemeFont(fontSize: 14)]) }\n}\n'
                      '@MainActor public func makeView(loader: TemplateImageLoader) -> TemplateView {\n'
                      '  try? TemplateConfiguration.configure(themeTokenProvider: ConsumerTheme())\n'
                      '  _ = TemplateLogging.setLogCallback(nil)\n'
                      '  let _: TemplateLogLevel = .warning\n'
                      '  let view = TemplateView(frame: CGRect(x: 0, y: 0, width: 320, height: 100), imageLoader: loader)\n'
                      '  view.loadTemplate(#"{"template":{"root":{"id":"root","type":"Text","props":{"text":"Sample"}}},"data":{}}"#)\n'
                      '  view.updateData("{}")\n'
                      '  return view\n}\n')
    formatted_build(["xcrun", "--sdk", "iphonesimulator" if simulator else "iphoneos", "swiftc",
         source, "-emit-library", "-o", consumer / "libConsumer.dylib",
         "-target", "arm64-apple-ios15.0" + ("-simulator" if simulator else ""),
         "-sdk", sdk_path, "-F", consumer, "-framework", "TemplateX", "-lc++",
         "-module-cache-path", consumer / "module-cache"])
    archs = subprocess.check_output(["xcrun", "lipo", "-archs", public_framework / "TemplateX"], text=True).strip()
    if archs != "arm64":
        raise RuntimeError(f"Unexpected distributed architectures: {archs}")


if __name__ == "__main__":
    main()
