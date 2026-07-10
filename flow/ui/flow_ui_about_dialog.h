#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class AboutDialog : public QDialog
{
  Q_OBJECT

public:
  explicit AboutDialog(QWidget* parent = nullptr);
};
}  // namespace flow
