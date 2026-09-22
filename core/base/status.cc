#include "core/base/status.h"

namespace templatex {

Status Status::Ok() { return {}; }

Status Status::InvalidArgument(std::string message) {
  return {StatusCode::kInvalidArgument, std::move(message)};
}

Status Status::FailedPrecondition(std::string message) {
  return {StatusCode::kFailedPrecondition, std::move(message)};
}

Status Status::Internal(std::string message) { return {StatusCode::kInternal, std::move(message)}; }

}  // namespace templatex
