#include "flow_version.h"

#include "flow_leak_detector.h"

namespace flow
{
Version::Version(const QString& str)
{
  SetFromString(str);
}

void Version::SetFromNumbers(uint32_t major, uint32_t minor, uint32_t patch, uint32_t build)
{
  values_[0] = major;
  values_[1] = minor;
  values_[2] = patch;
  values_[3] = build;
}

void Version::SetFromString(const QString& str)
{
  QStringList parts = str.split(QLatin1Char('.'), EtcQtKeepEmptyParts);
  values_[0] = ((parts.size() > 0) ? parts[0].toUInt() : 0);
  values_[1] = ((parts.size() > 1) ? parts[1].toUInt() : 0);
  values_[2] = ((parts.size() > 2) ? parts[2].toUInt() : 0);
  values_[3] = ((parts.size() > 3) ? parts[3].toUInt() : 0);
}

QString& Version::ToString(QString& str) const
{
  str = QStringLiteral("%1.%2.%3.%4").arg(values_[0]).arg(values_[1]).arg(values_[2]).arg(values_[3]);
  return str;
}

QString Version::ToString() const
{
  QString result;
  return ToString(result);
}

bool Version::IsNull() const
{
  static constexpr Version null_ver;
  return *this == null_ver;
}

// Semantic Version checking
bool Version::IsCompatible(const Version& min_ver, const Version& max_ver, size_t compatibility_count) const
{
  if (*this < min_ver)
    return false;

  const size_t count = std::min(size_t(4), compatibility_count);
  for (size_t i = 0; i < count; ++i)
  {
    if (max_ver.values_[i] > values_[i])
      break;

    if (max_ver.values_[i] < values_[i])
      return false;
  }

  return true;
}
}  // namespace flow
