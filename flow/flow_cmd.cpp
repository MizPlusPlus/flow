#include "flow_cmd.h"
#include "flow_object.h"

#include "flow_leak_detector.h"

namespace flow
{
Cmd::Cmd(const ObjectKey& key /*= ObjectKey()*/)
  : key_(key)
{
}

Cmd::Cmd(const Object& obj)
  : key_(obj.GetKey())
{
  obj.ToJson(json_);
}

Cmd::Cmd(CmdType type)
  : type_(type)
{
}

void Cmd::ToJson(Json& json) const
{
  json.WriteEnum(QLatin1String("type"), type_);
  json.WriteObjectKey(QLatin1String("key"), key_);
  json.WriteJson(QLatin1String("cmd"), json_);
}

void Cmd::FromJson(const Json& json)
{
  json.ReadEnum(QLatin1String("type"), CmdType::kCount, CmdType::kInvalid, type_);
  json.ReadObjectKey(QLatin1String("key"), key_);
  json.ReadJson(QLatin1String("cmd"), json_);
}

CmdGroup::CmdGroup(const QString& text /*= QString()*/)
  : text_(text)
{
}

CmdGroup::CmdGroup(const CmdList& cmds /*= CmdList()*/, const QString& text /*= QString()*/)
  : text_(text)
  , cmds_(cmds)
{
}

CmdGroup::CmdGroup(const Cmd& cmd, const QString& text /*= QString()*/)
  : text_(text)
{
  Add(cmd);
}

void CmdGroup::Add(const Cmd& cmd)
{
  cmds_.push_back(cmd);
}

void CmdGroup::Add(const CmdList& cmds)
{
  cmds_.insert(cmds_.end(), cmds.begin(), cmds.end());
}

bool CmdGroup::Remove(size_t index)
{
  if (index >= cmds_.size())
    return false;

  cmds_.erase(cmds_.begin() + index);
  return true;
}

void CmdGroup::ToJson(Json& json) const
{
  json.WriteString(QLatin1String("text"), text_);

  QJsonArray json_array;
  for (CmdList::const_iterator i = cmds_.begin(); i != cmds_.end(); ++i)
  {
    Json json_cmd;
    i->ToJson(json_cmd);
    json_array << json_cmd.objConst();
  }

  json.WriteValue(QLatin1String("list"), json_array);
}

void CmdGroup::FromJson(const Json& json)
{
  json.ReadString(QLatin1String("text"), text_);

  QJsonValue json_value;
  if (!json.ReadValue(QLatin1String("list"), json_value))
    return;

  cmds_.clear();

  QJsonArray json_array = json_value.toArray();
  if (json_array.count() > 0)
    cmds_.reserve(static_cast<size_t>(json_array.count()));

  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_cmd(json_array[i].toObject());
    Cmd cmd;
    cmd.FromJson(json_cmd);
    Add(cmd);
  }
}
}  // namespace flow
