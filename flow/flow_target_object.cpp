#include "flow_target_object.h"
#include "flow_assert.h"
#include "flow_json.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
TargetObject::TargetObject(ObjectType type)
  : Object(type)
{
}

Object& TargetObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == type_))
    (*this) = static_cast<const TargetObject&>(other);

  return (*this);
}

TargetObject& TargetObject::operator=(const TargetObject& other)
{
  Object::operator=(other);
  osc_ = other.osc_;
  number_ = other.number_;
  return (*this);
}

bool TargetObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == type_))
    return false;

  return ((*this) == static_cast<const TargetObject&>(other));
}

bool TargetObject::operator==(const TargetObject& other) const
{
  return (Object::operator==(other) && osc_ == other.osc_ && number_ == other.number_);
}

void TargetObject::WriteOsc(const QString& osc, Json& json)
{
  json.WriteString(QLatin1String("osc"), osc);
}

void TargetObject::WriteNumber(const DecimalSequence& number, Json& json)
{
  json.WriteDecimalSequence(QLatin1String("num"), number);
}

void TargetObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteOsc(osc_, json);
  WriteNumber(number_, json);
}

void TargetObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadString(QLatin1String("osc"), osc_, delta);
  json.ReadDecimalSequence(QLatin1String("num"), number_, delta);
}

QColor TargetObject::DefaultColor() const
{
  switch (GetType())
  {
    case ObjectType::kChannelTarget: return QColor(252, 66, 65);
    case ObjectType::kGroupTarget: return QColor(36, 193, 119);
    case ObjectType::kSubTarget: return QColor(12, 98, 240);
    case ObjectType::kMacroTarget: return QColor(219, 0, 255);
    case ObjectType::kCueTarget: return QColor(255, 221, 0);
    default: break;
  }

  return QColor(252, 138, 44);
}

void TargetObject::SetDefaults()
{
  Object::SetDefaults();

  switch (GetType())
  {
    case ObjectType::kChannelTarget: osc_ = QLatin1String("/eos/chan"); break;
    case ObjectType::kGroupTarget: osc_ = QLatin1String("/eos/group"); break;
    case ObjectType::kSubTarget: osc_ = QLatin1String("/eos/sub"); break;
    case ObjectType::kMacroTarget: osc_ = QLatin1String("/eos/macro"); break;
    case ObjectType::kCueTarget: osc_ = QLatin1String("/eos/cue"); break;
    default: break;
  }
}
}  // namespace flow
