#include "flow_ui_library_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_library_view.h"
#include "flow_ui_library_inspector.h"

#include "flow_leak_detector.h"

namespace flow
{
LibraryEditor::LibraryEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  Title* title = new Title(tr("Library"), this);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, 0, 0);

  QSplitter* splitter = new QSplitter(this);
  splitter->setStyleSheet(QLatin1String("QSplitter::handle { background-color: #282828; }"));
  grid->addWidget(splitter, 1, 0);

  view_ = new LibraryView(splitter);
  splitter->addWidget(view_);

  LibraryInspector* inspector = new LibraryInspector(splitter);
  splitter->addWidget(inspector);

  connect(view_, &LibraryView::inspectorDataChanged, inspector, &LibraryInspector::onInspectorDataChanged);
  connect(inspector, &LibraryInspector::inspectorDataEdited, view_, &LibraryView::onInspectorDataEdited);

  title->SetFocusWidget(&view_->GetTree());
}
}  // namespace flow
