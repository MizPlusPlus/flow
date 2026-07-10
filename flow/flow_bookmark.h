#pragma once
#include "etc_qt_core.h"

namespace flow
{
class Json;

class Bookmark
{
public:
  Bookmark() = default;
  bool operator==(const Bookmark& other) const;
  bool operator!=(const Bookmark& other) const { return !operator==(other); }

  const QUuid& GetId() const { return id_; }
  void SetId(const QUuid& id) { id_ = id; }
  bool GetPause() const { return pause_; }
  void SetPause(bool pause) { pause_ = pause; }
  void ToJson(Json& json) const;
  void FromJson(const Json& json);

private:
  QUuid id_ = QUuid::createUuid();
  bool pause_ = false;
};
}  // namespace flow
