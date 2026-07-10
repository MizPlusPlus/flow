#pragma once
#include "etc_qt_core.h"

#include <array>
#include <stdint.h>

namespace flow
{
class Version
{
public:
  constexpr Version() {}
  constexpr Version(uint32_t major, uint32_t minor, uint32_t patch, uint32_t build)
    : values_({major, minor, patch, build})
  {
  }
  Version(const QString& str);

  void SetFromNumbers(uint32_t major, uint32_t minor, uint32_t patch, uint32_t build);
  void SetFromString(const QString& str);
  QString& ToString(QString& str) const;
  QString ToString() const;

  bool IsNull() const;
  constexpr uint32_t Major() const { return values_[0]; }
  constexpr uint32_t Minor() const { return values_[1]; }
  constexpr uint32_t Patch() const { return values_[2]; }
  constexpr uint32_t Build() const { return values_[3]; }

  // Semantic Version checking
  // Check >= min_ver and <= max_ver up to count. 2 for Major and Minor
  bool IsCompatible(const Version& min_ver, const Version& max_ver, size_t compatibility_count = 2) const;

private:
  inline friend bool operator==(const Version& lhs, const Version& rhs) { return lhs.values_ == rhs.values_; }
  inline friend bool operator!=(const Version& lhs, const Version& rhs) { return lhs.values_ != rhs.values_; }
  inline friend bool operator<(const Version& lhs, const Version& rhs) { return lhs.values_ < rhs.values_; }
  inline friend bool operator>(const Version& lhs, const Version& rhs) { return rhs < lhs; }
  inline friend bool operator<=(const Version& lhs, const Version& rhs) { return !(lhs > rhs); }
  inline friend bool operator>=(const Version& lhs, const Version& rhs) { return !(lhs < rhs); }

private:
  std::array<uint32_t, 4> values_{};
};
}  // namespace flow
