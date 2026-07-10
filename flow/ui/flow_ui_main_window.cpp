#include "flow_ui_main_window.h"
#include "flow_lib.h"
#include "flow_version.h"
#include "flow_app_version.h"
#include "flow_ui_sequence_editor.h"
#include "flow_settings_object.h"
#include "flow_ui_timeline_editor.h"
#include "flow_ui_timeline_view.h"
#include "flow_runtime_object.h"
#include "flow_ui_preferences_view.h"
#include "flow_audio_object.h"
#include "flow_ui_audio_import_dialog.h"
#include "flow_ui_import_dialog.h"
#include "flow_ui_export_dialog.h"
#include "flow_import.h"
#include "flow_export.h"
#include "flow_engine_object.h"
#include "flow_ui_log_editor.h"
#include "flow_ui_matrix_editor.h"
#include "flow_ui_matrix_view.h"
#include "flow_ui_about_dialog.h"
#include "etc_qt_multimedia.h"

#include "flow_leak_detector.h"

namespace flow
{
ImportExportAction::ImportExportAction(ImportExportType type, QObject* parent /*= nullptr*/)
  : QAction(GetImportExportTypeName(type, TextFormat::kTranslated), parent)
  , type_(type)
{
  connect(this, &ImportExportAction::triggered, this, &ImportExportAction::onTriggered);
}

void ImportExportAction::onTriggered(bool /*checked*/)
{
  emit importExportTriggered(type_);
}

MainWindow::MainWindow(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setAcceptDrops(true);

  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(0);
  menu_ = CreateMenuBar();
  grid->addWidget(menu_, 0, 0);

  splitter_ = new QSplitter(Qt::Vertical, this);
  grid->addWidget(splitter_, 1, 0);

  QWidget* editor = new QWidget(this);
  splitter_->addWidget(editor);

  QGridLayout* editor_grid = new QGridLayout(editor);
  editor_grid->setContentsMargins(0, 0, 0, 0);
  editor_grid->setSpacing(0);

  seq_editor_ = new SequenceEditor(this);
  editor_grid->addWidget(seq_editor_, 0, 0);

  matrix_editor_ = new MatrixEditor(this);
  editor_grid->addWidget(matrix_editor_, 0, 0);
  matrix_editor_->hide();

  LogEditor* log = new LogEditor(splitter_);
  connect(splitter_, &QSplitter::splitterMoved, this, &MainWindow::onSplitterMoved);
  splitter_->addWidget(log);

  FLOWDB.Subscribe(this, ObjectType::kRuntime);
  FLOWDB.Subscribe(this, ObjectType::kSettings);
  FLOWDB.Subscribe(this, ObjectType::kAudio);

  dirty_.set();
  Refresh();

  UpdateEditor();
  UpdateLogVisible();

  seq_editor_->GetTimelineEditor()->GetView().setFocus();
}

MainWindow::~MainWindow()
{
  FLOWDB.Unsubscribe(this);
}

QMenuBar* MainWindow::CreateMenuBar()
{
  QMenuBar* menu = new QMenuBar(this);

  QMenu* file = menu->addMenu(tr("&File"));
  file->addAction(tr("&New"), this, &MainWindow::onFileNew);
  file->addSeparator();
  file->addAction(tr("&Open"), this, &MainWindow::onFileOpen);
  file->addAction(tr("&Merge"), this, &MainWindow::onFileMerge);
  file->addSeparator();
  file->addAction(tr("&Save"), this, &MainWindow::onFileSave);
  file->addAction(tr("Save &As"), this, &MainWindow::onFileSaveAs);
  file->addSeparator();
  QMenu* sub = file->addMenu(tr("&Import"));
  for (int i = 0; i < static_cast<int>(ImportExportType::kCount); ++i)
  {
    ImportExportAction* action = new ImportExportAction(static_cast<ImportExportType>(i), menu);
    connect(action, &ImportExportAction::importExportTriggered, this, &MainWindow::onFileImport);
    sub->addAction(action);
  }
  sub = file->addMenu(tr("&Export"));
  for (int i = 0; i < static_cast<int>(ImportExportType::kCount); ++i)
  {
    ImportExportAction* action = new ImportExportAction(static_cast<ImportExportType>(i), menu);
    connect(action, &ImportExportAction::importExportTriggered, this, &MainWindow::onFileExport);
    sub->addAction(action);
  }
  file->addSeparator();
  file->addAction(tr("Import A&udio"), this, &MainWindow::onFileImportAudio);
  export_audio_action_ = file->addAction(tr("&Export Audio"), this, &MainWindow::onFileExportAudio);
  remove_audio_action_ = file->addAction(tr("&Remove Audio"), this, &MainWindow::onFileRemoveAudio);
  file->addSeparator();
  file->addAction(tr("E&xit"), this, &MainWindow::onFileExit);

  QMenu* edit = menu->addMenu(tr("&Edit"));
  undo_action_ = edit->addAction(QString(), this, &MainWindow::onEditUndo);
  redo_action_ = edit->addAction(QString(), this, &MainWindow::onEditRedo);
  edit->addAction(tr("&Preferences..."), this, &MainWindow::onEditPreferences);

  QMenu* view = menu->addMenu(tr("&View"));
  editor_action_ = view->addAction(QString(), this, &MainWindow::onToggleEditor);
  QMenu* time_format = view->addMenu(tr("&Time"));

  for (int format = 0; format < static_cast<int>(Time::Format::kCount); ++format)
  {
    time_format_actions_[format] = time_format->addAction(GetTimeFormatName(static_cast<Time::Format>(format), TextFormat::kTranslated));
    time_format_actions_[format]->setCheckable(true);
    time_format_actions_[format]->setData(format);
    connect(time_format_actions_[format], &QAction::toggled, this, &MainWindow::onTimeFormatToggled);
  }

  view->addAction(tr("&Reset Zoom"), this, &MainWindow::onResetTimelineScale);
  toggle_log_action_ = view->addAction(QString(), this, &MainWindow::onToggleLog);

  QMenu* help = menu->addMenu(tr("&Help"));
  help->addAction(tr("&About"), this, &MainWindow::onAbout);

  return menu;
}

bool MainWindow::CanDiscardEdits()
{
  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime && runtime->GetEdited())
  {
    QMessageBox dialog;
    dialog.setText(tr("There are unsaved changes."));
    dialog.setInformativeText(tr("Do you want to save your changes?"));
    dialog.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    dialog.setDefaultButton(QMessageBox::Save);
    switch (dialog.exec())
    {
      case QMessageBox::Save: onFileSave(); return false;
      case QMessageBox::Cancel: return false;
    }
  }

  return true;
}

void MainWindow::onFileNew()
{
  if (!CanDiscardEdits())
    return;

  FLOWDB.Submit(Cmd(CmdType::kNew));
}

void MainWindow::onFileOpen()
{
  Open(QString(), /*merge*/ false);
}

void MainWindow::onFileMerge()
{
  Open(QString(), /*merge*/ true);
}

void MainWindow::onFileImportAudio()
{
  QString path;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime && !runtime->GetPath().isEmpty())
    path = QFileInfo(runtime->GetPath()).absolutePath();

  if (path.isEmpty() || !QFileInfo(path).exists())
    path = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);

  path = QFileDialog::getOpenFileName(this, tr("Import Audio"), path, tr("Audio Files (*.*)"));
  if (path.isEmpty())
    return;

  if (!ImportAudio(path, this))
    return;

  // update path
  runtime = FLOWDB.FindRuntime();
  if (runtime)
  {
    Cmd cmd(runtime->GetKey());
    RuntimeObject::WritePath(path, cmd.json());
    FLOWDB.Submit(cmd);
  }
}

void MainWindow::onFileExportAudio()
{
  std::shared_ptr<const AudioObject> audio = FLOWDB.FindAudio();
  if (!audio)
    return;

  if (audio->GetFileData().isEmpty())
    return;

  QString path = audio->GetName();

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (!QFileInfo(path).absoluteDir().exists() && runtime && !runtime->GetPath().isEmpty())
    path = QFileInfo(runtime->GetPath()).absolutePath();

  if (path.isEmpty() || !QFileInfo(path).absoluteDir().exists())
    path = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);

  path = QFileDialog::getSaveFileName(this, tr("Export Audio"), path, tr("Audio File (*.%1)").arg(QFileInfo(path).completeSuffix()));
  if (path.isEmpty())
    return;

  QFile file(path);
  if (!file.open(QFile::WriteOnly | QFile::Truncate))
  {
    QMessageBox::critical(this, QString(), tr("Unable to export to %1").arg(NativePath(path)));
    return;
  }

  if (file.write(audio->GetFileData()) != static_cast<qint64>(audio->GetFileData().size()))
  {
    QMessageBox::critical(this, QString(), tr("Error exporting to %1").arg(NativePath(path)));
    return;
  }

  file.flush();
  file.close();
}

void MainWindow::onFileRemoveAudio()
{
  AudioObject audio;
  Cmd cmd(audio.GetKey());
  FLOWDB.Submit(cmd);
}

void MainWindow::Open(const QString& path, bool merge)
{
  if (!merge && !CanDiscardEdits())
    return;

  std::shared_ptr<const RuntimeObject> runtime;

  QString open_path(path);
  if (open_path.isEmpty())
  {
    runtime = FLOWDB.FindRuntime();
    if (runtime && !runtime->GetPath().isEmpty())
      open_path = QFileInfo(runtime->GetPath()).absolutePath();

    if (open_path.isEmpty() || !QFileInfo(open_path).exists())
      open_path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);

    open_path = QFileDialog::getOpenFileName(this, merge ? tr("Merge") : tr("Open"), open_path, tr("Flow Projects (*.flow)"));
    if (open_path.isEmpty())
      return;
  }

  FLOWDB.Open(open_path, merge);

  // update path
  runtime = FLOWDB.FindRuntime();
  if (runtime)
  {
    Cmd cmd(runtime->GetKey());
    RuntimeObject::WritePath(open_path, cmd.json());
    RuntimeObject::WriteSave(open_path, cmd.json());
    FLOWDB.Submit(cmd);
  }
}

void MainWindow::onFileSave()
{
  Save(/*save_as*/ false);
}

void MainWindow::onFileSaveAs()
{
  Save(/*save_as*/ true);
}

void MainWindow::onFileImport(ImportExportType type)
{
  QString path;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime && !runtime->GetPath().isEmpty())
    path = QFileInfo(runtime->GetPath()).absolutePath();

  if (path.isEmpty() || !QFileInfo(path).absoluteDir().exists())
    path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);

  QString name = GetImportExportTypeName(type, TextFormat::kTranslated);
  path = QFileDialog::getOpenFileName(this, QStringLiteral("%1 %2").arg(tr("Import")).arg(name), path, QStringLiteral("%1 (*.%2)").arg(name).arg(GetImportExportTypeFileExt(type)));
  if (path.isEmpty())
    return;

  if (!import_dialog_)
    import_dialog_ = new ImportDialog(this);

  import_dialog_->Init(type, path);
  if (import_dialog_->exec() != ExportDialog::Accepted)
    return;

  QString error;
  if (!Importer::Import(path, import_dialog_->GetOptions(), error))
  {
    QString text = tr("Unable to import %1").arg(NativePath(path));
    if (!error.isEmpty())
      text += QStringLiteral("\n\n%1").arg(error);
    QMessageBox::critical(this, QString(), text);
  }

  // update path
  if (runtime)
  {
    Cmd cmd(runtime->GetKey());
    RuntimeObject::WritePath(path, cmd.json());
    FLOWDB.Submit(cmd);
  }
}

void MainWindow::onFileExport(ImportExportType type)
{
  QString path;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime)
    path = runtime->GetPath();

  if (path.isEmpty() || !QFileInfo(path).absoluteDir().exists())
    path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);

  QString filename;
  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (seq)
    filename = seq->GetName();

  if (filename.isEmpty())
    filename = QLatin1String("flow");

  if (!filename.endsWith(QLatin1Char('.')))
    filename += QLatin1Char('.');

  filename += GetImportExportTypeFileExt(type);

  QFileInfo fi(path);
  if (fi.isDir())
    path = QDir(path).absoluteFilePath(filename);
  else
    path = fi.absoluteDir().absoluteFilePath(filename);

  QString name = GetImportExportTypeName(type, TextFormat::kTranslated);
  path = QFileDialog::getSaveFileName(this, QStringLiteral("%1 %2").arg(tr("Export")).arg(name), path, QStringLiteral("%1 (*.%2)").arg(name).arg(GetImportExportTypeFileExt(type)));
  if (path.isEmpty())
    return;

  if (!export_dialog_)
    export_dialog_ = new ExportDialog(this);

  export_dialog_->Init(type, path);
  if (export_dialog_->exec() != ExportDialog::Accepted)
    return;

  QString error;
  if (!Exporter::Export(path, export_dialog_->GetOptions(), error))
  {
    QString text = tr("Unable to export %1").arg(NativePath(path));
    if (!error.isEmpty())
      text += QStringLiteral("\n\n%1").arg(error);
    QMessageBox::critical(this, QString(), text);
  }

  // update path
  if (runtime)
  {
    Cmd cmd(runtime->GetKey());
    RuntimeObject::WritePath(path, cmd.json());
    FLOWDB.Submit(cmd);
  }
}

void MainWindow::Save(bool save_as)
{
  QString path;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime)
    path = runtime->GetSave();

  if (save_as || path.isEmpty())
  {
    if (path.isEmpty())
      path = runtime->GetPath();

    if (path.isEmpty() || !QFileInfo(path).absoluteDir().exists())
      path = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);

    path = QFileDialog::getSaveFileName(this, tr("Save"), path, tr("Flow Projects (*.flow)"));
    if (path.isEmpty())
      return;
  }

  if (!FLOWDB.Save(path))
  {
    QMessageBox::critical(this, QString(), tr("Unable to save to %1").arg(NativePath(path)));
    return;
  }

  CmdGroup group;

  // update path
  if (runtime)
  {
    Cmd cmd(runtime->GetKey());
    RuntimeObject::WritePath(path, cmd.json());
    RuntimeObject::WriteSave(path, cmd.json());
    group.Add(cmd);
  }

  group.Add(Cmd(CmdType::kSaved));  // mark save point
  FLOWDB.Submit(group);
}

void MainWindow::onFileExit()
{
  qApp->quit();
}

void MainWindow::onEditUndo()
{
  FLOWDB.Submit(Cmd(CmdType::kUndo));
}

void MainWindow::onEditRedo()
{
  FLOWDB.Submit(Cmd(CmdType::kRedo));
}

void MainWindow::onEditPreferences()
{
  PreferencesView* prefs = new PreferencesView(this);
  prefs->setAttribute(Qt::WA_DeleteOnClose);
  prefs->setWindowFlags(prefs->windowFlags() | Qt::Tool);
  prefs->move(QCursor::pos());
  prefs->show();
  prefs->activateWindow();
}

void MainWindow::onToggleEditor()
{
  if (seq_editor_->isHidden())
  {
    seq_editor_->show();
    matrix_editor_->hide();
    seq_editor_->GetTimelineEditor()->GetView().setFocus();
  }
  else
  {
    matrix_editor_->show();
    seq_editor_->hide();
    matrix_editor_->GetView().setFocus();
  }

  UpdateEditor();
}

void MainWindow::onTimeFormatToggled(bool checked)
{
  Time::Format format = Time::Format::kInvalid;

  if (checked)
  {
    QAction* action = qobject_cast<QAction*>(sender());
    if (action)
      format = static_cast<Time::Format>(action->data().toInt());
  }

  if (format == Time::Format::kInvalid)
    RefreshSettings();
  else
    SetTimeFormat(format);
}

void MainWindow::onResetTimelineScale()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteTimelineScale(1.0, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Reset Zoom")));
}

void MainWindow::onToggleLog()
{
  UpdateLogVisible();
  SetLogVisible(!log_visible_);
}

void MainWindow::SetTimeFormat(Time::Format format)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteTimeFormat(format, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, GetTimeFormatName(format, TextFormat::kTranslated)));
}

void MainWindow::Refresh()
{
  if (dirty_.test(static_cast<size_t>(ObjectType::kRuntime)))
    RefreshRuntime(/*save_defaults*/ true);

  if (dirty_.test(static_cast<size_t>(ObjectType::kSettings)))
    RefreshSettings(/*save_defaults*/ true);

  if (dirty_.test(static_cast<size_t>(ObjectType::kAudio)))
    RefreshAudio();

  dirty_.reset();
}

void MainWindow::RefreshRuntime(bool save_defaults /*= false*/)
{
  QString name;
  bool edited = false;

  std::shared_ptr<const RuntimeObject> runtime = FLOWDB.FindRuntime();
  if (runtime)
  {
    if (!runtime->GetSave().isEmpty())
      name = QFileInfo(runtime->GetSave()).completeBaseName();

    edited = runtime->GetEdited();

    if (runtime->GetUndo().has_value())
    {
      undo_action_->setText(tr("&Undo") + QLatin1Char(' ') + runtime->GetUndo().value());
      undo_action_->setEnabled(true);
    }
    else
    {
      undo_action_->setText(tr("&Undo"));
      undo_action_->setEnabled(false);
    }

    if (runtime->GetRedo().has_value())
    {
      redo_action_->setText(tr("&Redo") + QLatin1Char(' ') + runtime->GetRedo().value());
      redo_action_->setEnabled(true);
    }
    else
    {
      redo_action_->setText(tr("&Redo"));
      redo_action_->setEnabled(false);
    }

    if (save_defaults)
    {
      QSettings defaults;
      runtime->ToDefaults(defaults);
    }
  }

  if (name.isEmpty())
    name = tr("Untitled");

  if (edited)
    name += QLatin1Char('*');

  setWindowTitle(QStringLiteral("%1 %2 - %3").arg(QLatin1String(VER_PRODUCTNAME_STR)).arg(QLatin1String(VER_PRODUCTVERSION_STR)).arg(name));
}

void MainWindow::RefreshSettings(bool save_defaults /*= false*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();

  for (int format = 0; format < static_cast<int>(Time::Format::kCount); ++format)
  {
    bool b = time_format_actions_[format]->blockSignals(true);
    time_format_actions_[format]->setChecked(settings && settings->GetTimeFormat() == static_cast<Time::Format>(format));
    time_format_actions_[format]->blockSignals(b);
  }

  if (save_defaults && settings)
  {
    QSettings defaults;
    settings->ToDefaults(defaults);
  }
}

void MainWindow::RefreshAudio()
{
  std::shared_ptr<const AudioObject> audio = FLOWDB.FindAudio();
  bool enabled = (audio && !audio->GetFileData().isEmpty());

  if (export_audio_action_)
    export_audio_action_->setEnabled(enabled);

  if (remove_audio_action_)
    remove_audio_action_->setEnabled(enabled);
}

void MainWindow::DatabaseCallback_Changed(const ObjectKeyList& keys)
{
  SetObjectDirtyFlags(keys, dirty_);

  if (isVisible())
    Refresh();
}

void MainWindow::HandleHotKey(int index)
{
  if (index < 0)
    return;

  std::shared_ptr<const SequenceObject> seq = FLOWDB.FindSelectedSequence();
  if (!seq)
    return;

  std::shared_ptr<const EngineObject> engine = FLOWDB.FindEngine();
  if (!engine)
    return;

  const ObjectKeyList::Values& tracks = seq->GetTracks().values();
  if (static_cast<size_t>(index) >= tracks.size())
    return;

  std::shared_ptr<const TrackObject> track = FLOWDB.FindTrack(tracks[static_cast<size_t>(index)].GetId());
  if (!track)
    return;

  Time global_time = engine->GetPlayhead();
  std::optional<TrackObject::FindResult> result = track->FindEventContaining(global_time);
  if (!result.has_value())
    return;

  const TrackObject::Event* track_event = track->GetEvent(result.value().t);
  if (!track_event)
    return;

  std::shared_ptr<const EventObject> event = FLOWDB.FindEvent(track_event->id);
  if (!event)
    return;

  Keyframe keyframe;
  keyframe.SetType(ValueType::kTrigger);
  keyframe.SetOsc(QLatin1String("/fire"));

  Time event_time = result.value().t;
  Time keyframe_time = global_time - event_time;
  EventObject::AnimationList anims = event->GetAnimations();
  for (EventObject::AnimationList::iterator i = anims.begin(); i != anims.end(); ++i)
  {
    Animation& anim = *i;
    anim.InsertKeyframe(keyframe_time, keyframe);
  }

  Time::Format format = Time::Format::kDefault;
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (settings)
    format = settings->GetTimeFormat();

  Cmd cmd(event->GetKey());
  EventObject::WriteAnimations(anims, cmd.json());
  FLOWDB.Submit(CmdGroup(cmd, tr("Tap [%1] @ %2").arg(index + 1).arg(global_time.ToString(format))));
}

void MainWindow::LoadDefaults()
{
  if (loaded_defaults_)
    return;

  QSettings settings;

  settings.beginGroup(QLatin1String("UI"));
  SetLogVisible(settings.value(QLatin1String("ShowLog")).toBool());
  settings.endGroup();

  loaded_defaults_ = true;
}

void MainWindow::SaveDefaults()
{
  if (!loaded_defaults_)
    return;

  QSettings settings;

  settings.beginGroup(QLatin1String("UI"));
  settings.setValue(QLatin1String("ShowLog"), log_visible_);
  settings.endGroup();

  UpdateLogVisible();
}

void MainWindow::UpdateEditor()
{
  editor_action_->setText(seq_editor_->isHidden() ? tr("Switch to Sequence View") : tr("Switch to Matrix View"));
}

void MainWindow::SetLogVisible(bool b)
{
  QList<int> sizes = splitter_->sizes();
  if (sizes.size() < 2)
    return;

  if (b)
  {
    QWidget* w = splitter_->widget(1);
    if (!w)
      return;

    int grow = w->sizeHint().height() - sizes[1];
    if (grow < 1)
      return;

    sizes[0] -= grow;
    if (sizes[0] < 0)
      return;

    sizes[1] += grow;
  }
  else
  {
    sizes[0] += sizes[1];
    sizes[1] = 0;
  }

  splitter_->setSizes(sizes);
  onSplitterMoved();
}

void MainWindow::UpdateLogVisible()
{
  QList<int> sizes = splitter_->sizes();
  log_visible_ = (sizes.size() > 1 && sizes[1] > 0);
  toggle_log_action_->setText(log_visible_ ? tr("Hide Log") : tr("Show Log"));
}

void MainWindow::onSplitterMoved()
{
  bool was_log_visible = log_visible_;

  UpdateLogVisible();

  if (log_visible_ != was_log_visible)
    SaveDefaults();
}

void MainWindow::onAbout()
{
  AboutDialog* about = new AboutDialog(this);
  about->show();
}

void MainWindow::showEvent(QShowEvent* /*event*/)
{
  updateGeometry();
  UpdateLogVisible();
  LoadDefaults();
  Refresh();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
  const QMimeData* q = event->mimeData();
  event->setAccepted(q && q->hasUrls());
}

void MainWindow::dragMoveEvent(QDragMoveEvent* event)
{
  const QMimeData* q = event->mimeData();
  event->setAccepted(q && q->hasUrls());
}

void MainWindow::dropEvent(QDropEvent* event)
{
  const QMimeData* q = event->mimeData();
  if (q && q->hasUrls())
  {
    dropped_files_ = q->urls();
    dropped_files_mods_ = event->modifiers();
    QTimer::singleShot(1, this, &MainWindow::onFilesDropped);
  }
}

void MainWindow::onFilesDropped()
{
  for (QList<QUrl>::const_iterator i = dropped_files_.begin(); i != dropped_files_.end(); ++i)
  {
    QString path = i->toLocalFile();
    QFileInfo fi(path);
    if (!fi.exists())
      continue;

    if (fi.suffix() == QLatin1String("flow"))
      Open(path, dropped_files_mods_.testFlag(Qt::ShiftModifier));
    else
      ImportAudio(path, this);

    break;
  }

  dropped_files_.clear();
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
  bool shift = event->modifiers().testFlag(Qt::ShiftModifier);

  switch (event->key())
  {
    case Qt::Key_Left:
    {
      PlaybackStep(/*forward*/ false, /*single_frame*/ !shift);
    }
    break;

    case Qt::Key_Up:
    {
      if (shift)
        PlaybackSeekStart();
      else
        PlaybackSeekPrev();
    }
    break;

    case Qt::Key_Right:
    {
      PlaybackStep(/*forward*/ true, /*single_frame*/ !shift);
    }
    break;

    case Qt::Key_Down:
    {
      if (shift)
        PlaybackSeekEnd();
      else
        PlaybackSeekNext();
    }
    break;

    case Qt::Key_Home:
    case Qt::Key_PageUp: PlaybackSeekStart(); break;

    case Qt::Key_End:
    case Qt::Key_PageDown: PlaybackSeekEnd(); break;

    case Qt::Key_Space: PlaybackTogglePause(); break;

    case Qt::Key_1:
    case Qt::Key_2:
    case Qt::Key_3:
    case Qt::Key_4:
    case Qt::Key_5:
    case Qt::Key_6:
    case Qt::Key_7:
    case Qt::Key_8:
    case Qt::Key_9: HandleHotKey(event->key() - Qt::Key_1); break;
  }

  QKeySequence seq(event->modifiers() | event->key());
  if (seq == QKeySequence::Undo)
    onEditUndo();
  else if (seq == QKeySequence::Redo)
    onEditRedo();
  else if (seq == QKeySequence::New)
    onFileNew();
  else if (seq == QKeySequence::Open)
    onFileOpen();
  else if (seq == QKeySequence::Save)
    onFileSave();
  else if (seq == QKeySequence::SaveAs)
    onFileSaveAs();
  else if (seq == QKeySequence::Quit)
    onFileExit();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
  event->setAccepted(CanDiscardEdits());
}
}  // namespace flow
