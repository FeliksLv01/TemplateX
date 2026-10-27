#!/usr/bin/env python3
"""Build the independent CMake library for host, iOS, Android or Web."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from build_expression_wasm import find_java_home

ROOT = Path(__file__).resolve().parents[1]

def run(args):
    env = os.environ.copy()
    java_home = find_java_home()
    if java_home:
        env["JAVA_HOME"] = java_home
    subprocess.run([str(x) for x in args], cwd=ROOT, env=env, check=True)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("platform", choices=["host", "ios", "ios-device", "android", "web"])
    parser.add_argument("--config", choices=["Debug", "Release", "RelWithDebInfo"], default="Debug")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--android-abi", choices=["arm64-v8a", "x86_64"], default="arm64-v8a")
    parser.add_argument("--android-api", type=int, default=26)
    args = parser.parse_args()
    options = [f"-DCMAKE_BUILD_TYPE={args.config}", f"-DPython3_EXECUTABLE={sys.executable}",
               "-DTEMPLATEX_BUILD_TESTS=" + ("ON" if args.platform == "host" else "OFF")]
    configure = ["cmake"]
    output = ROOT / "out/cmake" / args.platform
    target = "templatex_static"
    if args.platform.startswith("ios"):
        simulator = args.platform == "ios"
        sdk = subprocess.check_output(["xcrun", "--sdk", "iphonesimulator" if simulator else "iphoneos", "--show-sdk-path"], text=True).strip()
        options += ["-DCMAKE_SYSTEM_NAME=iOS", f"-DCMAKE_OSX_SYSROOT={sdk}",
                    "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0",
                    "-DTEMPLATEX_BUILD_SHARED=OFF"]
    elif args.platform == "android":
        sdk = Path(os.environ.get("ANDROID_HOME", str(Path.home() / "Library/Android/sdk")))
        configured = os.environ.get("ANDROID_NDK_HOME") or os.environ.get("ANDROID_NDK_ROOT")
        candidates = sorted((sdk / "ndk").glob("*/build/cmake/android.toolchain.cmake"))
        if configured:
            toolchain = Path(configured) / "build/cmake/android.toolchain.cmake"
        elif len(candidates) == 1:
            toolchain = candidates[0]
        else:
            raise RuntimeError("Set ANDROID_NDK_HOME to select an installed NDK")
        options += [f"-DCMAKE_TOOLCHAIN_FILE={toolchain}", f"-DANDROID_ABI={args.android_abi}",
                    f"-DANDROID_PLATFORM=android-{args.android_api}", "-DANDROID_STL=c++_static",
                    "-DTEMPLATEX_BUILD_SHARED=OFF"]
        output = output / args.android_abi
        target = "templatex_jni"
    elif args.platform == "web":
        configure = ["emcmake", "cmake"]
        options += ["-DTEMPLATEX_ENABLE_YOGA=OFF", "-DTEMPLATEX_BUILD_SHARED=OFF"]
        target = "templatex_wasm"
    run(configure + ["-S", ROOT, "-B", output, "-G", "Ninja"] + options)
    run(["cmake", "--build", output, "--target", target, "--parallel", args.jobs])
    if args.platform == "android":
        dest = ROOT / "platform/android/library/src/main/jniLibs" / args.android_abi
        dest.mkdir(parents=True, exist_ok=True)
        shutil.copy2(output / "lib/libtemplatex_jni.so", dest)
        assets = ROOT / "examples/android/app/src/main/assets"
        assets.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / "examples/shared/check-box.json", assets)
        shutil.copy2(ROOT / "examples/shared/text-field.json", assets)
        shutil.copy2(ROOT / "examples/shared/card.json", assets)
        shutil.copy2(ROOT / "examples/shared/theme.json", assets)
        shutil.copy2(ROOT / "examples/shared/example-theme.json", assets)
        shutil.copy2(ROOT / "examples/shared/list-stress.json", assets)
        shutil.copy2(ROOT / "examples/shared/scroll.json", assets)
        shutil.copy2(ROOT / "examples/shared/a2ui-list.json", assets)
        shutil.copy2(ROOT / "examples/shared/typed-list.json", assets)
        shutil.copy2(ROOT / "examples/shared/virtual-list.json", assets)
        shutil.copy2(ROOT / "examples/shared/rich-list.json", assets)
        shutil.copy2(ROOT / "examples/shared/horizontal-list.json", assets)
    if args.platform == "web":
        dest = ROOT / "examples/web/public/engine"
        dest.mkdir(parents=True, exist_ok=True)
        for name in ["templatex_wasm.js", "templatex_wasm.wasm"]:
            shutil.copy2(output / "bin" / name, dest)

if __name__ == "__main__":
    main()
