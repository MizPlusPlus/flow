#pragma once
#include "flow_cmd.h"

namespace flow
{
struct DatabaseOp
{
  Cmd cmd;

  explicit DatabaseOp(const Cmd& op = Cmd())
    : cmd(op)
  {
  }
};

typedef std::vector<DatabaseOp> DatabaseOpList;
}  // namespace flow
