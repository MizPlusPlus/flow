#include "flow_ui_sequence_editor.h"
#include "flow_ui_track_editor.h"
#include "flow_ui_track_view.h"
#include "flow_ui_timeline_editor.h"
#include "flow_ui_timeline_view.h"
#include "flow_ui_playback_editor.h"
#include "flow_ui_library_editor.h"
#include "flow_ui_inspector_editor.h"
#include "flow_ui_timeline_inspector_view.h"
#include "flow_ui_title.h"

#include "flow_leak_detector.h"

namespace flow
{
SequenceEditor::SequenceEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);

  QSplitter* splitter = new QSplitter(this);
  grid->addWidget(splitter, 0, 0);

  track_ = new TrackEditor(splitter);
  splitter->addWidget(track_);

  timeline_ = new TimelineEditor(splitter);
  splitter->addWidget(timeline_);

  int title_height = qMax(track_->GetTitle().height(), timeline_->GetTitle().height());
  track_->GetTitle().setFixedHeight(title_height);
  timeline_->GetTitle().setFixedHeight(title_height);

  QSplitter* right_splitter = new QSplitter(Qt::Vertical, splitter);
  splitter->addWidget(right_splitter);

  PlaybackEditor* playback = new PlaybackEditor(right_splitter);
  right_splitter->addWidget(playback);

  right_splitter->addWidget(new LibraryEditor(right_splitter));

  InspectorEditor* inspector = new InspectorEditor(right_splitter);
  right_splitter->addWidget(inspector);

  connect(&timeline_->GetView(), &TimelineView::tracksChanged, this, &SequenceEditor::onTracksChanged);
  connect(&timeline_->GetView(), &TimelineView::scrollChanged, this, &SequenceEditor::onScrollChanged);
  connect(&timeline_->GetView(), &TimelineView::inspectorDataChanged, &inspector->GetView(), &TimelineInspectorView::onInspectorDataChanged);
  connect(&inspector->GetView(), &TimelineInspectorView::inspectorDataEdited, &timeline_->GetView(), &TimelineView::onInspectorDataEdited);

  onTracksChanged();
  onScrollChanged();
}

void SequenceEditor::onTracksChanged()
{
  track_->GetView().SyncTracks(timeline_->GetView());
}

void SequenceEditor::onScrollChanged()
{
  track_->GetView().SyncScroll(timeline_->GetView());
}

void SequenceEditor::wheelEvent(QWheelEvent* event)
{
  timeline_->GetView().HandleWheel(event);
}
}  // namespace flow
