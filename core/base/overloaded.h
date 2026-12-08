#ifndef TEMPLATEX_CORE_BASE_OVERLOADED_H_
#define TEMPLATEX_CORE_BASE_OVERLOADED_H_

namespace templatex {
template <class... Ts>
struct Overloaded : Ts... {
  using Ts::operator()...;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_BASE_OVERLOADED_H_
