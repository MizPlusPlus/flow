#include "flow_ui_matrix_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_matrix_view.h"

#include "flow_leak_detector.h"

namespace flow
{
MatrixEditor::MatrixEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  title_ = new Title(tr("Matrix"), this);
  title_->setFixedHeight(title_->sizeHint().height());
  grid->addWidget(title_, 0, 0);

  view_ = new MatrixView(this);
  grid->addWidget(view_, 1, 0);

  title_->SetFocusWidget(view_);
}
}  // namespace flow
