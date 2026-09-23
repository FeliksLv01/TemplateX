#!/usr/bin/env python3
"""Build the same GN core for host, iOS, Android or Web demo."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
from sync_deps import apply_antlr_patch

ROOT = Path(__file__).resolve().parents[1]

def run(args):
    subprocess.run([str(x) for x in args], cwd=ROOT, check=True)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("platform", choices=["host", "ios", "ios-device", "android", "web"])
    parser.add_argument("--gn", default=os.environ.get("GN", shutil.which("gn") or "/tmp/templatex-gn"))
    parser.add_argument("--android-abi", choices=["arm64-v8a", "x86_64"], default="arm64-v8a")
    args = parser.parse_args()
    apply_antlr_patch(ROOT)
    values = {"templatex_enable_tests": False, "templatex_enable_examples": False}
    output = ROOT / "out" / args.platform
    target = "templatex_static"
    if args.platform.startswith("ios"):
        simulator = args.platform == "ios"
        sdk = subprocess.check_output(["xcrun", "--sdk", "iphonesimulator" if simulator else "iphoneos", "--show-sdk-path"], text=True).strip()
        values.update(target_os="ios", target_cpu="arm64", templatex_target_flags=["-target", "arm64-apple-ios15.0" + ("-simulator" if simulator else ""), "-isysroot", sdk])
    elif args.platform == "android":
        sdk = Path(os.environ.get("ANDROID_HOME", str(Path.home() / "Library/Android/sdk")))
        ndk = Path(os.environ.get("ANDROID_NDK_HOME", str(sdk / "ndk/27.0.12077973")))
        compiler = ndk / "toolchains/llvm/prebuilt/darwin-x86_64/bin"
        triple = "aarch64-linux-android26" if args.android_abi == "arm64-v8a" else "x86_64-linux-android26"
        values.update(target_os="android", target_cpu="arm64" if args.android_abi == "arm64-v8a" else "x64", templatex_cc=str(compiler / "clang"), templatex_cxx=str(compiler / "clang++"), templatex_ar=str(compiler / "llvm-ar"), templatex_target_flags=["--target=" + triple], templatex_link_flags=["-static-libstdc++"])
        output = output / args.android_abi
        target = "templatex_jni"
    elif args.platform == "web":
        values.update(target_os="wasm", target_cpu="wasm32", templatex_enable_yoga=False)
        target = "templatex_wasm"
    options = " ".join(k + "=" + json.dumps(v) for k, v in values.items())
    run([args.gn, "gen", output, "--args=" + options])
    run(["ninja", "-C", output, target])
    if args.platform == "android":
        dest = ROOT / "platform/android/library/src/main/jniLibs" / args.android_abi
        dest.mkdir(parents=True, exist_ok=True)
        shutil.copy2(output / "libtemplatex_jni.so", dest)
        assets = ROOT / "examples/android/app/src/main/assets"
        assets.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / "examples/shared/card.json", assets)
    if args.platform == "web":
        dest = ROOT / "examples/web/public/engine"
        dest.mkdir(parents=True, exist_ok=True)
        for name in ["templatex_wasm.js", "templatex_wasm.wasm"]:
            shutil.copy2(output / name, dest)

if __name__ == "__main__":
    main()
