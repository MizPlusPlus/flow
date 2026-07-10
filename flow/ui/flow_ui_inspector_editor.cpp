#include "flow_ui_inspector_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_timeline_inspector_view.h"

#include "flow_leak_detector.h"

namespace flow
{
InspectorEditor::InspectorEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  Title* title = new Title(tr("Inspector"), this);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, 0, 0);

  view_ = new TimelineInspectorView(this);
  grid->addWidget(view_, 1, 0);
}
}  // namespace flow
