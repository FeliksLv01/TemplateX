# Persistent engine elements

Element owns its resolved values, layout style and children. Parent pointers are
non-owning. ElementManager retains the current tree and an ID lookup; the lookup
references the same objects, not a second property store. All mutation is confined
to the Engine runner. ElementData is the value portion of that object, not a
parallel per-node array.

Structural updates first build a detached, validated candidate. ElementManager
prepares node selection and child lists before touching the live tree. Matching
ID and component type (including custom type name) preserves the Element object;
type changes replace it. Changed links detach before insertion, supporting moves
between parents and ancestor rearrangement without ownership cycles. Unchanged
child lists and values are not overwritten. Removed nodes leave the ID lookup;
TemplateAssembler replaces their binding/event indexes with the candidate indexes.

Resolved updates mark the existing PropertyCatalog scopes: paint, measure,
layout, structure and event. Equal normalized values mark nothing. Layout-affecting
changes propagate a subtree layout flag through parents without marking unrelated
siblings. Structural coordination marks old ancestors before detaching, installs
all new parent pointers, then propagates through the new ancestry. This ordering
also handles ancestor inversion without walking transient parent cycles. Current
custom props are paint-only because custom nodes require explicit sizing and do
not yet have a custom measurement contract.

ElementManager emits owning typed property/event and structural operations.
The first TakeMutations mounts the current tree and starts one ordered consumer
stream; later drains preserve every pending operation. Snapshot-only users do
not accumulate an unused journal. Moves remove/insert relations without destroying
nodes. Changed parent lists retain their longest unchanged sibling subsequence,
detaching only removed, reparented or moved children.
Property removal is explicit and distinct from a typed null value.

PrepareRender transfers these operations into its task and clears Engine flags.
Tasks execute once, FIFO, and must not be dropped while the stream continues.
Shell already runs every accepted layout task in order; its UI queue may coalesce
diagnostic snapshots, not these node operations. PaintingContext forwards the
accumulated typed batch to the platform Renderer and stops the queue on failure.

This follows the ownership and detach/insert responsibilities visible in Lynx
`Element::InsertNodeBeforeInternal`, `RemoveNodeInternal`, and ElementManager's
element creation/attachment, plus Element::MarkDirty/ResetAllDirtyBits and the
Fiber PrepareChildren/PrepareForCreateOrUpdate flow. TemplateX has no logical/render tree split, CSS
inheritance or flattening; those Lynx subsystems are not being recreated here.

TemplateAssembler no longer maintains ComponentNode + Entry as parallel active trees.
LayoutContext applies the operations to runner-local records after validation;
there are no Element pointers or full Element clones in the transport. It projects
shallow ComponentNode inputs only for dirty nodes; persistent Yoga relationships
are updated directly. RenderTree reads Engine Elements independently; optional
mobile debug snapshots read LayoutContext records. Neither feeds reconciliation.

NodeStatistics counts committed created/removed/reused nodes, excluding candidate
and transport allocations. Its mutation count measures drained operations, not
platform applications or allocations. BindingEvaluations counts actual expression
evaluations. Structural candidates reuse unhit bindings when their item/index/
component-prop scope is unchanged; custom prop-only updates directly change the
retained node. List/composition structural work still validates a bounded candidate
tree; object retention does not claim minimal candidate allocation. The layout backend
retains Yoga nodes separately on its runner (see `core/layout/yoga/README.md`).

`element_test` exercises retained identity, order/parent changes, type replacement,
property removal, rejected candidates, list/composition reuse, stale event handles
after removal/recreation, and layout-task independence after TemplateAssembler destruction.
`element_dirty_test` exercises scope classification, equal results, propagation,
old/new parents, rejected structural candidates and detached dirty copies.
`mutation_test` uses a RecordingRenderer to check typed operations, ordering,
retained identity, explicit clears, accumulated updates and LayoutContext rollback.
