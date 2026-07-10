#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class PlaybackView;

class PlaybackEditor : public QWidget
{
  Q_OBJECT

public:
  PlaybackEditor(QWidget* parent = nullptr);

  PlaybackView& GetView() { return *view_; }

private:
  PlaybackView* view_ = nullptr;
};
}  // namespace flow
