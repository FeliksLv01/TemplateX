# Independent builds

Requires CMake 3.24+, Ninja, a C++20 compiler, Python 3 and Java 17+.
Run `python3 tools/sync_deps.py` once. Set `JAVA_HOME` when Java is not
discoverable (on macOS with Homebrew: `export JAVA_HOME="$(brew --prefix openjdk@17)/libexec/openjdk.jdk/Contents/Home"`).

```sh
cmake --preset host
cmake --build --preset host --parallel
ctest --preset host
cmake --preset sanitize
cmake --build --preset sanitize --parallel
ctest --preset sanitize
```

ASan/UBSan covers the C++ tests. The Python ctypes regression runs only in the
unsanitized host configuration; loading an ASan library into system Python is
not a supported sanitizer harness.

## Cross compilation

```sh
python3 tools/build_demo.py ios
python3 tools/build_demo.py ios-device
python3 tools/build_demo.py android --android-abi arm64-v8a
python3 tools/build_demo.py web
```

iOS discovers SDKs through `xcrun`. Android uses the NDK's CMake toolchain;
set `ANDROID_NDK_HOME` when multiple NDKs are installed. `ANDROID_HOME` selects
the SDK. Web requires `emcmake` in PATH and uses Emscripten's official toolchain.
The scripts accept `--config` and `--jobs`. Cross compilation does not establish
device runtime correctness. See [demo instructions](../examples/README.md).

## Editor

CMake always exports `compile_commands.json`. `.clangd` selects the host database
for shared code and the matching iOS/Android/Web database for platform sources.
Configure/build each relevant platform first so generated parser headers exist.
Core headers are explicitly parsed as C++, including when opened independently.
Restart the editor language server after switching databases.

## Install and consume

```sh
cmake --install out/cmake/host --prefix "$PWD/out/cmake/install"
cmake -S testing/package_consumer -B out/cmake/consumer -G Ninja \
  -DCMAKE_PREFIX_PATH="$PWD/out/cmake/install"
cmake --build out/cmake/consumer
out/cmake/consumer/core_consumer
out/cmake/consumer/expression_consumer
```

Consumers use `find_package(TemplateX CONFIG REQUIRED)` and link
`TemplateX::Core` or the standalone `TemplateX::Expression`. Both archives are
self-contained; private Yoga/ANTLR/RapidJSON definitions are not consumer flags.
Use Core alone when both template and expression APIs are needed. The C ABI
shared library is a host validation target; distributed targets are static.
Installation must use a build configured for the consumer's platform/ABI.
