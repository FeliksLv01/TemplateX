#ifndef TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_MANAGER_H_
#define TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_MANAGER_H_

#include <map>
#include <string_view>

#include "core/base/status.h"
#include "core/diff/mutation.h"
#include "core/renderer/dom/element.h"

namespace templatex {

class ElementManager final {
 public:
  ElementManager() = default;
  ~ElementManager();
  ElementManager(const ElementManager&) = delete;
  ElementManager& operator=(const ElementManager&) = delete;

  struct Statistics {
    // Committed nodes only; candidate evaluation/transport copies are excluded.
    size_t created = 0;
    size_t removed = 0;
    size_t reused = 0;
    size_t mutations = 0;
  };

  const std::shared_ptr<Element>& root() const { return root_; }

  Element* Find(std::string_view id) const;

  Element* Find(NodeHandle handle) const {
    return handle < handles_.size() ? handles_[handle] : nullptr;
  }

  const Statistics& statistics() const { return statistics_; }

  // Candidate must be detached and fully evaluated. Validate and allocate the
  // reconciliation plan before touching the live tree. Same ID/type reuses the
  // live node even across parents; a type change replaces it.
  Status Apply(const std::shared_ptr<Element>& candidate, bool reuse = true);
  // Reconcile one component's available children without copying the instance
  // or comparing unrelated resolved properties. Retained children may be live.
  Status ReplaceChildren(std::string_view parent,
                         const std::vector<std::shared_ptr<Element>>& children);
  void EditListMetadata(Element& list, size_t position, bool insert, Value metadata);
  void ClearDirty();
  Status UpdateResolvedData(std::string_view id, ElementData data);
  // The first call starts one ordered consumer stream with a typed mount.
  // Snapshot-only/debug users do not accumulate an unused operation journal.
  MutationBatch TakeMutations();

 private:
  Status Reconcile(const std::shared_ptr<Element>& candidate, bool reuse,
                   const Element* replaced_parent,
                   const std::vector<std::shared_ptr<Element>>* replacement);
  std::shared_ptr<Element> root_;
  std::map<std::string, std::shared_ptr<Element>, std::less<>> nodes_;
  std::vector<Element*> handles_{nullptr};
  std::vector<NodeHandle> free_handles_;
  Statistics statistics_;
  bool recording_mutations_ = false;
  MutationBatch pending_mutations_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_DOM_ELEMENT_MANAGER_H_
