#pragma once
#include "etc_qt_core.h"

#include <unordered_map>

namespace flow
{
class EosFixLib
{
public:
  EosFixLib() = default;

  void Load();
  std::optional<uint32_t> Find(const QString& name) const;

private:
  typedef std::unordered_map<QString, uint32_t> ParamList;

  bool loaded_ = false;
  ParamList params_;
};
}  // namespace flow
