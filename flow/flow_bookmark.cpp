#include "flow_bookmark.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
bool Bookmark::operator==(const Bookmark& other) const
{
  return (id_ == other.id_ && pause_ == other.pause_);
}

void Bookmark::ToJson(Json& json) const
{
  json.WriteId(QLatin1String("id"), id_);
  json.WriteBool(QLatin1String("pause"), pause_);
}

void Bookmark::FromJson(const Json& json)
{
  json.ReadId(QLatin1String("id"), id_);
  json.ReadBool(QLatin1String("pause"), pause_);
}
}  // namespace flow
