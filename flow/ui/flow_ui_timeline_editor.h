#pragma once
#include "flow_database.h"
#include "etc_qt_widgets.h"

namespace flow
{
class Title;
class TimelineView;
class BusyIndicator;

class TimelineEditor : public QWidget, private DatabaseCallbacks
{
  Q_OBJECT

public:
  TimelineEditor(QWidget* parent = nullptr);

  Title& GetTitle() { return *title_; }
  TimelineView& GetView() { return *view_; }

private Q_SLOTS:
  void onSnapClicked(bool checked);

protected:
  void showEvent(QShowEvent* event) override;

private:
  Title* title_ = nullptr;
  BusyIndicator* busy_ = nullptr;
  QLabel* status_ = nullptr;
  QPushButton* snap_ = nullptr;
  TimelineView* view_ = nullptr;
  ObjectDirtyFlags dirty_;

  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
  void Refresh();
  void RefreshSettings();
  void RefreshStatus();
  void RefreshSeq();
};
}  // namespace flow
