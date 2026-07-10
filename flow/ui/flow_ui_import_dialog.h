#pragma once
#include "flow_import.h"
#include "etc_qt_widgets.h"

namespace flow
{
class ImportDialog : public QDialog
{
  Q_OBJECT

public:
  explicit ImportDialog(QWidget* parent = nullptr);

  void Init(ImportExportType type, const QString& path);
  QSize sizeHint() const;
  Importer::Options GetOptions() const;

private:
  ImportExportType type_ = ImportExportType::kInvalid;
  QLineEdit* path_ = nullptr;
  QLineEdit* offset_ = nullptr;
  QComboBox* bookmarks_ = nullptr;
  QCheckBox* tracks_ = nullptr;
};
}  // namespace flow
