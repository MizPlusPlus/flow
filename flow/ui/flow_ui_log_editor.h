#pragma once
#include "flow_database.h"
#include "etc_qt_widgets.h"

namespace flow
{
class LogView;

class LogEditor : public QWidget, private DatabaseCallbacks
{
  Q_OBJECT

public:
  LogEditor(QWidget* parent = nullptr);
  ~LogEditor() override;

  LogView& GetView() { return *view_; }

private Q_SLOTS:
  void onDebugClicked(bool checked);

protected:
  void showEvent(QShowEvent* event) override;

private:
  QPushButton* debug_ = nullptr;
  LogView* view_ = nullptr;

  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
  void RefreshSettings();
};
}  // namespace flow
