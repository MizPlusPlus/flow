#pragma once
#include "etc_qt_core.h"
#include "flow_object_key_list.h"

namespace flow
{
class MimeData
{
public:
  MimeData(const QMimeData* data = nullptr);

  void Clear() { object_list_.Clear(); }
  void FromQMimeData(const QMimeData* data);
  QMimeData* ToQMimeData() const;
  const ObjectKeyList& GetObjectList() const { return object_list_; }
  void SetObjectList(const ObjectKeyList& object_list) { object_list_ = object_list; }

  static QString MimeType();

private:
  ObjectKeyList object_list_;
};
}  // namespace flow
