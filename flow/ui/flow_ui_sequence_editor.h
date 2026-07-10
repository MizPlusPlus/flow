#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class TrackEditor;
class TimelineEditor;
class InspectorEditor;

class SequenceEditor : public QWidget
{
  Q_OBJECT

public:
  SequenceEditor(QWidget* parent = nullptr);

  TrackEditor* GetTrackEditor() { return track_; }
  TimelineEditor* GetTimelineEditor() { return timeline_; }

private Q_SLOTS:
  void onTracksChanged();
  void onScrollChanged();

protected:
  void wheelEvent(QWheelEvent* event) override;

private:
  TrackEditor* track_ = nullptr;
  TimelineEditor* timeline_ = nullptr;
};
}  // namespace flow
