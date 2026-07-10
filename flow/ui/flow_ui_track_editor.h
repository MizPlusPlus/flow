#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class Title;
class TrackView;

class TrackEditor : public QWidget
{
  Q_OBJECT

public:
  TrackEditor(QWidget* parent = nullptr);

  Title& GetTitle() { return *title_; }
  TrackView& GetView() { return *view_; }

private:
  Title* title_ = nullptr;
  TrackView* view_ = nullptr;
};
}  // namespace flow
