#ifndef TEMPLATEX_CORE_BASE_STATUS_H_
#define TEMPLATEX_CORE_BASE_STATUS_H_

#include <string>
#include <utility>

namespace templatex {

enum class StatusCode {
  kOk = 0,
  kInvalidArgument,
  kNotFound,
  kFailedPrecondition,
  kInternal,
};

class [[nodiscard]] Status final {
 public:
  Status() = default;

  Status(StatusCode code, std::string message) : code_(code), message_(std::move(message)) {}

  static Status Ok();
  static Status InvalidArgument(std::string message);
  static Status FailedPrecondition(std::string message);
  static Status Internal(std::string message);

  bool ok() const { return code_ == StatusCode::kOk; }

  StatusCode code() const { return code_; }

  const std::string& message() const { return message_; }

 private:
  StatusCode code_ = StatusCode::kOk;
  std::string message_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_STATUS_H_
