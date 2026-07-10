#include "flow_ui_add_layer_popup.h"

#include "flow_leak_detector.h"

namespace flow
{
AddLayerPopup::AddLayerPopup(QWidget* parent /*= nullptr*/)
  : QWidget(parent, Qt::Popup)
{
  setAttribute(Qt::WA_DeleteOnClose);

  QGridLayout* grid = new QGridLayout(this);

  name_ = new QLineEdit(this);
  name_->setText(QLatin1String("/param/new"));
  name_->setSelection(7, 3);
  connect(name_, &QLineEdit::returnPressed, this, &AddLayerPopup::onReturnPressed);
  grid->addWidget(name_, 0, 0);

  QPushButton* button = new QPushButton(tr("OK"), this);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &AddLayerPopup::onOKClicked);
  grid->addWidget(button, 0, 1);
}

void AddLayerPopup::Popup()
{
  QSize sh = sizeHint();
  move(QCursor::pos() - QPointF(sh.width() / 2.0, sh.height() / 2.0).toPoint());
  show();
  name_->setFocus();
}

void AddLayerPopup::Finish()
{
  emit addLayer(name_->text());
  close();
}

void AddLayerPopup::onOKClicked(bool /*checked*/)
{
  Finish();
}

void AddLayerPopup::onReturnPressed()
{
  Finish();
}
}  // namespace flow
