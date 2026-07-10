#pragma once
#include "flow_log.h"
#include "flow_circular_array.h"
#include "etc_qt_widgets.h"

namespace flow
{
enum class ExportMode
{
  kText,
  kScreenshot
};

class ListWidget : public QWidget, private LogCallbacks
{
  Q_OBJECT

public:
  struct ExportPath
  {
    ExportMode mode = ExportMode::kText;
    QString name;
    QString path;

    bool isValid() const;
    QVariant toVariant() const;
    void fromVariant(const QVariant& variant);
  };

  typedef std::vector<ExportPath> ExportPathList;

  ListWidget(size_t max_line_count, QWidget* parent);
  ~ListWidget() override;

  QSize sizeHint() const override { return QSize(600, 100); }
  void Clear();
  void SelectAll(bool b);
  void AddMessages(const Log::Q& messages);
  const QString& GetFilter() const { return filter_; }
  void SetFilter(const QString& filter);
  const ExportPathList& GetExportPathList() const { return export_path_list_; }
  void SetExportPathList(const ExportPathList& path_list) { export_path_list_ = path_list; }

Q_SIGNALS:
  void updateExportPathsForContextMenu();

private Q_SLOTS:
  void onScroll(int value);
  void onTriggered(QAction* action);

private:
  void UpdateFontPrivate();

protected:
  struct Msg
  {
    QString text;
    QColor color;
    bool visible = true;
    bool selected = false;

    void Filter(const QString& filter);
  };

  typedef CircularArray<Msg> MsgQ;
  typedef std::vector<size_t> Lines;

  MsgQ q_;
  Lines lines_;
  size_t selection_start_ = 0;
  size_t selection_end_ = 0;
  int line_height_ = 0;
  int line_width_ = 0;
  QScrollBar* v_scroll_bar_ = nullptr;
  QScrollBar* h_scroll_bar_ = nullptr;
  bool forwarding_wheel_event_ = false;
  bool auto_scroll_ = true;
  QString filter_;
  ExportPathList export_path_list_;

  size_t GetFirstVisibleIndex() const;
  void GetContentsRect(QRect& r) const;
  void UpdateFont();
  void UpdateVScrollBar();
  void UpdateHScrollBar();
  bool event(QEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;
  void paintEvent(QPaintEvent* event) override;
  void wheelEvent(QWheelEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void keyReleaseEvent(QKeyEvent* event) override;
  int GetIndexForMousePos(int y) const;
  void HandleMouseEvent(QMouseEvent* event);
  void HandleKeyEvent(QKeyEvent* event);
  void CopyToClipboard();
  void Open();
  void EnsureVisible(size_t index);
  void SelectToIndex(size_t index, bool ensure_visible);
  void SetSelected(size_t index, bool selected, bool clear_selection, bool ensure_visible);
  void ResetSelection();
  const Msg& GetMsg(size_t index) const;
  void UpdateLines();
  void LogCallback_Messages(const Log::Q& q) override;
};

class LogView : public QWidget
{
  Q_OBJECT

public:
  LogView(QWidget* parent = nullptr);

  ListWidget& GetListWidget() { return *list_; }

private:
  ListWidget* list_ = nullptr;
};
}  // namespace flow
