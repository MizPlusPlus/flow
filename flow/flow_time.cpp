#include "flow_time.h"

namespace flow
{
Time::Time(double ms)
  : ms_(ms)
{
}

Time& Time::operator+=(const Time& other)
{
  ms_ += other.ms_;
  return (*this);
}

Time& Time::operator-=(const Time& other)
{
  ms_ -= other.ms_;
  return (*this);
}

Time& Time::operator*=(const Time& other)
{
  ms_ *= other.ms_;
  return (*this);
}

Time& Time::operator*=(double n)
{
  ms_ = ms_ * n;
  return (*this);
}

Time& Time::operator/=(const Time& other)
{
  ms_ /= other.ms_;
  return (*this);
}

Time& Time::operator/=(double n)
{
  ms_ = ms_ / n;
  return (*this);
}

Time& Time::operator++()
{
  ++ms_;
  return (*this);
}

Time& Time::operator--()
{
  --ms_;
  return (*this);
}

QString Time::ToString(Format format, double fps /*= 30.0*/) const
{
  switch (format)
  {
    case Format::kFrames: return QStringLiteral("%1f").arg(qRound64(GetFrames()), 2, 10, QLatin1Char('0'));
    case Format::kTime: return TimeToString(ms_, /*show_ms*/ true);
    default: break;
  }

  int64_t full_seconds = static_cast<int64_t>(ms_ / 1000);
  double frames = FramesForMs(ms_ - full_seconds * 1000, fps);
  return QStringLiteral("%1:%2f").arg(TimeToString(static_cast<double>(full_seconds * 1000), /*show_ms*/ false)).arg(qRound64(frames), 2, 10, QLatin1Char('0'));
}

QString Time::TimeToString(double ms, bool show_ms)
{
  bool neg = false;
  if (ms < 0)
  {
    ms = -ms;
    neg = true;
  }

  int64_t ms_rounded = qRound64(ms);
  int64_t hours = ms_rounded / 3600000;
  int64_t mins = (ms_rounded - hours * 3600000) / 60000;
  int64_t secs = (ms_rounded - hours * 3600000 - mins * 60000) / 1000;

  QString str;
  if (neg)
    str += QLatin1Char('-');

  if (hours != 0)
    str += QStringLiteral("%1:%2:%3").arg(hours).arg(mins, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0'));
  else if (mins != 0)
    str += QStringLiteral("%1:%2").arg(mins).arg(secs, 2, 10, QLatin1Char('0'));
  else
    str += QString::number(secs);

  if (show_ms)
  {
    ms -= hours * 3600000 + mins * 60000 + secs * 1000;
    str += QStringLiteral(".%1").arg(qBound(0, qRound(ms), 999), 3, 10, QLatin1Char('0'));
  }

  return str;
}

Time Time::StringToTime(const QString& str)
{
  double ms = 0;

  QStringList parts = str.split(QLatin1Char(':'));

  // frames
  for (QStringList::iterator i = parts.begin(); i != parts.end();)
  {
    if (i->endsWith(QLatin1Char('f'), Qt::CaseInsensitive))
    {
      i->chop(1);
      ms += MsForFrames(std::abs(i->toDouble()));
      i = parts.erase(i);
    }
    else
      ++i;
  }

  if (parts.size() > 2)
    ms += std::abs(parts[0].toDouble()) * 3600000 + std::abs(parts[1].toDouble()) * 60000;  // hours:mins:secs.ms
  else if (parts.size() > 1)
    ms += std::abs(parts[0].toDouble()) * 60000;  // mins:secs.ms

  if (parts.size() > 0)
  {
    // secs.ms
    QStringList secs = parts[parts.size() - 1].split(QLatin1Char('.'));
    if (secs.size() > 0)
      ms += std::abs(secs[0].toLongLong()) * 1000;
    if (secs.size() > 1)
    {
      if (secs[1].size() < 2)
        ms += std::abs(secs[1].toLongLong()) * 100;
      else if (secs[1].size() < 3)
        ms += std::abs(secs[1].toLongLong()) * 10;
      else
        ms += std::abs(secs[1].toLongLong());
    }
  }

  if (ms != 0 && str.startsWith(QLatin1Char('-')))
    ms = -ms;

  return Time(ms);
}

std::optional<Time> TimeAtPercent(const TimeList& ltc, double percent)
{
  if (ltc.empty())
    return std::nullopt;

  size_t index = static_cast<size_t>((ltc.size() - 1) * std::clamp(percent, 0.0, 1.0));
  return ltc[index];
}
}  // namespace flow
