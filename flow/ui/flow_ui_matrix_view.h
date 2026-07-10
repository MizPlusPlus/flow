#pragma once
#include "flow_globals.h"
#include "flow_database.h"
#include "flow_ui_icon_button.h"
#include "etc_qt_widgets.h"

#include <optional>

namespace flow
{
class MatrixWidget : public IconButton
{
  Q_OBJECT

public:
  struct State
  {
    bool active = false;
    bool paused = true;
    bool loop = true;
    bool finished = false;
    float fps = 30;
    float percent = 0;
    QColor color;
    QString time_str;

    bool operator==(const State& other) const;
    bool operator!=(const State& other) const { return !operator==(other); }
  };

  MatrixWidget(size_t index, QWidget* parent = nullptr);

  void SetState(const State& state);
  void SetId(const QUuid& id) { id_ = id; }

Q_SIGNALS:
  void configure(size_t index);

private Q_SLOTS:
  void onCustomContextMenuRequested(const QPoint& pos);
  void onConfigure();

protected:
  void paintEvent(QPaintEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;

private:
  size_t index_ = 0;
  State state_;
  QUuid id_;

  void HandleMouseEvent(QMouseEvent* event);
};

class MatrixView : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  MatrixView(QWidget* parent = nullptr);
  ~MatrixView() override;

private Q_SLOTS:
  void onConfigure(size_t index);

protected:
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;

private:
  enum class Constants
  {
    kCols = 8,
    kRows = 8,

    kTotal = kCols * kRows
  };

  typedef std::vector<MatrixWidget*> WidgetList;
  WidgetList widgets_;

  void Refresh();
  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;
};
}  // namespace flow
