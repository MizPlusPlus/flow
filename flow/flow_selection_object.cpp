#include "flow_selection_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
SelectionObject::SelectionObject()
  : Object(ObjectType::kSelection)
{
  id_ = QUuid();
}

Object& SelectionObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kSelection))
    (*this) = static_cast<const SelectionObject&>(other);

  return (*this);
}

SelectionObject& SelectionObject::operator=(const SelectionObject& other)
{
  Object::operator=(other);
  seq_ = other.seq_;
  return (*this);
}

bool SelectionObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kSelection))
    return false;

  return ((*this) == static_cast<const SelectionObject&>(other));
}

bool SelectionObject::operator==(const SelectionObject& other) const
{
  return (Object::operator==(other) && seq_ == other.seq_);
}

void SelectionObject::WriteSequence(const QUuid& seq, Json& json)
{
  json.WriteId(QLatin1String("seq"), seq);
}

void SelectionObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteSequence(seq_, json);
}

void SelectionObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadId(QLatin1String("seq"), seq_, delta);
}
}  // namespace flow
