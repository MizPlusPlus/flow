#include "flow_ui_playback_editor.h"
#include "flow_ui_title.h"
#include "flow_ui_playback_view.h"

#include "flow_leak_detector.h"

namespace flow
{
PlaybackEditor::PlaybackEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  Title* title = new Title(tr("Playback"), this);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, 0, 0);

  view_ = new PlaybackView(this);
  grid->addWidget(view_, 1, 0);
}
}  // namespace flow
