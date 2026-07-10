#pragma once
#include "etc_qt_core.h"

#include <vector>

namespace flow
{
struct AudioClip
{
  double start_seconds = 0;
  double end_seconds = 0;

  bool operator==(const AudioClip& other) const { return qFuzzyCompare(start_seconds, other.start_seconds) && qFuzzyCompare(end_seconds, other.end_seconds); }
  bool operator!=(const AudioClip& other) const { return !operator==(other); }
};
}  // namespace flow
