# Template runtime terminology

TemplateX renders UI templates with instance-owned data. A TemplateAssembler owns the evaluated node state and event bindings for one template.

- **Template input** is the existing JSON envelope containing `template` and `data`. The template defines nodes, styles, expressions, composition and events.
- **TemplateAssembler** is the Core runtime owner. It validates input, owns current data and evaluated nodes, indexes bindings and events, and emits ordered updates. Each instance has independent state and lifecycle.
- **Layout and renderer** consume typed updates. They do not own business data or evaluate expressions. Snapshots are opt-in diagnostics rather than the production update interface.

The C++ implementation is `core/renderer/template_assembler.h` and target `templatex_template_assembler`. Text-measurement callbacks belong to `core/layout/text_measure.h`. Web uses `TemplateAssembler` from `platform/web/template_assembler.ts`; browser DOM APIs keep their standard names.

The iOS module is `TemplateX`. Its application entry is `TemplateView`, whose internal `TemplateRender` pairs `TemplateEngine` with `NativeRenderer`; `TemplateRenderSnapshot` describes diagnostic rendering output. Synchronous SDK regression tooling uses `TemplateSynchronousEngine` through the `Testing` SPI. Ordinary application imports do not expose that synchronous entry.

The C ABI retains its existing `TemplateXEngine` functions. Public template JSON and action semantics are unchanged. The separate A2UI adapter now calls its generated template/data envelope `templateInput`; this is a host adapter result, not a change to A2UI wire messages. Catalog fields consumed only while processing template input use the internal `input` projection category.

Lynx correspondence remains Engine/Shell ownership, Element state, typed mutations, layout and platform rendering. This naming change does not add another execution layer or alter scheduling, identity, expression behavior, or rendering ownership. Third-party JSON parser types retain their upstream names.

The source correspondence is Lynx `platform/darwin/ios/lynx/public/LynxView.h`, `platform/darwin/ios/lynx/LynxTemplateRender.mm`, and `core/renderer/template_assembler.h/.cc`. TemplateX reuses its existing Shell and typed renderer rather than introducing Lynx runtime dependencies.

Android exposes the same `TemplateView` → internal `TemplateRender` → `TemplateEngine` / `NativeRenderer` ownership, with `TemplateA2UIEngine` as its optional adapter. Kotlin class and file names, JNI exports and shrinker callback rules move together. Android uses main-thread explicit `close()` for permanent disposal; temporary detach does not close the view.

Web exports the React `TemplateView` application component from `platform/web/index.ts`, with an internal `TemplateRender` assembling `TemplateEngine`, `ComponentRegistry` and `DOMRenderer`. `A2UIAdapter` names the existing protocol-to-template converter according to its role. React unmount owns teardown; CSS layout owns width and text reflow. The ownership split follows the same View/render/engine boundary as mobile without importing its native scheduler or Yoga.
