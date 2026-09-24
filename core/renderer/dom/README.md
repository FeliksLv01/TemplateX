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
Document replaces their binding/event indexes with the candidate indexes.

Resolved updates mark the existing PropertyCatalog scopes: paint, measure,
layout, structure and event. Equal normalized values mark nothing. Layout-affecting
changes propagate a subtree layout flag through parents without marking unrelated
siblings. Structural coordination marks old ancestors before detaching, installs
all new parent pointers, then propagates through the new ancestry. This ordering
also handles ancestor inversion without walking transient parent cycles. Current
custom props are paint-only because custom nodes require explicit sizing and do
not yet have a custom measurement contract.

PrepareRender copies dirty flags into its owned task and clears the Engine flags.
Tasks belong to one FIFO render stream and must not be dropped while that stream
continues. Shell already runs every accepted layout task in order; its UI queue
may coalesce later snapshots, not these dirty tasks. Painting operations are not
yet emitted from the per-node dirty flags.

This follows the ownership and detach/insert responsibilities visible in Lynx
`Element::InsertNodeBeforeInternal`, `RemoveNodeInternal`, and ElementManager's
element creation/attachment, plus Element::MarkDirty/ResetAllDirtyBits and the
Fiber PrepareChildren/PrepareForCreateOrUpdate flow. TemplateX has no logical/render tree split, CSS
inheritance or flattening; those Lynx subsystems are not being recreated here.

Document no longer maintains ComponentNode + Entry as parallel active trees.
The existing layout bridge still clones resolved Elements into an owning task
and projects ComponentNode values on the Layout runner. This is a temporary
transport/layout representation, never a second mutable Engine state. RenderTree
and mobile snapshot encoding read these Elements directly. Production snapshot
diffing is still present until the Painting/UI queue phase.

NodeStatistics counts committed created/removed/reused nodes, excluding candidate
and transport allocations. It is not an allocation profiler or renderer mutation
counter. List/composition/custom updates may still reevaluate a full candidate
tree; object retention does not claim minimal evaluation. The layout backend now
retains Yoga nodes separately on its runner (see `core/layout/yoga/README.md`).

`element_test` exercises retained identity, order/parent changes, type replacement,
property removal, rejected candidates, list/composition reuse, stale event handles
after removal/recreation, and layout-task independence after Document destruction.
`element_dirty_test` exercises scope classification, equal results, propagation,
old/new parents, rejected structural candidates and detached dirty copies.
