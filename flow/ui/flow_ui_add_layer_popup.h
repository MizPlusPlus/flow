#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class AddLayerPopup : public QWidget
{
  Q_OBJECT

public:
  explicit AddLayerPopup(QWidget* parent = nullptr);
  void Popup();

Q_SIGNALS:
  void addLayer(const QString& name);

private Q_SLOTS:
  void onOKClicked(bool checked);
  void onReturnPressed();

private:
  QLineEdit* name_ = nullptr;

  void Finish();
};
}  // namespace flow
