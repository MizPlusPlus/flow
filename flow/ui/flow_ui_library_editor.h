#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class LibraryView;

class LibraryEditor : public QWidget
{
  Q_OBJECT

public:
  LibraryEditor(QWidget* parent = nullptr);

  LibraryView& GetView() { return *view_; }

private:
  LibraryView* view_ = nullptr;
};
}  // namespace flow
