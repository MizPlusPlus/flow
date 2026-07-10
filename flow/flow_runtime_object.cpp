#include "flow_runtime_object.h"
#include "flow_utils.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
RuntimeObject::RuntimeObject()
  : Object(ObjectType::kRuntime)
{
  id_ = QUuid();
}

Object& RuntimeObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kRuntime))
    (*this) = static_cast<const RuntimeObject&>(other);

  return (*this);
}

RuntimeObject& RuntimeObject::operator=(const RuntimeObject& other)
{
  Object::operator=(other);
  path_ = other.path_;
  save_ = other.save_;
  edited_ = other.edited_;
  undo_ = other.undo_;
  redo_ = other.redo_;
  status_ = other.status_;
  return (*this);
}

bool RuntimeObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kRuntime))
    return false;

  return ((*this) == static_cast<const RuntimeObject&>(other));
}

bool RuntimeObject::operator==(const RuntimeObject& other) const
{
  return (Object::operator==(other) && path_ == other.path_ && save_ == other.save_ && edited_ == other.edited_ && undo_ == other.undo_ && redo_ == other.redo_ && status_ == other.status_);
}

void RuntimeObject::WritePath(const QString& path, Json& json)
{
  json.WriteString(QLatin1String("path"), path);
}

void RuntimeObject::WriteSave(const QString& save, Json& json)
{
  json.WriteString(QLatin1String("save"), save);
}

void RuntimeObject::WriteEdited(bool edited, Json& json)
{
  json.WriteBool(QLatin1String("edited"), edited);
}

void RuntimeObject::WriteUndo(const std::optional<QString>& undo, Json& json)
{
  json.WriteStringOptional(QLatin1String("undo"), undo);
}

void RuntimeObject::WriteRedo(const std::optional<QString>& redo, Json& json)
{
  json.WriteStringOptional(QLatin1String("redo"), redo);
}

void RuntimeObject::WriteStatus(BusyStatus status, Json& json)
{
  json.WriteEnum(QLatin1String("status"), status);
}

void RuntimeObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WritePath(path_, json);
  WriteSave(save_, json);
  WriteEdited(edited_, json);
  WriteUndo(undo_, json);
  WriteRedo(redo_, json);
  WriteStatus(status_, json);
}

void RuntimeObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadString(QLatin1String("path"), path_, delta);
  json.ReadString(QLatin1String("save"), save_, delta);
  json.ReadBool(QLatin1String("edited"), edited_, delta);
  json.ReadStringOptional(QLatin1String("undo"), undo_, delta);
  json.ReadStringOptional(QLatin1String("redo"), redo_, delta);
  json.ReadEnum(QLatin1String("status"), BusyStatus::kCount, BusyStatus::kInvalid, status_, delta);
}

void RuntimeObject::ToDefaults(QSettings& defaults) const
{
  defaults.beginGroup(GetObjectTypeName(ObjectType::kRuntime));
  defaults.setValue(QLatin1String("path"), path_);
  defaults.endGroup();
}

void RuntimeObject::FromDefaults(QSettings& defaults)
{
  defaults.beginGroup(GetObjectTypeName(ObjectType::kRuntime));

  if (defaults.contains(QLatin1String("path")))
    SetPath(defaults.value(QLatin1String("path")).toString());

  defaults.endGroup();
}
}  // namespace flow
