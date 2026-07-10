#pragma once

// clang-format off

#if defined(_MSC_VER)

// 4251: 'type' : class 'type1' needs to have dll-interface to be used by clients of class 'type2'
// 4244: 'conversion' conversion from 'type1' to 'type2', possible loss of data
// 4127: conditional expression is constant
// 5240: [[nodiscard]] attribute is ignored in this syntactic position. https://bugreports.qt.io/browse/QTBUG-93748

#define BEGIN_QT_WARNING_SUPPRESSION \
  __pragma (warning(push)) \
  __pragma (warning(disable : 4251)) \
  __pragma (warning(disable : 4244)) \
  __pragma (warning(disable : 4127)) \
  __pragma (warning(disable : 5240))

#define END_QT_WARNING_SUPPRESSION __pragma (warning(pop))

#elif defined(__clang__)

#define BEGIN_QT_WARNING_SUPPRESSION \
  _Pragma("clang diagnostic push") \
  _Pragma("clang diagnostic ignored \"-Wcomma\"")

#define END_QT_WARNING_SUPPRESSION _Pragma("clang diagnostic pop")

#elif defined(__GNUC__)

#define BEGIN_QT_WARNING_SUPPRESSION \
  _Pragma("GCC diagnostic push") \
  _Pragma("GCC diagnostic ignored \"-Wcomma\"")

#define END_QT_WARNING_SUPPRESSION _Pragma("GCC diagnostic pop")

#endif

// clang-format on
