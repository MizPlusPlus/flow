#pragma once
#include "flow_export.h"
#include "etc_qt_widgets.h"

namespace flow
{
class ExportDialog : public QDialog
{
  Q_OBJECT

public:
  explicit ExportDialog(QWidget* parent = nullptr);

  void Init(ImportExportType type, const QString& path);
  QSize sizeHint() const;
  Exporter::Options GetOptions() const;

private:
  ImportExportType type_ = ImportExportType::kInvalid;
  QLineEdit* path_ = nullptr;
  QLineEdit* name_ = nullptr;
  QLabel* show_control_type_label_ = nullptr;
  QLineEdit* show_control_type_ = nullptr;
  QLineEdit* id_ = nullptr;
  QLineEdit* offset_ = nullptr;
  QCheckBox* ltc_ = nullptr;
};
}  // namespace flow
