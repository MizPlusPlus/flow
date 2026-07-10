#pragma once
#include "flow_time.h"
#include "flow_database.h"
#include "etc_qt_widgets.h"

namespace flow
{
class SequenceEditor;
class MatrixEditor;
class ImportDialog;
class ExportDialog;

class ImportExportAction : public QAction
{
  Q_OBJECT

public:
  ImportExportAction(ImportExportType type, QObject* parent = nullptr);

Q_SIGNALS:
  void importExportTriggered(ImportExportType type);

private Q_SLOTS:
  void onTriggered(bool checked);

private:
  ImportExportType type_ = ImportExportType::kInvalid;
};

class MainWindow : public QWidget, public DatabaseCallbacks
{
  Q_OBJECT

public:
  MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

  void DatabaseCallback_Changed(const ObjectKeyList& keys) override;

protected:
  void showEvent(QShowEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dragMoveEvent(QDragMoveEvent* event) override;
  void dropEvent(QDropEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;
  void closeEvent(QCloseEvent* event) override;

private Q_SLOTS:
  void onFileNew();
  void onFileOpen();
  void onFileMerge();
  void onFileSave();
  void onFileSaveAs();
  void onFileImport(ImportExportType type);
  void onFileExport(ImportExportType type);
  void onFileImportAudio();
  void onFileExportAudio();
  void onFileRemoveAudio();
  void onFileExit();
  void onEditUndo();
  void onEditRedo();
  void onEditPreferences();
  void onToggleEditor();
  void onTimeFormatToggled(bool checked);
  void onResetTimelineScale();
  void onToggleLog();
  void onFilesDropped();
  void onSplitterMoved();
  void onAbout();

private:
  QMenuBar* menu_ = nullptr;
  QAction* time_format_actions_[static_cast<int>(Time::Format::kCount)];
  QAction* undo_action_ = nullptr;
  QAction* redo_action_ = nullptr;
  QAction* export_audio_action_ = nullptr;
  QAction* remove_audio_action_ = nullptr;
  QAction* editor_action_ = nullptr;
  QAction* toggle_log_action_ = nullptr;
  QSplitter* splitter_ = nullptr;
  SequenceEditor* seq_editor_ = nullptr;
  MatrixEditor* matrix_editor_ = nullptr;
  bool log_visible_ = false;
  ImportDialog* import_dialog_ = nullptr;
  ExportDialog* export_dialog_ = nullptr;
  QList<QUrl> dropped_files_;
  Qt::KeyboardModifiers dropped_files_mods_ = Qt::NoModifier;
  bool loaded_defaults_ = false;
  ObjectDirtyFlags dirty_;

  QMenuBar* CreateMenuBar();

  void SetTimeFormat(Time::Format format);
  void Refresh();
  void RefreshRuntime(bool save_defaults = false);
  void RefreshSettings(bool save_defaults = false);
  void RefreshAudio();
  void Save(bool save_as);
  void Open(const QString& path, bool merge);
  bool CanDiscardEdits();
  void HandleHotKey(int index);
  void UpdateEditor();
  void SetLogVisible(bool b);
  void UpdateLogVisible();
  void LoadDefaults();
  void SaveDefaults();
};
}  // namespace flow
