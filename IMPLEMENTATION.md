# Build and rendering migration

## Decisions

- TemplateX is an independent library. CMake replaces GN after equivalent builds pass.
- Mobile retains Yoga nodes; Web/Electron retain browser CSS layout.
- Follow the local Lynx baseline `60e55bc5873216ca602773d9d66c80380dc065a0`:
  Element/ElementManager, LayoutContext, PaintingContext, UI operation queues,
  and platform implementations. Read each counterpart and its callers before
  changing a runtime file.
- Do not add rendering revisions, acknowledgements, generations, replay or
  automatic remount protocols. Existing data revisions are not a new rendering
  protocol.
- Preserve the existing local Apple change and editor configuration. On
  2026-09-24 the user authorized a new branch and separate commits; no push was
  requested. Branch: `codex/templatex-incremental-rendering`.
- Logging decision (2026-09-23): use one unified Core logging entry and a
  host-provided callback for warn/error only. Register at initialization, invoke
  on the emitting thread, and require a thread-safe, non-blocking host callback.
  No callback means no output. Do not add platform SDK dependencies, multiple
  delegates/channels or a logging queue. Keep operation errors separate. Define
  callback ownership and shutdown rules before bridging it to platforms.
  Reference: Lynx base/include/log/logging_base.h and base/src/log/logging.cc.

## Ordered checklist

Risk policy confirmed on 2026-09-28: prefer RAII and explicit ownership, validate
before publication, and retain sanitizer/lifecycle regressions. Smart pointers do
not make mutable objects thread-safe or make fatal native crashes recoverable.
Do not add signal-based UI recovery or process isolation as an implicit scope
expansion. Cross-language exception boundaries and non-owning references require
separate checks; using shared_ptr alone is not evidence that they are safe.

1. CMake dependency targets, Core modules, platform targets, tests and packaging.
   Status: migrated; tracked GN configuration and GN source-list generation
   removed after host/mobile/WASM builds passed. Old ignored build artifacts
   were not deleted. See validation below.
2. Core foundation: host-injected logging, then type-aware property comparison
   and existing state/binding integration. Wire warn/error to actual error paths;
   test absent callbacks, severity, concurrent emission and callback lifetime.
   Status: Core logging callback, Document error emission, shared C callback
   boundary, Swift/JNI/WASM host registration and mobile Yoga forwarding are
   implemented. See the 2026-09-28 checkpoints for scope and verification.
   Value/LayoutStyle comparison and equal-result layout suppression are wired
   into Document. StateStore/DependencyIndex now have production Document callers;
   persistent node ownership and structural coordination are implemented below.
3. Persistent Element ownership and structural updates, based on Lynx
   `core/renderer/dom/element.{h,cc}` and `element_manager.{h,cc}`.
   Status: persistent ownership and identity coordination implemented; production
   Document uses ElementManager. Per-node dirty scopes/ancestor propagation now
   gate layout input preparation. Typed property/structure operations now feed
   LayoutContext and platform renderers.
4. Persistent Yoga layout, based on Lynx
   `core/renderer/ui_wrapper/layout/layout_context.{h,cc}` and `layout_node.{h,cc}`.
   Status: persistent Yoga nodes, measurement cache invalidation and LayoutActor
   ownership implemented. Engine-to-Layout transport uses owning node operations.
   LayoutContext applies sparse create/move/remove operations directly to Yoga;
   only dirty nodes prepare style/measurement input. Changed relative frames
   reach the Shell callback as typed operations. The tree-based layout API stays
   available for standalone/reference consumers, not Document production work.
5. Painting operations and queue consumption, based on Lynx
   `core/renderer/ui_wrapper/painting/painting_context.{h,cc}` and
   `core/shell/lynx_ui_operation{,_async}_queue.{h,cc}`.
   Status: typed node/layout batches now accumulate through the real Shell/UI
   queue into PaintingContext and Renderer::Apply. Only successful Apply advances
   the delivered request. Failure stops the stream and reports to the host.
   DiffSnapshot is removed; full snapshots are opt-in diagnostics only.
6. Platform renderer migration and removal of production JSON snapshot diffing.
   Expose the host logging registration through Swift/JNI/WASM with owned
   callback lifetimes; route Yoga warnings/errors through the Core entry during
   layout migration, without changing Yoga fatal termination behavior.
   Status: Android Runtime and Apple AsyncDocumentEngine/Demos now consume typed
   batches in platform NativeRenderers. Web/Electron consume the same node mutations
   through NodeStore and DOMRenderer. Logging bridges and Android A2UI are connected.
   C/Swift/JNI/WASM entry guards and asynchronous ownership tests are implemented;
   fatal native crashes and arbitrary allocator failures remain unrecoverable.

Implementation proceeds by file/dependency order. Each runtime unit requires its
actual caller and a behavior test; adding an unused declaration is not completion.
Both default mobile DSL paths now consume typed operations without snapshots.
Web/Electron DSL and A2UI use typed operations and CSS layout. Both mobile A2UI
entries use the same typed native pipeline as DSL. Persistent Elements/Yoga and
platform consumers are connected; legacy snapshot diffing is removed. Diagnostic
exports intentionally remain separate from the production stream.

## Validation and first Core changes (2026-09-23)

- CMake: host tests, ASan/UBSan, iOS simulator/device archives, Android arm64 JNI,
  Web WASM expression tests; iOS Demo build, Android assembleDebug and Web Vite
  build passed. Web/Electron Playwright DSL/A2UI regressions passed after migration.
- Installed Core and Expression targets linked and ran in the independent
  package consumer. Host dynamic C exports and private Yoga archive names passed.
  clangd checked a Core header and Apple source with zero errors.
- `core/base/logging.{h,cc}`: one optional host callback, no default platform
  writer; invocation outside the registration lock, retained in-flight captures,
  same-thread recursion suppressed. `testing/logging_test.cc` covers concurrent
  emission, unregistration, ownership and real Document errors. Host callbacks
  must not throw. This is currently a C++ API, not completed platform bridging.
- `core/value/value.h`, `core/component/component_node.h`,
  `core/renderer/template_assembler.cc`: compare typed values/styles instead of serializing
  state fields; equal normalized numeric styles do not invalidate layout.
  Dependency reads still refresh when results are equal. The property regression
  verifies no extra measurement and later branch-dependent invalidation.
  Lynx reference: CSSValue equality and Element::SetStyleInternal. TemplateX
  compares normalized values exactly; it does not copy CSSValue's epsilon into
  JSON data equality.
- Next files: `core/state/state_store.{h,cc}` and
  `core/binding/dependency_index.{h,cc}`, then their Document callers/tests.
  Do not add another parallel state or binding owner.

2026-09-24 checkpoint: after Core logging and equal-result comparison changes,
host CTest passed 8/8 and ASan/UBSan passed 7/7. iOS simulator archive and Android
arm64 JNI rebuilt successfully. The C ABI dynamic export allowlist is unchanged.
StateStore still has no production Document caller; DependencyIndex currently
matches exact paths only. Their integration needs candidate-state validation and
ancestor/descendant dependency tests, not merely replacing type names.

2026-09-24 state/binding checkpoint (supersedes the preceding pending status):

- TemplateAssembler's active data now lives solely in StateStore as typed Value. Removed
  the retained RapidJSON data copy and duplicate data revision counter; the
  existing externally visible data revision comes from StateStore, not a new
  rendering protocol. Parsing/template source ownership remains unchanged.
- StateStore prepares a candidate without publishing; checks object type,
  depth/node budget and numeric validity; Replace returns Status. Property
  evaluation and validation precede publication. Events read the same active
  StateStore snapshot. JSON input validation is still performed at the boundary.
- DependencyIndex owns binding subscriptions and a reverse path lookup. Replace
  removes stale reads; queries match exact, ancestor and descendant JSON Pointer
  paths at segment boundaries. Document no longer scans every binding's reads.
  Root context reads retain the existing concrete-read shadowing semantics.
- Added state_binding_test for preparation vs publication, invalid state and
  combined-state budget rejection, escaped/prefix paths, subscription removal,
  dynamic branches, multi-property rollback and recovery. Host 9/9,
  ASan/UBSan 8/8 and WASM 2/2 passed, including the final Status-handling cleanup.
  iOS simulator archive and Android arm64 JNI cross-builds passed before that
  cleanup; mobile runtime interaction was not rerun in this batch.
- Lynx reference read: TemplateAssembler::UpdateDataByPreParsedData and its
  UpdateTemplate call path. TemplateX reuses its own existing typed state/index
  modules; it does not import Lynx's JS/data-processor or pipeline identifiers.
- Composition/list/custom structural updates still rebuild candidate snapshots;
  no claim of persistent Element/Yoga or mutation-based production rendering.
  Next: inspect Element/ElementManager ownership and callers before replacing
  ComponentNode + Entry; retain current behavior tests during that migration.

2026-09-24 persistent Element checkpoint:

- Read Lynx Element child/parent storage, ElementManager creation/attachment and
  Fiber Element insert/remove implementations and callers before changing Core.
- Added `core/renderer/dom/element.{h,cc}` and `element_manager.{h,cc}`. Document
  now has one active node object per ID with owned props/style and parent/children;
  removed its independent Entry value array. Same ID/type retains the Element
  across reload, list reorder and reparenting. Different custom type names also
  replace identity, even though their common enum is kCustom.
- Candidate evaluation and manager validation/plan construction precede tree
  publication. Changed relations detach before insertion; unchanged values and
  child lists stay intact. Document bindings/events are replaced with successful
  candidates, and deletion followed by recreation cannot reuse an old handle.
- Added node counts and Engine-thread inspection for tests. Counts measure
  committed nodes, not temporary candidate/transport allocations. Whole candidate
  reevaluation for composition/list/custom structure remains.
- Cross-runner layout tasks retain detached Element copies. ComponentNode is
  now a layout-call projection, not a second active Document state. Persistent
  Yoga and removal of JSON snapshot commits remain the next phases.
- Verification (including property-clear/custom-type cases): host 10/10,
  ASan/UBSan 9/9 and WASM 3/3 passed. iOS simulator archive, iOS Demo and Android
  arm64 JNI builds passed. Web build and Web/Electron DSL/A2UI smoke tests passed.
  C ABI/private-symbol checks and installed external Core/Expression consumers
  passed. Mobile device interaction was not rerun in this batch.
- Next: connect property dirty scopes and persistent Yoga ownership, followed by
  typed painting operations and platform renderers. Production still uses the
  existing snapshot/diff path; this checkpoint establishes persistent Engine
  nodes, not the completed incremental rendering pipeline.

2026-09-24 persistent layout checkpoint:

- Read Lynx LayoutObject::MarkDirtyInternal/ClearCache and Element layout-node
  insertion/removal. Use persistent Yoga nodes and its own dirty/cache behavior;
  do not import Starlight, rendering revisions or an acknowledgement protocol.
- YogaLayoutEngine owns its config, nodes and measurement contexts. Same ID/type
  reuses nodes; moves detach before insertion; removed optional styles explicitly
  reset Yoga values. A measurement-input change invalidates the corresponding
  leaf, with ancestor propagation handled by Yoga. Failed native measurement
  invalidates caches and does not publish a partial LayoutResult.
- Shell's LayoutActor now creates, accesses and destroys the layout engine/cache.
  It releases Yoga and retained callbacks before the host measurement resource.
  Prepared tasks retain values only and receive layout ownership at execution.
  Synchronous Document rendering retains a separate caller-owned layout cache.
- Removed the internal layout_revision. Layout scheduling checks actual Yoga
  dirty state and constraints; unchanged paint/event-only updates do not call
  Yoga layout. The existing external data revision is unchanged.
- Added persistent_layout_test for operation counts, text-specific invalidation,
  cached siblings, reorder/reparent/ancestor inversion, type replacement, style
  clearing, invalid candidates, failed measurement retry, opaque callbacks,
  constraint changes and Document/composition integration against fresh layout.
- Scope still pending: sparse Engine property/structure operations, changed
  relative frames, typed painting/UI batches and platform renderer migration.
  Full projections and production DiffSnapshot remain. Yoga logger forwarding
  and host environment invalidation remain explicit follow-ups, not claimed done.
- Verification: host 11/11, ASan/UBSan 10/10 and no-Yoga WASM 3/3 passed.
  iOS simulator archive, iOS Demo (xcbeautify) and Android arm64 JNI builds passed.
  Host C ABI exports, private Yoga symbols and installed Core/Expression consumer
  builds/executions passed. No device interaction or Web/Electron UI rerun in
  this batch; WASM coverage verifies the shared no-Yoga code still compiles/runs.

2026-09-24 Element dirty checkpoint:

- Read Lynx Element::MarkDirty/ResetAllDirtyBits and Fiber PrepareChildren plus
  create/update and move-action paths. Reused TemplateX's existing UpdateScope
  catalog; no new dirty taxonomy, version counter or rendering protocol.
- Element compares normalized resolved values and records paint/measure/layout/
  structure/event flags. Layout-affecting changes propagate to ancestors. Manager
  marks both old/new parent ancestry, after validating the candidate and without
  walking transient parent cycles. New nodes always mark structure; no-op
  composition/list candidates do not force layout. Dirty flags survive cloning.
- Document stages affected nodes' values before publication. PrepareRender
  transfers dirty work to its owned task and clears Engine flags. Tasks must run
  FIFO against the same layout cache; Shell already preserves this order. Invalid
  width is rejected before consuming dirty work. Layout/measurement failure
  invalidates cached frames, forcing the next task to retry rather than reuse old
  geometry. This is local cache validity, not Renderer acknowledgement/recovery.
- Paint/event-only updates with valid frames now skip layout input construction
  and Yoga synchronization, not merely Yoga calculation. Added actual projected
  node/layout request counters and tests for zero work, equal normalized results,
  composition no-ops, queued size-then-paint, errors/retries, resize and provider
  changes. Element dirty tests also run in the no-Yoga WASM build.
- Still pending: per-node Engine-to-Layout operations, Painting/UI accumulation,
  relative changed-frame output, platform renderers and removing DiffSnapshot.
  Legacy output still clones/encodes the complete Element tree; this checkpoint
  does not claim sparse transport or complete incremental rendering.
- Verification: host 12/12, ASan/UBSan 11/11 and no-Yoga WASM 4/4 passed.
  iOS simulator archive/Demo and Android arm64 JNI builds passed; iOS output
  used xcbeautify. Host C ABI/private Yoga symbol checks and installed external
  Core/Expression consumers passed. Device interaction and Web/Electron UI tests
  were not rerun; the no-Yoga shared code and dirty tests ran under Node/WASM.

2026-09-25 typed Engine-to-Layout checkpoint:

- Read Lynx LayoutContext, PaintingContext create/insert/remove/destroy/update
  responsibilities and LynxUIOperationQueue ordered accumulation at the recorded
  baseline. No rendering revision, acknowledgement or recovery protocol added;
  removed the unused RenderBatch revision placeholder.
- ElementManager now emits owning CreateNode, SetProperty, SetEvent, RemoveChild,
  InsertChild, DeleteNode and SetRoot operations. Typed null and property removal
  are distinct. Moves retain identity; removal/recreation keeps both operations.
  A changed parent's children currently detach/reinsert together, not a minimal
  move sequence. The first drain mounts the current tree and starts one consumer
  stream; snapshot-only users do not accumulate an unused operation journal.
- PrepareRender transfers operations instead of cloning Elements. LayoutContext
  owns runner-local records and validates staged changes before publication.
  Only touched records are cloned; staging still shallow-copies the node index,
  so this is not a claim of O(changes) total CPU. Tasks run once, FIFO, on the same
  context; debug snapshots do not consume this stream.
- Deletion explicitly releases the Yoga node even when the same ID/type is
  recreated before the next layout. Yoga synchronization preserves unchanged
  sibling relations and their measurement caches instead of clearing every
  changed parent's child list. Failed operation validation changes no live tree.
- Added RecordingRenderer mutation tests for mount ordering, exact property
  operations, accumulated updates, move identity, null vs clear, type changes,
  rejected batches and delete/recreate measurement lifetime. Mutation counters
  count actual operations, not versions.
- Remaining: layout-affecting updates still build a local ComponentNode projection;
  downstream output still encodes full absolute-frame snapshots. PaintingContext,
  typed UI accumulation, platform consumers, relative changed frames and removal
  of production DiffSnapshot are not completed. Logging bridges/Yoga forwarding
  remain pending. No mobile interaction or Web/Electron UI rerun in this batch.
- Verification: host 13/13, ASan/UBSan 12/12 and no-Yoga WASM 5/5 passed.
  iOS simulator archive/Demo (xcbeautify) and Android arm64 JNI rebuilt successfully.
  Host C ABI exports, private Yoga symbols and installed external Core/Expression
  consumer builds/executions passed.

2026-09-28 typed Layout-to-UI checkpoint:

- Rechecked Lynx PaintingContext insert/remove/destroy/UpdateLayout and Enqueue,
  plus LynxUIOperationQueue PopAll-before-callback and ordered consumption at the
  recorded baseline. No new rendering revision, ACK or replay protocol introduced.
- Added SetLayout (parent-relative coordinates) and SetRootSize output operations.
  LayoutContext retains accepted node operations until successful layout, emits
  changed frames only, and drains owning RenderBatch values into Shell. Deletion
  clears per-node frame history so identical-ID recreation still gets its frame.
  Paint-only work skips frame comparison as well as Yoga preparation/calculation.
- Shell enables painting collection; snapshot-only LayoutContext users do not
  retain a journal. UIOperationQueue appends every typed operation in arrival order
  while coalescing only the legacy snapshot. Existing Shell request IDs reject
  stale/duplicate submissions. Independent action-result callbacks remain intact.
- Added painting_queue_test with RecordingRenderer for relative frames, parent
  movement without unchanged-child frames, recreation, failed measurement then
  retry, intermediate lifecycle preservation, reentrant submission and close.
  Extended all four Shell strategy tests to assert typed mount/update retention.
- Remaining: platform callbacks still consume compatibility JSON; the typed
  batch consumer in this checkpoint is RecordingRenderer. PaintingContext and
  platform renderers must be connected before removing DiffSnapshot. Full local
  Yoga projections and legacy snapshot encoding remain, so this does not claim
  an end-to-end incremental platform pipeline. Web still uses its existing CSS
  path. No device interaction or browser UI regression was rerun in this batch.
- Verification: host 14/14, ASan/UBSan 13/13 and no-Yoga WASM 5/5 passed.
  iOS simulator archive/Demo (xcbeautify), Android arm64 JNI, host C ABI/private
  Yoga symbol checks and installed Core/Expression consumer execution passed.

2026-09-28 Android renderer checkpoint:

- Rechecked Lynx PaintingContext insert/remove/destroy and move lifecycle before
  migrating the Android consumer. NativeRenderer owns actual ViewGroups and
  same-identity Views, receives typed property/event/structure/relative-frame
  operations, and releases nodes only on explicit deletion/close. No separate
  unused C++ PaintingContext forwarding wrapper was added in this batch.
- Core snapshot output is now optional. Default Android Runtime disables it;
  successful commits carry only an owning batch through the UI queue, encoded
  as ordered JSON operations at JNI. This encoding never constructs a tree and
  does not compute a diff. Android bypasses production DiffSnapshot; Apple and
  explicit snapshotCompatibility tests still use the legacy path.
- Moved Demo View creation/update/delete into the platform library. TXNativeCardView
  is a real container. Custom factories get initialized props; typed null and
  removal stay distinct. Renderer-owned image requests survive temporary detach
  during moves and cancel on deletion/close. Events read the latest handle.
- Platform callback/factory failure closes Runtime and reports the error instead
  of continuing dependent deltas. There is no automatic renderer rollback/remount
  protocol. Hosts retain teardown responsibility for NativeRenderer resources.
- Android emulator setup skill located/booted TemplateX_API35 for instrumentation.
  NativeRendererTest verifies real JNI-to-View hierarchy, reorder identity,
  deletion/recreation, root replacement, event dispatch, custom values and image
  lifetime; old snapshot assertions explicitly opt into compatibility mode.
- Remaining: Apple/Web consumers, shared PaintingContext finalization, typed
  A2UI platform integration, logging bridges/Yoga forwarding and removal of all
  legacy snapshot paths. Local Yoga projections are still full on layout changes.
- Verification: host 14/14, ASan/UBSan 13/13 and no-Yoga WASM 5/5 passed.
  Android arm64 JNI and app/test APK builds passed; TemplateX_API35 instrumentation
  passed 11/11 after the final Kotlin cleanup. Android lint passed with 0 errors
  and 8 warnings. iOS simulator library/Demo built with xcbeautify; host export
  allowlist, private Yoga symbols and installed external consumers passed.

2026-09-28 Apple renderer checkpoint:

- Rechecked Lynx PaintingContext move/destroy responsibilities. Apple uses the
  existing shared operation encoder at its C callback boundary. Swift decodes
  owning RenderOperation values; the default AsyncDocumentEngine disables tree
  snapshot generation and DiffSnapshot, matching Android's default typed path.
- NativeRenderer owns UIKit hierarchy and resolved values on MainActor. Moved
  node creation/update/removal out of the Demo. Custom factories receive resolved
  props before attachment; explicit null is distinct from removal. Position-only
  frame changes do not reconstruct TXNativeTextLayout. Image requests survive
  temporary detach and release on explicit deletion/close.
- Old detached buttons must match the current node's UIView identity before
  reading its event handle. Fixed the equivalent Android callback and added
  real-runtime stale-View regressions on both platforms.
- onBatch may throw. Decoder/consumer failure closes AsyncDocumentEngine before
  reporting the error; no new rendering revision, ACK or remount protocol. Existing
  operation callbacks and close/resource ownership are preserved. A2UIDocumentEngine
  explicitly retains compatibility snapshots pending its own typed migration.
- Used Swift Concurrency skill to verify Swift 5.9 settings and UI isolation;
  moved registry default construction into the MainActor initializer after the
  compiler identified default-argument isolation. No concurrency flags changed.
  Simulator setup skills selected/booted the iOS device and reused Android for
  XCTest/instrumentation rather than claiming cross-builds as runtime validation.
- Remaining: Web/Electron store/DOM migration, typed A2UI platform integration,
  shared PaintingContext finalization, logging bridges/Yoga forwarding and final
  removal of compatibility DiffSnapshot. Layout-affecting work still projects the
  full local Yoga input tree. No physical-device performance claim is made.
- Verification: iOS simulator XCTest 14/14 (including the final stale-View test),
  Android instrumentation 11/11, host CTest 14/14 and ASan/UBSan 13/13 passed.
  iOS library/Demo built, with xcodebuild output through xcbeautify. Dynamic C ABI
  exports, private Yoga symbols and installed external consumers passed. WASM
  and browser UI regressions were not rerun for this platform-only batch.

2026-09-28 Web/Electron renderer checkpoint:

- Rechecked Lynx PaintingContext's insert/remove(move)/destroy separation. Web
  reuses the existing typed node operations and shared boundary encoder, now a
  Yoga-independent CMake target. It does not introduce another rendering protocol.
- WASM TakeMutations feeds an owning ordered JS queue. Every successful operation
  drains immediately; microtask batching accumulates deltas, including same-ID
  delete/recreate. Production no longer exports full resolved trees. TreeRender
  is only called by the explicit debugSnapshot API and reference tests.
- NodeStore publishes validated candidates, preserves node identity and notifies
  per-node subscriptions. DOMRenderer lives in the platform library. Flat React
  portals preserve DOM/custom contents during cross-parent moves; images release
  only on URL changes/deletion/unmount. Old button closures cannot dispatch a
  recreated node's event. CSS continues to own all Web/Electron layout.
- Demo DSL and A2UI now share this renderer. A2UI still produces documents at the
  input adapter boundary; this is not full A2UI conformance or a new public DSL.
  Store/consumer errors close the runtime; React errors tear down the renderer
  and call the host error handler. No automatic remount/replay is introduced.
- Web typed-renderer regression passed 22 assertions: transactional rejection,
  null/removal, CSS-frame rejection, delta accumulation, selective custom renders,
  debug-reference equality, cross-parent reuse, type replacement, stale events,
  invalid-state preservation, root/list changes and close/failure behavior.
  Web and Electron DSL/A2UI end-to-end suites passed, including DOM identity checks.
- Verification: TypeScript/Vite build, host 14/14, ASan/UBSan 13/13, WASM 5/5,
  iOS simulator archive and Android arm64 JNI builds passed. Host C ABI exports,
  private Yoga symbols and installed external Core/Expression consumers passed.
  Mobile UI tests were not rerun for this Web/shared-build batch.
- Remaining: Apple A2UI typed migration, shared painting finalization, host logging
  bridges/Yoga forwarding and removal of compatibility DiffSnapshot. Candidate
  structural reevaluation, local Yoga projections and Web index copies remain;
  no sparse-work or device-performance claim is made.

2026-09-28 Apple A2UI checkpoint:

- A2UIDocumentEngine defaults to typed batches and feeds the existing UIKit
  NativeRenderer; snapshotCompatibility is now explicit. Buttons retain the
  adapter's component-ID action route, evaluate current context at click time,
  and reject detached/disabled views. No synthetic event-handle protocol added.
- Delete/reset closes the old asynchronous engine before onDeleted, preventing
  in-flight callbacks from restoring a removed Surface. Hosts close the old
  NativeRenderer and create another for the next Surface's initial mount.
  Close is terminal; consumer failure also closes the A2UI entry point.
- Swift Concurrency review retained existing MainActor isolation and Swift 5.9
  settings. No new task, actor or unsafe Sendable escape hatch was introduced.
  Simulator setup reused the booted iPhone 18 Pro.
- Initial XCTest run failed because the new lifecycle test waited on the same
  inverted expectation more than once. XCTest logged an API violation before
  aborting in Swift task deallocation. Each phase now has its own expectation;
  the focused rerun and full 17/17 suite passed. This was a test bug, not evidence
  of a C++ render crash. Full passing result: out/xcode/Logs/Test/
  Test-TemplateXDemo-2026.09.28_16-18-21-+0800.xcresult.
- Host 14/14 and ASan/UBSan 13/13 passed. Mobile UI coverage includes reuse,
  reorder, action context, delete/recreate, reset/close with in-flight work and
  consumer failure. Android/Web were not rerun for this Apple-only change.
- Remaining: shared painting finalization, logging bridges/Yoga forwarding,
  exception/ownership edge audits and legacy snapshot removal. The standalone
  iOS screen still uses DSL; A2UI integration is verified through platform tests.
  Adapter-to-asynchronous-renderer atomicity and broader A2UI support are not
  claimed by this batch.

2026-09-28 retained-child lifetime hardening:

- Audited Element's shared child ownership versus its non-owning parent pointer.
  ElementManager's normal removal path already detaches links, but releasing a
  manager or cloned tree could leave an externally retained child's parent
  pointing at a destroyed ancestor. Smart-pointer retention of the child alone
  does not retain its parent.
- Element destruction now clears direct children's parent pointers only when
  they still refer to that Element. It neither takes parent ownership nor
  allocates a new lifetime mechanism. Reference: Lynx Element destruction and
  Element::MarkPlatformNodeDestroyed's conditional parent-link cleanup.
- Regression covers retained children after manager destruction, retained nested
  clone descendants, dirty propagation after ancestor release, and preservation
  of a newer parent when an obsolete owner is destroyed.
- Verification: host 14/14, ASan/UBSan 13/13, no-Yoga WASM 5/5; iOS simulator
  archive and Android arm64 JNI cross-builds passed. Platform UI suites were not
  rerun after this Core-only change; the preceding Apple A2UI result remains a
  separate 17/17 run. This does not make arbitrary raw-pointer retention safe.

2026-09-28 common host logging boundary:

- Added installed/exported TemplateXSetLogCallback with explicit UTF-8 byte
  length, warning/error levels, registration status and owned context release.
  It feeds the existing process-wide Core callback; no extra channel, logger
  queue, runtime identifier or automatic platform output was added. Lynx's
  logging_base.h callback entry remains the reference, not its multi-delegate
  routing system.
- A shared RAII context survives concurrent in-flight calls after replacement or
  unregister. Context ownership transfers even on registration failure/disable,
  and release occurs outside the Core registration lock. The host must provide
  thread-safe, nonblocking callbacks and copy retained messages.
- Core Log is now noexcept and catches host C++ exceptions, restoring recursion
  suppression through a scope guard. Only logging.cc and the logging bridge
  locally enable exceptions; other module settings remain unchanged. Guards do
  not recover native signals, aborts or arbitrary platform-language exceptions.
- Logging regressions cover actual Document errors through the C callback,
  embedded NUL bytes, callback replacement, delayed release, disabling and
  repeated throwing host callbacks. The installed package consumer exercises
  the exported registration API; the header passes a C-language syntax check.
- Verification: host 14/14, ASan/UBSan 13/13, WASM 5/5, iOS simulator archive and
  Android arm64 JNI builds passed. The C export allowlist includes the new symbol.
  Platform UI tests were not rerun. Swift/JNI/JS callback wrappers, Yoga
  forwarding and the wider asynchronous/C ABI exception audit remain pending.

2026-09-28 Android host logging wrapper:

- Runtime.setLogCallback exposes warning/error host registration through the
  common C boundary. It shares the process-wide sink, has no default Logcat
  output, and does not change per-runtime operation error callbacks.
- JNI owns a global callback reference until the common boundary releases its
  final in-flight context. It attaches emitting/releasing native threads, passes
  explicit-length byte arrays and decodes UTF-8 in Kotlin. Reference: local Lynx
  base/src/log/logging_android.cc's thread attachment and Java byte-message path;
  no multi-delegate/service routing was imported.
- Native context allocation is nothrow; registration failures leave the old
  sink intact. Logging clears only newly raised Java exceptions, never an
  exception pending before entry. Replacement and reentrant unregister do not
  wait for callbacks or hold the registration lock during host code. Consumer
  shrinker rules preserve the JNI-invoked method; minified release execution has
  not been tested.
- Added three Android instrumentation regressions: throwing callbacks followed
  by further errors and successful rendering; replacement during an in-flight
  callback then disable; callback-driven unregister. The initial count assertion
  used an unloaded document, which also logs a render failure after a load error.
  Tests now use invalid registration to isolate one parsing error per operation.
- Verification: Android arm64 JNI build and full API 35 emulator suite 14/14
  passed. Unchanged host/Core binaries reran at 14/14 and ASan/UBSan 13/13. No
  Swift or Web build/UI rerun in this Android-only batch. Remaining: Swift/JS
  wrappers, Yoga forwarding, wider boundary audits and snapshot-path cleanup.

2026-09-28 Swift host logging wrapper:

- Confirmed the integrator owns its logger. TemplateX only forwards warning/error
  through registration bridges; no default output, storage or upload is added.
- Added TemplateXLogging.setLogCallback and imported the existing C logging
  header through TemplateXCore. An immutable Sendable context owns the host's
  nonthrowing @Sendable closure. The C boundary consumes its retained reference
  on registration success/failure and releases it after all in-flight calls.
  Messages become owned Swift Strings using explicit-length UTF-8 decoding.
- Callback execution stays on the emitting thread, not MainActor. Project Swift
  mode remains 5.9 with no new strict-concurrency/default-isolation/upcoming
  settings or unchecked Sendable escapes. Reference: Lynx's Darwin platform
  callback in base/src/log/logging_darwin.mm; its multi-delegate routing is not
  imported. Swift traps/Objective-C exceptions are not intercepted.
- Three XCTest regressions cover Engine-worker logs with continued rendering,
  replacement/disable releasing captured objects, and reentrant disable retaining
  the active callback until return. An initial test directly imported hidden C++
  symbols and failed to link; it now uses the existing public DocumentEngine.
  No symbol visibility was widened to satisfy the test.
- Verification: simulator archive build and full iOS suite 20/20 passed, result
  out/xcode/Logs/Test/Test-TemplateXDemo-2026.09.28_16-59-53-+0800.xcresult.
  Unchanged host/Core binaries reran at 14/14 and ASan/UBSan 13/13. Android/Web
  were not rerun for this Swift-only change. Next: JavaScript registration,
  Yoga forwarding, broader boundary audits and legacy snapshot cleanup.

2026-09-28 Web host logging wrapper:

- Added engine.setLogCallback for the integrator's logger, routed through
  TemplateXWebSetLogging and the existing common C registration boundary. No
  default console output, log storage, uploader, function-table allocation or
  logging queue was added. Each engine's separate WASM module has its own sink.
- The JS boundary decodes explicit-length UTF-8 bytes into an owned String and
  contains synchronous host throws. Replacement/unregister from a callback is
  allowed; document reentry/dispose inside that callback is rejected to prevent
  native use-after-free. Normal dispose clears both the JS closure and Core sink.
  The callback is synchronous; async rejection handling belongs to the host.
- Browser regressions cover ordinary errors without a logger, repeated throwing
  callbacks, self-unregister, replacement, module isolation, reentrant dispose
  rejection, successful rendering after logging failures and registration after
  close. Existing Web typed renderer checks (22 assertions), DSL/A2UI browser and
  Electron flows passed. TypeScript/production build and WASM CTest 5/5 passed.
  Electron's existing flow does not separately exercise logger registration.
- This changes only the current no-Yoga document WASM integration. Historical
  runtime.ts and standalone expression WASM logging are not connected. Mobile
  and host/sanitizer suites were not rerun for this Web-only batch. Remaining:
  Yoga forwarding, wider boundary audits and legacy snapshot cleanup.

2026-09-28 mobile Yoga host logging:

- Installed a logger on each TemplateX-owned Yoga config in the shared mobile
  layout target. It forwards warn/error to the existing host callback with a
  [Yoga] prefix; info/debug/verbose are ignored. Fatal diagnostics map to error
  without changing upstream assertFatal/fatalWithMessage termination behavior.
  Web/Electron remain CSS-only and do not compile this target.
- Formatting uses a bounded 4096-byte stack buffer and an explicit truncation
  suffix. No upstream source, global default config/logger, extra sink or
  platform-specific logger implementation was introduced. Yoga diagnostics that
  have no config still use upstream defaults; only owned-config output is routed.
- Regression drives Yoga's actual config logging entry and an actual invalid
  measure warning, checking levels, formatted parameters, Unicode, embedded NUL,
  truncation, ignored levels and disabled host callback. Fatal severity mapping
  is tested without invoking a process-terminating assertion.
- Verification: rebuilt host 15/15 and ASan/UBSan 14/14 passed, iOS simulator
  archive and Android arm64 JNI builds passed, both mobile archives passed Yoga
  symbol isolation checks. This batch did not rerun mobile UI suites or Web.

2026-09-28 measurement exception boundary audit:

- Auditing the public C API led to the shared Yoga measurement callback: a host
  C++ exception could unwind through upstream Yoga's noexcept/no-exceptions
  frames before reaching the existing outer Document error handler. An outer
  catch alone is not sufficient protection.
- The measurement trampoline is now noexcept and catches at the callback entry,
  treating any thrown exception as an invalid measurement even after partial
  output writes. Existing invalid-measure handling rejects layout publication and
  dirties measurement caches for a later retry. Only yoga_layout_engine.cc
  locally enables exceptions; upstream Yoga's build/termination policy is intact.
- Added a public C API regression: successful render, data update, two throwing
  measurement attempts, then recovery on the same engine/provider/context. Each
  failed attempt returns an error without node output and invokes measurement
  again; the recovered render includes the updated data and valid frame.
- Host 16/16 and ASan/UBSan 15/15 passed after rebuilding. iOS simulator archive
  and Android arm64 JNI cross-builds passed. Mobile UI and Web were not rerun.
- The host callback contract remains nonthrowing/non-reentrant. This guard does
  not catch native signals, Swift traps or Objective-C/Java exceptions. Public
  C creation/response allocation guards, other platform entry points, callback
  reentry and asynchronous lifetime audits remain open; this is not a claim of
  general out-of-memory or native-crash recovery.

2026-09-28 synchronous C callback reentry audit:

- Common C handles previously documented no reentry but did not enforce it. A
  measurer or error logger could recursively update, render or delete the same
  engine while its outer operation was still using it.
- All synchronous C engine/A2UI operations now use a per-handle active-call
  scope. Nested operations return a static error without touching the outer
  response. Destroy while active is ignored; the host must destroy after return.
  No deferred deletion, thread lock, registry or generation protocol was added.
  Different handles remain independent; hosts still serialize each handle.
- Extended C API regressions attempt load/update/register/dispatch/render and
  destroy from a measurement callback, then update/destroy from a logger. The
  outer operation remains valid, rejected updates do not publish, another handle
  can be used inside logging, and later updates/destruction remain valid.
- Scope remains the common C handle API. Separate Swift/C++ facade, JNI Shell,
  WASM entry points and allocation-failure boundaries still need auditing. No
  safety claim is made for stale handles, double destroy or concurrent calls.
- Verification: rebuilt host 16/16 and ASan/UBSan 15/15 passed. iOS simulator
  archive and Android arm64 JNI builds passed; the C header syntax check and
  dynamic export allowlist passed. No mobile UI or Web rerun for this C-only change.

2026-09-28 C allocation boundary:

- Common C creation catches escaping C++ failures and returns null; operation
  wrappers return a static fallback error on an escaping exception. The scope
  guard restores active-call state on unwind. The caller must destroy an
  instance after an internal boundary failure; rollback under allocation failure
  is not promised. Only the bridge locally enables exceptions.
- Removed an unused Engine instance from the C handle: TemplateAssembler owns the
  actual layout cache. No second Yoga runtime is allocated for this wrapper.
- Deterministic global-new failure at each handle's initial allocation returns
  null; subsequent creation/destruction succeeds. Host 17/17 and sanitizer 16/16
  passed. This does not promise recovery from allocator aborts or throws in
  third-party/no-exceptions frames.

2026-09-28 sparse layout and dependency completion:

- Followed Lynx LayoutContext create/insert/remove/style consumption and the
  existing ElementManager delegate boundary. LayoutContext now owns YogaLayoutEngine
  directly, applies validated structural operations and prepares only dirty
  style/measurement inputs. Width changes prepare the root; changing the measurement
  provider rebuilds that runner's backend. Yoga still calculates from the root.
- Coordination retains the longest unchanged sibling subsequence instead of
  detaching an entire child list. A regression initially caught unnecessary
  remeasurement of a surviving sibling; minimal edge mutations fix that failure.
- Component input dependencies now participate in the existing dependency index.
  Unrelated patches skip composition work. Custom prop changes use the same
  validated node update path as built-ins. Structural candidates reuse binding
  results only when dependencies and item/index/component-prop scope allow it.
  Dynamic dependency changes replace the cached reads after successful publication.
- BindingEvaluations exposes actual evaluation counts, complementing existing
  Element, mutation, measurement, layout and prepared-input counters. Regression
  verifies zero evaluation for unrelated composite state, one custom binding for
  a custom-only patch and only input/leaf evaluation for a changed composition.
- Host 17/17, ASan/UBSan 16/16 and no-Yoga WASM 5/5 passed. Structural updates still
  allocate/validate a bounded detached candidate; this is not a claim of optimal
  candidate allocation or measured end-to-end performance.

2026-09-28 painting, platform boundaries and Android A2UI:

- Added the real UI-runner PaintingContext owner and platform CallbackRenderer.
  Shell's production queue now calls Renderer::Apply and advances its delivered
  request only on success. Status/throw failures close the stream; callback close
  retains in-flight captures. No revision, ACK, generation, replay or automatic
  remount mechanism was introduced. Layout errors report independently, so a
  later successful frame cannot coalesce them away.
- Removed DiffSnapshot and its old queue state. Mobile debugSnapshots explicitly
  exports a full diagnostic snapshot without comparison. Typed Apply is the only
  default mobile submission path, including Apple and Android A2UI.
- Android A2UIRuntime uses the shared processor and ordinary Runtime/NativeRenderer.
  It preserves current-context actions, node reuse and delete/recreate/reset/close
  semantics. The standalone screen remains the DSL sample; real A2UI integration
  is exercised by instrumentation tests, not claimed as a model/STREAM integration.
- Engine/Layout Actors contain escaping operation/factory failures and close their
  mailbox. JNI entry failures become Java errors; Apple asynchronous creation owns
  the callback context on success and failure. Swift synchronous facade methods
  reuse guarded C handles and retain them across reentrant host replacement.
  The Swift concurrency skill kept UIKit ownership on MainActor without introducing
  extra tasks, actors, unchecked Sendable conformances or a language-version change.
- Verified host 17/17 and sanitizer 16/16, iOS 20/20 and Android 16/16 during this
  implementation. Final all-target validation and packaging results follow below.
  These guards cannot intercept native signals, Swift traps, Java VM fatal errors
  or throws inside third-party noexcept/no-exceptions frames.

2026-09-28 Web boundary and legacy-path cleanup:

- Raw WASM handles now reject synchronous same-handle reentry, ignore destroy
  until the active call returns, return null on caught creation failure and use
  static error responses at allocation boundaries. The independent expression
  export also avoids allocating an error response inside its outer catch.
- Removed the unused Yoga-backed Web runtime.ts/wasm_api.cc path. Git history
  preserves it; ignored artifacts are not deleted. Web/Electron remain CSS-only.
- Browser regression calls the raw WASM exports from a logger to verify nested
  rejection, active destroy safety, subsequent valid use and null-handle errors.
  TypeScript/Vite build, WASM CTest 5/5, Web's 22 typed-renderer assertions plus
  logging/DSL/A2UI tests, and Electron DSL/A2UI regression passed.

## Final migration acceptance (2026-09-28)

The ordered migration checklist above is implemented for the existing supported
DSL/Catalog/A2UI slice. Later checkpoints supersede historical "remaining" notes.

| Area | Verification |
|---|---|
| Host | 17/17 CTest targets; includes existing expression, state, component, Shell and A2UI regressions |
| Memory/undefined behavior | ASan/UBSan 16/16 targets, including Actor failure, callback replacement and in-flight close |
| WASM | No-Yoga build and 5/5 same-source CTest targets |
| iOS | arm64 simulator/device archives; simulator XCTest 20/20, including UIKit identity and A2UI lifecycle |
| Android | arm64 JNI archive/library; API 35 instrumentation 16/16; lintDebug passed |
| Web/Electron | TypeScript/Vite build; Playwright DSL/A2UI and DOM identity regressions, 22 typed-renderer assertions, logging and raw WASM reentry checks |
| Distribution/editor | Host C export allowlist; private Yoga symbol checks on host/iOS simulator/device/Android; external installed find_package Core/Expression consumers run; clangd Core header and Apple source checks report zero errors |

Runtime regression proves paint-only updates skip preparation/measurement/layout,
text changes prepare one affected input, siblings retain identity/cache, structural
mutations preserve every intermediate operation, explicit clears differ from null,
invalid patches preserve resolved values, and renderer failures stop dependent
commits. Full-tree JSON is not a production diff input on any platform.

Boundaries intentionally unchanged: the existing small Catalog and A2UI subset,
no network/model/STREAM integration, no virtualization or new expression syntax,
and no automatic renderer recovery protocol. Debug snapshots and the standalone
tree-based layout API are retained. Structural candidate validation and frame
collection can still visit the tree. Simulator/emulator regression is not a
physical-device performance benchmark or proof that native fatal crashes can be
caught and converted into UI errors. Local commits only; no remote push.
