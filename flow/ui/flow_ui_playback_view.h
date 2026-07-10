#pragma once
#include "flow_globals.h"
#include "flow_database.h"
#include "etc_qt_widgets.h"

namespace flow
{
class IconButton;

class PlaybackView : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  PlaybackView(QWidget* parent = nullptr);
  ~PlaybackView() override;

  bool eventFilter(QObject* watched, QEvent* event) override;

protected:
  void showEvent(QShowEvent* event) override;

private Q_SLOTS:
  void onSeqsCurrentIndexChanged(int index);
  void onIconClicked(IconType icon, bool on);
  void onFPSEditingFinished();

private:
  QComboBox* seqs_ = nullptr;
  QLabel* time_ = nullptr;
  QLabel* ltc_ = nullptr;
  IconButton* play_pause_ = nullptr;
  QLineEdit* fps_ = nullptr;
  IconButton* loop_ = nullptr;
  IconButton* speaker_ = nullptr;
  IconButton* network_ = nullptr;
  Time::Format time_format_ = Time::Format::kDefault;
  ObjectDirtyFlags dirty_;

  void Refresh();
  void RefreshSeqs();
  void RefreshEngine();
  void RefreshSettings();
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
};
}  // namespace flow
