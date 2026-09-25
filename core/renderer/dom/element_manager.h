#pragma once

#include <map>
#include <string_view>

#include "core/base/status.h"
#include "core/renderer/dom/element.h"
#include "core/diff/mutation.h"

namespace templatex {

class ElementManager final {
 public:
  struct Statistics {
    // Committed nodes only; candidate evaluation/transport copies are excluded.
    size_t created = 0;
    size_t removed = 0;
    size_t reused = 0;
    size_t mutations = 0;
  };
  const std::shared_ptr<Element>& root() const { return root_; }
  Element* Find(std::string_view id) const;
  const Statistics& statistics() const { return statistics_; }

  // Candidate must be detached and fully evaluated. Validate and allocate the
  // reconciliation plan before touching the live tree. Same ID/type reuses the
  // live node even across parents; a type change replaces it.
  Status Apply(const std::shared_ptr<Element>& candidate, bool reuse = true);
  void ClearDirty();
  Status UpdateResolvedData(std::string_view id, ElementData data);
  // The first call starts one ordered consumer stream with a typed mount.
  // Snapshot-only/debug users do not accumulate an unused operation journal.
  MutationBatch TakeMutations();

 private:
  std::shared_ptr<Element> root_;
  std::map<std::string, std::shared_ptr<Element>, std::less<>> nodes_;
  Statistics statistics_;
  bool recording_mutations_ = false;
  MutationBatch pending_mutations_;
};

}  // namespace templatex
