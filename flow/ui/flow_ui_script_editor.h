#pragma once
#include "etc_qt_widgets.h"
#include "etc_qt_qml.h"

namespace flow
{
class ScriptEditor : public QWidget
{
  Q_OBJECT

public:
  ScriptEditor(QWidget* parent = nullptr);

  QString GetText() const { return edit_->toPlainText(); }
  void SetText(const QString& text);

Q_SIGNALS:
  void changed();

private Q_SLOTS:
  void onHelpClicked(bool checked);
  void onApplyClicked(bool checked);

protected:
  void hideEvent(QHideEvent* event) override;

private:
  QTextEdit* edit_ = nullptr;
  QTextEdit* output_ = nullptr;
  std::unique_ptr<QTextEdit> help_;
  QJSEngine js_;

  void UpdateOutput();
};
}  // namespace flow
