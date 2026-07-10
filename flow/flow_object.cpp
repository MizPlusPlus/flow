#include "flow_object.h"
#include "flow_json.h"
#include "flow_assert.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
Object::Object(ObjectType type)
  : type_(type)
{
}

Object& Object::operator=(const Object& other)
{
  FLOWASSERT(type_ == other.type_);
  id_ = other.id_;
  name_ = other.name_;
  color_ = other.color_;
  index_ = other.index_;
  return (*this);
}

bool Object::operator==(const Object& other) const
{
  return (type_ == other.type_ && id_ == other.id_ && name_ == other.name_ && color_ == other.color_ && index_ == other.index_);
}

void Object::WriteId(const QUuid& id, Json& json)
{
  json.WriteId(QLatin1String("id"), id);
}

void Object::WriteName(const QString& name, Json& json)
{
  json.WriteString(QLatin1String("name"), name);
}

void Object::WriteColor(const QColor& color, Json& json)
{
  json.WriteColor(QLatin1String("color"), color);
}

void Object::WriteIndex(size_t index, Json& json)
{
  json.WriteSizeT(QLatin1String("index"), index);
}

void Object::ToJson(Json& json) const
{
  WriteId(id_, json);
  WriteName(name_, json);
  WriteColor(color_, json);
  WriteIndex(index_, json);
}

void Object::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  json.ReadId(QLatin1String("id"), id_, delta);
  json.ReadString(QLatin1String("name"), name_, delta);
  json.ReadColor(QLatin1String("color"), color_, delta);
  json.ReadSizeT(QLatin1String("index"), index_, delta);
}

void Object::ToDefaults(QSettings& /*defaults*/) const {}

void Object::FromDefaults(QSettings& /*defaults*/) {}

QString Object::DefaultName() const
{
  return GetObjectTypeName(type_);
}

void Object::SetDefaults()
{
  SetName(DefaultName());
  SetColor(DefaultColor());
}
}  // namespace flow
