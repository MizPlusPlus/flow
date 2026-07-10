#pragma once
#include "etc_qt_widgets.h"

namespace flow
{
class PreferencesView : public QWidget
{
  Q_OBJECT

public:
  PreferencesView(QWidget* parent = nullptr);
  ~PreferencesView() override;

private Q_SLOTS:
  void onSnapDefaultClicked(bool checked);
  void onFPSDefaultClicked(bool checked);
  void onTcpKeepAliveToggled(bool checked);
  void onAudioDeviceChanged(int index);
  void onAllDefaultClicked(bool checked);

private:
  QLineEdit* snap_ = nullptr;
  QLineEdit* fps_ = nullptr;
  QTextEdit* udp_endpoints_ = nullptr;
  QTextEdit* tcp_endpoints_ = nullptr;
  QCheckBox* tcp_keep_alive_ = nullptr;
  QLabel* tcp_keep_alive_osc_label_ = nullptr;
  QLineEdit* tcp_keep_alive_osc_ = nullptr;
  QLabel* tcp_keep_alive_secs_label_ = nullptr;
  QSpinBox* tcp_keep_alive_secs_ = nullptr;
  QComboBox* audio_device_ = nullptr;

  void Refresh();
  void SetFPS(float fps);
};
}  // namespace flow
