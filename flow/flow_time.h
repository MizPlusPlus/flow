#pragma once
#include "etc_qt_core.h"

#include <vector>

namespace flow
{
class Time
{
public:
  enum class Format
  {
    kHybrid = 0,
    kTime,
    kFrames,

    kCount,
    kInvalid = 0xffff,
    kDefault = kHybrid
  };

  Time() = default;
  explicit Time(double ms);

  bool operator<(const Time& other) const { return ms_ < other.ms_; }
  bool operator<=(const Time& other) const { return ms_ <= other.ms_; }
  bool operator>(const Time& other) const { return ms_ > other.ms_; }
  bool operator>=(const Time& other) const { return ms_ >= other.ms_; }
  bool operator==(const Time& other) const { return qFuzzyCompare(ms_, other.ms_); }
  bool operator!=(const Time& other) const { return !operator==(other); }
  Time operator+(const Time& other) const { return Time(ms_ + other.ms_); }
  Time& operator+=(const Time& other);
  Time operator-(const Time& other) const { return Time(ms_ - other.ms_); }
  Time& operator-=(const Time& other);
  Time operator*(const Time& other) const { return Time(ms_ * other.ms_); }
  Time& operator*=(const Time& other);
  Time operator*(double n) const { return Time(ms_ * n); }
  Time& operator*=(double n);
  Time operator/(const Time& other) const { return Time(ms_ / other.ms_); }
  Time& operator/=(const Time& other);
  Time operator/(double n) const { return Time(ms_ / n); }
  Time& operator/=(double n);
  Time& operator++();
  Time operator++(int) { return Time(ms_ + 1); }
  Time& operator--();
  Time operator--(int) { return Time(ms_ - 1); }
  Time operator-() { return Time(-ms_); }

  double GetMs() const { return ms_; }
  void SetMs(double ms) { ms_ = ms; }

  // convenience
  double GetSeconds() const { return SecondsForMs(ms_); }
  void SetSeconds(double seconds) { ms_ = MsForSeconds(seconds); }
  double GetFrames(double fps = 30.0) const { return FramesForMs(ms_, fps); }
  void SetFrames(double frames, double fps = 30.0) { ms_ = MsForFrames(frames, fps); }
  QString ToString(Format format, double fps = 30.0) const;
  static double SecondsForMs(double ms) { return ms / 1000; }
  static double MsForSeconds(double seconds) { return seconds * 1000; }
  static double FramesForMs(double ms, double fps = 30.0) { return ms / 1000 * fps; }
  static double MsForFrames(double frames, double fps = 30.0) { return frames / fps * 1000; }
  static QString TimeToString(double ms, bool show_ms);
  static Time StringToTime(const QString& str);
  static Time ForSeconds(double seconds) { return Time(MsForSeconds(seconds)); }
  static Time ForFrames(double frames) { return Time(MsForFrames(frames)); }
  static Time Rounded(double ms) { return Time(static_cast<double>(qRound64(ms))); }

private:
  double ms_ = 0;
};

struct TimeRange
{
  Time begin;
  Time end;

  TimeRange() = default;

  TimeRange(const Time& Begin, const Time& End)
    : begin(Begin)
    , end(End)
  {
  }
};

typedef std::vector<Time> TimeList;

struct TimeHasher
{
  std::size_t operator()(const Time& t) const { return qHash(t.GetMs()); }
};

std::optional<Time> TimeAtPercent(const TimeList& ltc, double percent);
}  // namespace flow
