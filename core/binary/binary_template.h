#ifndef TEMPLATEX_CORE_BINARY_BINARY_TEMPLATE_H_
#define TEMPLATEX_CORE_BINARY_BINARY_TEMPLATE_H_

#include <string>
#include <string_view>

#include "core/base/status.h"

namespace templatex {
// Accepts a template definition or a load envelope. Business data is never packaged.
Status CompileTemplateToBinary(std::string_view json, std::string* bytes);
Status CompileTemplateToBinaryCached(std::string_view json, std::string_view cache_directory,
                                     std::string* bytes);
Status ValidateBinaryTemplate(std::string_view bytes);
}  // namespace templatex

#endif  // TEMPLATEX_CORE_BINARY_BINARY_TEMPLATE_H_
