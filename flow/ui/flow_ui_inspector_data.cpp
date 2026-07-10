#include "flow_ui_inspector_data.h"

#include "flow_leak_detector.h"

namespace flow
{
void InspectorData::Add(PropType prop, const QVariant& value)
{
  InspectorItemList::iterator i = items.find(prop);
  if (i == items.end())
  {
    items[prop] = InspectorItem(value);
    return;
  }

  if (!i->second.conflict && i->second.value != value)
    i->second.conflict = true;
}

bool InspectorData::HasConflict(PropType prop) const
{
  InspectorItemList::const_iterator i = items.find(prop);
  return (i != items.end() && i->second.conflict);
}
}  // namespace flow
