#include "flow_keyframe.h"
#include "flow_json.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
bool Keyframe::operator==(const Keyframe& other) const
{
  return (id_ == other.id_ && data_ == other.data_);
}

void Keyframe::ToJson(Json& json) const
{
  json.WriteId(QLatin1String("id"), id_);
  json.WriteEnum(QLatin1String("curve"), data_.curve);
  json.WriteEnum(QLatin1String("type"), data_.type);
  json.WriteVector3(QLatin1String("value"), data_.value);
  json.WriteString(QLatin1String("script"), data_.script);
  json.WriteString(QLatin1String("osc"), data_.osc);
}

void Keyframe::FromJson(const Json& json)
{
  json.ReadId(QLatin1String("id"), id_);
  json.ReadEnum(QLatin1String("curve"), CurveType::kCount, CurveType::kInvalid, data_.curve);
  json.ReadEnum(QLatin1String("type"), ValueType::kCount, ValueType::kInvalid, data_.type);
  json.ReadVector3(QLatin1String("value"), data_.value);
  json.ReadString(QLatin1String("script"), data_.script);
  json.ReadString(QLatin1String("osc"), data_.osc);
}

QVector3D Keyframe::Lerp(const Keyframe& next, float percent, int* components /*= nullptr*/) const
{
  return Lerp(data_, next.data_, percent, components);
}

QVector3D Keyframe::Lerp(const Keyframe* next, float percent, int* components /*= nullptr*/) const
{
  if (!next)
  {
    if (components)
      *components = GetValueComponents(data_.type);

    return data_.value;
  }

  return Lerp(data_, next->data_, percent, components);
}

QVector3D Keyframe::Lerp(const KeyframeData& left, const KeyframeData& right, float percent, int* components /*= nullptr*/)
{
  int count = GetValueComponents(right.type);
  if (components)
    *components = count;

  percent = GetCurveValue(right.curve, percent);

  QVector3D value;

  for (int i = 0; i < count; ++i)
    value[i] = left.value[i] * (1 - percent) + right.value[i] * percent;

  return value;
}
}  // namespace flow
