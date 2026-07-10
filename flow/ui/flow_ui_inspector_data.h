#pragma once
#include "flow_globals.h"
#include "etc_qt_core.h"
#include "etc_qt_gui.h"

#include <vector>

namespace flow
{
struct InspectorItem
{
  QVariant value;
  bool conflict = false;

  InspectorItem(const QVariant& Value = QVariant(), bool Conflict = false)
    : value(Value)
    , conflict(Conflict)
  {
  }

  bool operator==(const InspectorItem& other) const { return (value == other.value && conflict == other.conflict); }
  bool operator!=(const InspectorItem& other) const { return !operator==(other); }
};

typedef std::unordered_map<PropType, InspectorItem> InspectorItemList;

struct InspectorData
{
  InspectorItemList items;
  size_t count = 0;

  void Add(PropType prop, const QVariant& value);
  bool HasConflict(PropType prop) const;

  bool operator==(const InspectorData& other) const { return (items == other.items && count == other.count); }
  bool operator!=(const InspectorData& other) const { return !operator==(other); }
};
}  // namespace flow
