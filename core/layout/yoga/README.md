# Persistent Yoga layout

YogaLayoutEngine is mutable and confined to its caller's runner. It owns a Yoga
config, independently owned nodes indexed by document ID, and owned measurement
callbacks/inputs. Shell creates and destroys this engine in LayoutActor, before
releasing the host measurement context. Prepared Document tasks own resolved
Element copies and receive the layout cache only when executing on that runner.
Synchronous Document::Render keeps its own cache on its calling thread.

Synchronization validates the input hierarchy first. Same ID/type/custom type
retains a Yoga node. Changed child lists detach before insertion, including
cross-parent moves and ancestor inversion. Removed nodes are disconnected before
freeing; no recursive Yoga ownership competes with the node index. Changed styles
use Yoga setters, including undefined values for removed dimensions. Yoga handles
ancestor invalidation and constraint-dependent caches.

A changed measurement input marks that measured leaf dirty. Document's input
contains text/font size/font weight/line limit, owned independently of JSON/AST
and Engine nodes. Callbacks without comparable input invalidate conservatively.
Input equality requires a stable measurement environment; changing Document's
callback/context resets its layout cache. Native measurement failure leaves the
output untouched and invalidates measurement caches before retry. A host that
changes font/environment behavior under the same callback/context must replace
the layout cache; a dedicated environment invalidation API is not implemented.

No layout revision is used. Unchanged trees and constraints skip the Yoga layout
call. Statistics count actual Yoga creation/removal, measurement calls and layout
calls. They do not count temporary transport allocations or Renderer operations.

Document also checks the Engine tree's pending layout dirty flag before building
layout input. With valid cached frames and unchanged width/measurement provider,
paint/event-only updates skip the ComponentNode projection and Yoga synchronization
entirely. RenderCache counters record projected nodes and layout requests, not
versions. Failed preparation/measurement leaves the frame cache invalid; the next
ordered task retries even when its own dirty flags are paint-only. Invalid width
is rejected before consuming Engine dirty flags.

Lynx source reference: `core/renderer/starlight/layout/layout_object.cc`
MarkDirtyInternal/ClearCache and `core/renderer/dom/fiber/fiber_element.cc`
InsertLayoutNode/RemoveLayoutNode at 60e55bc5873216ca602773d9d66c80380dc065a0.
TemplateX uses Yoga's dirty propagation/cache rather than copying Starlight.

This is not the final sparse Engine-to-Layout protocol: layout-affecting work
still synchronizes a full owned projection, and all render tasks still copy the
Element tree for legacy snapshot output. Mobile output contains absolute frames for
the existing flattened renderer. Typed layout operations, changed-frame output,
parent-relative coordinates and removing production DiffSnapshot are pending.
Yoga warning/error forwarding to the host logger also remains pending.
