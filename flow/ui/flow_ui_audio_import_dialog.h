#pragma once
#include "flow_audio.h"
#include "etc_qt_widgets.h"

namespace flow
{
class BusyOverlay;

class AudioClipWidget : public QWidget
{
  Q_OBJECT

public:
  AudioClipWidget(QWidget* parent = nullptr);

  void Load(const QByteArray& file_data) { file_data_ = file_data; }
  const QByteArray& GetFileData() const { return file_data_; }
  AudioClip GetClip() const;
  double GetSeconds() const { return seconds_; }
  const QAudioFormat& GetFormat() const { return format_; }
  void SetClip(AudioClip clip);
  QSize sizeHint() const override { return QSize(600, 60); }

Q_SIGNALS:
  void ready();
  void clipChanged();

private Q_SLOTS:
  void onImagerFinished(const QImage& image, const QAudioFormat& format, double seconds);
  void onSplitterMoved(int pos, int index);

protected:
  void resizeEvent(QResizeEvent* event) override;
  void paintEvent(QPaintEvent* event) override;

private:
  QByteArray file_data_;
  QSplitter* splitter_ = nullptr;
  AudioImager imager_;
  QImage image_;
  double seconds_ = 0;
  QAudioFormat format_;
};

class AudioImportDialog : public QDialog
{
  Q_OBJECT

public:
  AudioImportDialog(QWidget* parent = nullptr);

  void Load(const QByteArray& file_data);
  const QByteArray& GetFileData() const { return clip_->GetFileData(); }
  const QAudioFormat& GetFormat() const { return clip_->GetFormat(); }
  double GetSeconds() const { return clip_->GetSeconds(); }
  AudioClip GetClip() const;
  int GetLTCChannel() const;
  const TimeList& GetLTC() const { return ltc_; }

private Q_SLOTS:
  void onClipReady();
  void onClipChanged();
  void onEditingFinished();
  void onImportClicked(bool checked);
  void onLTCReaderFinished(const TimeList& ltc);

protected:
  void resizeEvent(QResizeEvent* event) override;

private:
  BusyOverlay* busy_ = nullptr;
  AudioClipWidget* clip_ = nullptr;
  QLineEdit* start_ = nullptr;
  QLineEdit* mid_ = nullptr;
  QLineEdit* end_ = nullptr;
  QComboBox* ltc_channel_ = nullptr;
  AudioLTCReader ltc_reader_;
  TimeList ltc_;

  void RefreshClip();
};
}  // namespace flow
