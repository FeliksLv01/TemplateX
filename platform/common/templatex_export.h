#ifndef TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_EXPORT_H_
#define TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_EXPORT_H_

#if defined(_WIN32)
#if defined(TEMPLATEX_EXPORT_SYMBOLS)
#define TEMPLATEX_API __declspec(dllexport)
#else
#define TEMPLATEX_API __declspec(dllimport)
#endif
#else
#define TEMPLATEX_API __attribute__((visibility("default")))
#endif

#endif  // TEMPLATEX_PLATFORM_COMMON_TEMPLATEX_EXPORT_H_
