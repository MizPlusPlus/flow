#include "flow_ui_preferences_view.h"
#include "flow_ui_title.h"
#include "flow_lib.h"
#include "flow_database.h"
#include "flow_settings_object.h"
#include "etc_qt_multimedia.h"

#include "flow_leak_detector.h"

namespace flow
{
PreferencesView::PreferencesView(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  setWindowTitle(tr("Preferences"));

  QVBoxLayout* main_layout = new QVBoxLayout(this);
  main_layout->setSpacing(0);
  main_layout->setContentsMargins(4, 4, 4, 4);

  QScrollArea* scroll = new QScrollArea(this);
  main_layout->addWidget(scroll);

  QWidget* base = new QWidget(scroll);
  scroll->setWidget(base);
  scroll->setWidgetResizable(true);

  QGridLayout* grid = new QGridLayout(base);
  grid->setContentsMargins(0, 0, 0, 0);
  grid->setSpacing(8);
  grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
  int row = 0;

  Title* title = new Title(tr("Snap Time"), base);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  snap_ = new QLineEdit(base);
  snap_->setMaximumWidth(60);
  snap_->setAlignment(Qt::AlignCenter);
  grid->addWidget(snap_, row, 0);
  QPushButton* button = new QPushButton(tr("Reset to Default"), base);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &PreferencesView::onSnapDefaultClicked);
  grid->addWidget(button, row, 1, 1, 2);
  ++row;

  title = new Title(tr("Output FPS"), base);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  fps_ = new QLineEdit(base);
  fps_->setValidator(new QDoubleValidator(0.01, 999.99, /*decimals*/ 2, fps_));
  fps_->setMaximumWidth(60);
  fps_->setAlignment(Qt::AlignCenter);
  grid->addWidget(fps_, row, 0);
  button = new QPushButton(tr("Reset to Default"), base);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &PreferencesView::onFPSDefaultClicked);
  grid->addWidget(button, row, 1, 1, 2);
  ++row;

  title = new Title(tr("UDP Endpoints"), base);
  title->setFixedHeight(title->sizeHint().height());
  title->setToolTip(tr("Ex:\n192.168.0.1:9000\n192.168.0.2:9001"));
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  udp_endpoints_ = new QTextEdit(base);
  udp_endpoints_->setAcceptRichText(false);
  udp_endpoints_->setLineWrapMode(QTextEdit::NoWrap);
  udp_endpoints_->setToolTip(title->toolTip());
  grid->addWidget(udp_endpoints_, row, 0, 1, 3);
  ++row;

  title = new Title(tr("TCP Endpoints"), base);
  title->setFixedHeight(title->sizeHint().height());
  title->setToolTip(tr("Ex:\n192.168.0.1:9000\n192.168.0.2:9001"));
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  tcp_endpoints_ = new QTextEdit(base);
  tcp_endpoints_->setAcceptRichText(false);
  tcp_endpoints_->setLineWrapMode(QTextEdit::NoWrap);
  tcp_endpoints_->setToolTip(title->toolTip());
  grid->addWidget(tcp_endpoints_, row, 0, 1, 2);
  ++row;

  title = new Title(tr("TCP Keep Alive"), base);
  title->setFixedHeight(title->sizeHint().height());
  title->setToolTip(tr("Periodically send an OSC message to all TCP endpoints"));
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  QLabel* label = new QLabel(tr("Enabled"), base);
  label->setToolTip(title->toolTip());
  grid->addWidget(label, row, 0);
  tcp_keep_alive_ = new QCheckBox(base);
  tcp_keep_alive_->setToolTip(label->toolTip());
  connect(tcp_keep_alive_, &QCheckBox::toggled, this, &PreferencesView::onTcpKeepAliveToggled);
  grid->addWidget(tcp_keep_alive_, row, 1);
  ++row;

  tcp_keep_alive_osc_label_ = new QLabel(tr("OSC"), base);
  tcp_keep_alive_osc_label_->setToolTip(tr("OSC keep alive message"));
  grid->addWidget(tcp_keep_alive_osc_label_, row, 0);
  tcp_keep_alive_osc_ = new QLineEdit(base);
  tcp_keep_alive_osc_->setToolTip(tcp_keep_alive_osc_label_->toolTip());
  grid->addWidget(tcp_keep_alive_osc_, row, 1);
  ++row;

  tcp_keep_alive_secs_label_ = new QLabel(tr("Frequency (secs)"), base);
  tcp_keep_alive_secs_label_->setToolTip(tr("How often to send the OSC keep alive message"));
  grid->addWidget(tcp_keep_alive_secs_label_, row, 0);
  tcp_keep_alive_secs_ = new QSpinBox(base);
  tcp_keep_alive_secs_->setToolTip(tcp_keep_alive_secs_label_->toolTip());
  tcp_keep_alive_secs_->setRange(1, std::numeric_limits<int32_t>::max());
  grid->addWidget(tcp_keep_alive_secs_, row, 1);
  ++row;

  title = new Title(tr("Audio Device"), base);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  audio_device_ = new QComboBox(base);
  grid->addWidget(audio_device_, row, 0, 1, 3);
  ++row;

  title = new Title(tr("Reset"), base);
  title->setFixedHeight(title->sizeHint().height());
  grid->addWidget(title, row, 0, 1, 3);
  ++row;

  button = new QPushButton(tr("Reset ALL to Default"), base);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &PreferencesView::onAllDefaultClicked);
  grid->addWidget(button, row, 0, 1, 3);
  ++row;

  Refresh();

  connect(audio_device_, qOverload<int>(&QComboBox::currentIndexChanged), this, &PreferencesView::onAudioDeviceChanged);

  int m = 16;
  resize(sizeHint().grownBy(QMargins(m, m, m, m)));
}

PreferencesView::~PreferencesView()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteSnap(Time::StringToTime(snap_->text()), cmd.json());
  SettingsObject::WriteFPS(fps_->text().toFloat(), cmd.json());
  SettingsObject::WriteUdpEndpoints(EndpointsFromString(udp_endpoints_->toPlainText()), cmd.json());
  SettingsObject::WriteTcpEndpoints(EndpointsFromString(tcp_endpoints_->toPlainText()), cmd.json());
  SettingsObject::WriteTcpKeepAlive(tcp_keep_alive_->isChecked(), cmd.json());
  SettingsObject::WriteTcpKeepAliveOsc(tcp_keep_alive_osc_->text(), cmd.json());
  SettingsObject::WriteTcpKeepAliveSeconds(tcp_keep_alive_secs_->value(), cmd.json());
  FLOWDB.Submit(cmd);
}

void PreferencesView::Refresh()
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  snap_->setText(settings->GetSnap().ToString(settings->GetTimeFormat()));
  SetFPS(settings->GetFPS());
  udp_endpoints_->setPlainText(EndpointsToString(settings->GetUdpEndpoints()));
  tcp_endpoints_->setPlainText(EndpointsToString(settings->GetTcpEndpoints()));

  bool b = tcp_keep_alive_->blockSignals(true);
  tcp_keep_alive_->setChecked(settings->GetTcpKeepAlive());
  tcp_keep_alive_->blockSignals(b);
  tcp_keep_alive_osc_label_->setEnabled(tcp_keep_alive_->isChecked());
  tcp_keep_alive_osc_->setText(settings->GetTcpKeepAliveOsc());
  tcp_keep_alive_osc_->setEnabled(tcp_keep_alive_->isChecked());
  tcp_keep_alive_secs_label_->setEnabled(tcp_keep_alive_->isChecked());
  tcp_keep_alive_secs_->setValue(settings->GetTcpKeepAliveSeconds());
  tcp_keep_alive_secs_->setEnabled(tcp_keep_alive_->isChecked());

  audio_device_->clear();
  audio_device_->addItem(tr("Default"));

  int selected_index = -1;
  QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
  for (QList<QAudioDevice>::const_iterator i = devices.begin(); i != devices.end(); ++i)
  {
    QString id = QString::fromUtf8(i->id());
    if (selected_index < 0 && !settings->GetAudioDevice().isEmpty() && id == settings->GetAudioDevice())
      selected_index = audio_device_->count();

    audio_device_->addItem(i->description(), id);
  }

  if (selected_index >= 0)
    audio_device_->setCurrentIndex(selected_index);
}

void PreferencesView::SetFPS(float fps)
{
  if ((qRound(fps * 100) % 100) == 0)
    fps_->setText(QString::number(static_cast<int>(fps)));
  else
    fps_->setText(QString::number(fps, 'f', 2));
}

void PreferencesView::onSnapDefaultClicked(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  SettingsObject defaults;
  snap_->setText(defaults.GetSnap().ToString(settings->GetTimeFormat()));
}

void PreferencesView::onFPSDefaultClicked(bool /*checked*/)
{
  SettingsObject defaults;
  SetFPS(defaults.GetFPS());
}

void PreferencesView::onAllDefaultClicked(bool /*checked*/)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  SettingsObject defaults;
  defaults.SetId(settings->GetId());
  FLOWDB.Submit(CmdGroup(Cmd(defaults), tr("Reset ALL Settings to Default")), /*flush*/ true);
  Refresh();
}

void PreferencesView::onTcpKeepAliveToggled(bool checked)
{
  tcp_keep_alive_osc_label_->setEnabled(checked);
  tcp_keep_alive_osc_->setEnabled(checked);
  tcp_keep_alive_secs_label_->setEnabled(checked);
  tcp_keep_alive_secs_->setEnabled(checked);
}

void PreferencesView::onAudioDeviceChanged(int index)
{
  std::shared_ptr<const SettingsObject> settings = FLOWDB.FindSettings();
  if (!settings)
    return;

  Cmd cmd(settings->GetKey());
  SettingsObject::WriteAudioDevice(audio_device_->itemData(index).toString(), cmd.json());
  FLOWDB.Submit(cmd);
}
}  // namespace flow
