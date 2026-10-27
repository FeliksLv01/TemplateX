# Persistent Yoga layout

TemplateX-owned Yoga configs install the shared host logging adapter on creation.
Warnings map to warning, errors/fatal diagnostics to error; info/debug/verbose
are ignored. Fatal assertions retain Yoga's own termination behavior. The adapter
uses a 4096-byte stack buffer including `[Yoga]` prefix and terminator, with an
explicit truncation marker for oversized messages. Formatting does not allocate;
host callbacks still obey the common logging contract. The adapter neither
mutates global/default configs nor changes upstream Yoga source. Diagnostics
without a config still follow Yoga's upstream default logger. This target is
used by iOS/Android and native host tests, not the no-Yoga Web/Electron build.

YogaLayoutEngine is mutable and confined to its caller's runner. It owns a Yoga
config, independently owned nodes indexed by template input ID, and owned measurement
callbacks/inputs. Shell creates and destroys this engine in LayoutActor, before
releasing the host measurement context. Prepared TemplateAssembler tasks own typed node
operations and receive LayoutContext only when executing on that runner.
Synchronous TemplateAssembler::Render keeps its own cache on its calling thread.

Synchronization validates the input hierarchy first. Same ID/type/custom type
retains a Yoga node. Changed child lists detach before insertion, including
cross-parent moves and ancestor inversion. Unchanged sibling relations stay
attached to preserve their measurement caches. Removed nodes are disconnected before
freeing; no recursive Yoga ownership competes with the node index. Changed styles
use Yoga setters, including undefined values for removed dimensions. Yoga handles
ancestor invalidation and constraint-dependent caches.

A changed measurement input marks that measured leaf dirty. TemplateAssembler's input
contains text/font size/font weight/line limit, owned independently of JSON/AST
and Engine nodes. Callbacks without comparable input invalidate conservatively.
Input equality requires a stable measurement environment; changing TemplateAssembler's
callback/context resets its layout cache. Native measurement failure leaves the
output untouched and invalidates measurement caches before retry. A host that
changes font/environment behavior under the same callback/context must replace
the layout cache; a dedicated environment invalidation API is not implemented.

The Yoga measurement trampoline is noexcept and catches C++ exceptions before
they can unwind through Yoga. A throwing host measurer follows the same failure
and cache-invalidation path as invalid dimensions, even if it wrote partial
outputs first. Only yoga_layout_engine.cc enables exceptions for this guard;
upstream Yoga remains compiled without exceptions. Hosts must still provide
nonthrowing callbacks. This is not recovery from native signals, Swift traps or
Objective-C/Java exceptions, nor does it make callback-driven engine reentry safe.

No layout revision is used. Unchanged trees and constraints skip the Yoga layout
call. Statistics count actual Yoga creation/removal, measurement calls and layout
calls. They do not count temporary transport allocations or Renderer operations.

LayoutContext validates and applies node operations to retained runner-local
records, invalidating layout for structure and measure/layout property changes.
It explicitly destroys removed Yoga nodes, including deletion/recreation of the
same ID/type before one layout. With valid frames and unchanged width/provider,
paint/event-only updates skip layout preparation entirely. LayoutContext applies
create/move/remove operations directly to Yoga. Style and measurement preparation
visits only dirty nodes; resize prepares the root, and provider replacement
rebuilds the owned backend. RenderCache counters record prepared nodes and layout requests, not
versions. Failed preparation/measurement leaves the frame cache invalid; the next
ordered task retries even when its own changes are paint-only. Invalid width
is rejected before consuming Engine operations.

Lynx source reference: `core/renderer/starlight/layout/layout_object.cc`
MarkDirtyInternal/ClearCache and `core/renderer/dom/fiber/fiber_element.cc`
InsertLayoutNode/RemoveLayoutNode at 60e55bc5873216ca602773d9d66c80380dc065a0.
TemplateX uses Yoga's dirty propagation/cache rather than copying Starlight.

The tree-based Engine::Layout entry remains for standalone layout consumers and
reference tests; TemplateAssembler/Shell use the sparse Yoga entry. Yoga calculates from the
root and owns cache/dependency propagation. Collecting results may traverse the
tree, but typed Shell batches carry only changed parent-relative frames and root size.
Their pending node operations survive failed layout until a successful result.
Snapshot-only contexts do not retain a painting journal. Platform renderers consume
typed operations; absolute-frame snapshots are diagnostics only. Yoga logging is
forwarded as described above.
