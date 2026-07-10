#pragma once
#include "flow_globals.h"
#include "flow_json.h"
#include "flow_object_key.h"

#include <vector>

namespace flow
{
class Object;

class Cmd
{
public:
  explicit Cmd(const ObjectKey& key = ObjectKey());
  explicit Cmd(const Object& obj);
  explicit Cmd(CmdType type);

  CmdType GetType() const { return type_; }
  void SetType(CmdType type) { type_ = type; }
  const ObjectKey& GetKey() const { return key_; }
  void SetKey(const ObjectKey& key) { key_ = key; }
  Json& json() { return json_; }
  const Json& jsonConst() const { return json_; }
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

private:
  CmdType type_ = CmdType::kEdit;
  ObjectKey key_;
  Json json_;
};

class CmdGroup
{
public:
  typedef std::vector<Cmd> CmdList;

  explicit CmdGroup(const QString& text = QString());
  CmdGroup(const CmdList& cmds, const QString& text = QString());
  CmdGroup(const Cmd& cmd, const QString& text = QString());

  void clear() { cmds_.clear(); }
  bool empty() const { return cmds_.empty(); }
  size_t size() const { return cmds_.size(); }
  const QString& GetText() const { return text_; }
  void SetText(const QString& text) { text_ = text; }
  const CmdList& GetCmds() const { return cmds_; }
  void SetCmds(const CmdList& cmds) { cmds_ = cmds; }
  void Add(const Cmd& cmd);
  void Add(const CmdList& cmds);
  bool Remove(size_t index);
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

private:
  QString text_;
  CmdList cmds_;
};
}  // namespace flow
