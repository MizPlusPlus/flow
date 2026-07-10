#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class Title;
class MatrixView;

class MatrixEditor : public QWidget
{
  Q_OBJECT

public:
  MatrixEditor(QWidget* parent = nullptr);

  Title& GetTitle() { return *title_; }
  MatrixView& GetView() { return *view_; }

private:
  Title* title_ = nullptr;
  MatrixView* view_ = nullptr;
};
}  // namespace flow
