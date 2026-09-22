#pragma once

// Override upstream's default visibility without modifying vendored sources.
#include "antlr4-common.h"
#undef ANTLR4CPP_PUBLIC
#if defined(__GNUC__)
#define ANTLR4CPP_PUBLIC __attribute__((visibility("hidden")))
#else
#define ANTLR4CPP_PUBLIC
#endif
