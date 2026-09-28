# TemplateX contributor instructions

- Write repository documentation in English. Answer the workspace owner in Chinese unless asked otherwise.
- TemplateX is a general JSON DSL engine. Core and platform APIs use document, template, node, and runtime terminology; card is only the example application.
- Use CMake + Ninja. Keep modules in separate `CMakeLists.txt` targets and depend only on direct dependencies.
- Use C++20, RAII, explicit ownership, and typed component/property definitions. Do not allow C++ exceptions across C, Swift, JNI, or WASM boundaries.
- Core code must not own UIKit, Android View, DOM, network credentials, or host business objects.
- Keep the mobile Yoga version and JSON property mapping consistent. Web/Electron compile without Yoga by default and map the same typed style subset to CSS Flexbox.
- iOS uses Swift + UIKit and Swift/C++ interoperability. SceneDelegate owns the window. New Swift files have no file-header comments; prefer lazy properties with configuration closures for UI objects.
- Android uses Kotlin + native Views + JNI. Native methods belong to the platform library Runtime, not to the demo Activity.
- Scheduling follows Lynx Shell/Actor/TaskRunner layering without a JS thread. Mobile uses background Engine/Layout work; Web/Electron runs WASM on the browser event loop. Teardown tasks must still run after close.
- Prefer batched platform calls over per-node or per-property language-boundary calls.
- Do not commit without a request. This is a standalone repository: commit messages use English `feat/fix/chore/refactor(scope): ...`, for example `feat(apple): ...`; do not prefix scopes with `templatex.`.
