#pragma once

// clang-format off

#if defined(_MSC_VER)

#define BEGIN_SWITCH_ENUM_ERROR_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(error : 4061)) \
  __pragma (warning(error : 4062))
#define END_SWITCH_ENUM_ERROR_CHECK __pragma (warning(pop))

#define BEGIN_IGNORE_DEPRECATED_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4996))
#define END_IGNORE_DEPRECATED_CHECK __pragma (warning(pop))

#define BEGIN_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4127))
#define END_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK __pragma (warning(pop))

#define BEGIN_IGNORE_SHADOW_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4456)) \
  __pragma (warning(disable : 4457)) \
  __pragma (warning(disable : 4458)) \
  __pragma (warning(disable : 4459))
#define END_IGNORE_SHADOW_CHECK __pragma (warning(pop))

#define BEGIN_IGNORE_SHORTEN_64_TO_32_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4244))
#define END_IGNORE_SHORTEN_64_TO_32_CHECK __pragma (warning(pop))

#define BEGIN_IGNORE_UNREACHABLE_CODE_CHECK \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4702))
#define END_IGNORE_UNREACHABLE_CODE_CHECK __pragma (warning(pop))

#elif defined(__clang__)

#if __has_warning("-Wswitch-enum")
#  define BEGIN_SWITCH_ENUM_ERROR_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic error \"-Wswitch-enum\"")
#  define END_SWITCH_ENUM_ERROR_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_SWITCH_ENUM_ERROR_CHECK static_assert(false, "Cannot enable specific compile-time errors for this compiler");
#  define END_SWITCH_ENUM_ERROR_CHECK static_assert(false, "Cannot enable specific compile-time errors for this compiler");
#endif

#if __has_warning("-Wunguarded-availability-new")
#  define BEGIN_IGNORE_UNGUARDED_AVAILABILITY_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wunguarded-availability-new\"")
#  define END_IGNORE_UNGUARDED_AVAILABILITY_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_UNGUARDED_AVAILABILITY_CHECK _Pragma("")
#  define END_IGNORE_UNGUARDED_AVAILABILITY_CHECK _Pragma("")
#endif

#if __has_warning("-Wdeprecated-declarations")
#  define BEGIN_IGNORE_DEPRECATED_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wdeprecated-declarations\"")
#  define END_IGNORE_DEPRECATED_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_DEPRECATED_CHECK _Pragma("")
#  define END_IGNORE_DEPRECATED_CHECK _Pragma("")
#endif

#if __has_warning("-Wconstant-evaluated")
#  define BEGIN_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wconstant-evaluated\"")
#  define END_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK _Pragma("")
#  define END_IGNORE_CONDITIONAL_EXP_IS_CONST_CHECK _Pragma("")
#endif

#if __has_warning("-Wshadow")
#  define BEGIN_IGNORE_SHADOW_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wshadow\"")
#  define END_IGNORE_SHADOW_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_SHADOW_CHECK _Pragma("")
#  define END_IGNORE_SHADOW_CHECK _Pragma("")
#endif

#if __has_warning("-Wshorten-64-to-32")
#  define BEGIN_IGNORE_SHORTEN_64_TO_32_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wshorten-64-to-32\"")
#  define END_IGNORE_SHORTEN_64_TO_32_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_SHORTEN_64_TO_32_CHECK _Pragma("")
#  define END_IGNORE_SHORTEN_64_TO_32_CHECK _Pragma("")
#endif

#if __has_warning("-Wunreachable-code")
#  define BEGIN_IGNORE_UNREACHABLE_CODE_CHECK \
    _Pragma("clang diagnostic push") \
    _Pragma("clang diagnostic ignored \"-Wunreachable-code\"")
#  define END_IGNORE_UNREACHABLE_CODE_CHECK _Pragma("clang diagnostic pop")
#else
#  define BEGIN_IGNORE_UNREACHABLE_CODE_CHECK _Pragma("")
#  define END_IGNORE_UNREACHABLE_CODE_CHECK _Pragma("")
#endif

#elif defined(__GNUC__)

#define BEGIN_SWITCH_ENUM_ERROR_CHECK \
  _Pragma("GCC diagnostic push") \
  _Pragma("GCC diagnostic error \"-Wswitch-enum\"")
#define END_SWITCH_ENUM_ERROR_CHECK _Pragma("GCC diagnostic pop")

#else

#define BEGIN_SWITCH_ENUM_ERROR_CHECK static_assert(false, "Cannot enable specific compile-time errors for this compiler");
#define END_SWITCH_ENUM_ERROR_CHECK static_assert(false, "Cannot enable specific compile-time errors for this compiler");

#endif

// clang-format on
