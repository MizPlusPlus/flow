#include "flow_ui_audio_import_dialog.h"
#include "flow_ui_busy_indicator.h"
#include "flow_audio_object.h"
#include "flow_utils.h"

#include "flow_leak_detector.h"

namespace flow
{
QWidget* MakeClipWidget(QWidget* parent)
{
  QWidget* w = new QWidget(parent);
  w->setStyleSheet(QLatin1String("QWidget {background-color: #7f000000;}"));
  w->setAutoFillBackground(true);
  return w;
}

QWidget* MakeContentWidget(QWidget* parent)
{
  QWidget* w = new QWidget(parent);
  w->setStyleSheet(QLatin1String("QWidget {background-color: transparent;}"));
  w->setAutoFillBackground(false);
  return w;
}

AudioClipWidget::AudioClipWidget(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  splitter_ = new QSplitter(this);
  splitter_->addWidget(MakeClipWidget(splitter_));
  splitter_->addWidget(MakeContentWidget(splitter_));
  splitter_->addWidget(MakeClipWidget(splitter_));
  splitter_->setSizes({0, splitter_->width(), 0});
  splitter_->setStyleSheet(QLatin1String("QSplitter {background-color: transparent;}\nQSplitter::handle {background-color: #ffffff;}"));
  connect(splitter_, &QSplitter::splitterMoved, this, &AudioClipWidget::onSplitterMoved);

  connect(&imager_, &AudioImager::finished, this, &AudioClipWidget::onImagerFinished);
}

AudioClip AudioClipWidget::GetClip() const
{
  AudioClip clip;

  int w = splitter_->width();
  if (w > 0)
  {
    QList<int> sizes = splitter_->sizes();
    if (sizes.size() > 2)
    {
      clip.start_seconds = (sizes[0] / static_cast<double>(w)) * seconds_;
      clip.end_seconds = (sizes[2] / static_cast<double>(w)) * seconds_;
    }
  }

  return clip;
}

void AudioClipWidget::SetClip(AudioClip clip)
{
  int total = splitter_->width();
  int left = qBound(0, qRound(clip.start_seconds / seconds_ * total), total);
  int right = qBound(0, qRound(clip.end_seconds / seconds_ * total), total - left);
  splitter_->setSizes({left, qMax(0, total - left - right), right});
}

void AudioClipWidget::onImagerFinished(const QImage& image, const QAudioFormat& format, double seconds)
{
  image_ = image;
  image_.detach();
  format_ = format;
  seconds_ = seconds;
  update();
  emit ready();
}

void AudioClipWidget::onSplitterMoved(int /*pos*/, int /*index*/)
{
  emit clipChanged();
}

void AudioClipWidget::resizeEvent(QResizeEvent* /*event*/)
{
  splitter_->setGeometry(rect());

  AudioImager::Options options;
  options.size = size();
  options.devicePixelRatio = devicePixelRatioF();
  imager_.Generate(file_data_, AudioClip(), /*ltc_channel*/ -1, options);
}

void AudioClipWidget::paintEvent(QPaintEvent* /*event*/)
{
  QPainter painter(this);

  if (image_.isNull())
  {
    painter.fillRect(rect(), Qt::black);
    return;
  }

  painter.setRenderHint(QPainter::SmoothPixmapTransform);
  painter.drawImage(rect(), image_);
}

AudioImportDialog::AudioImportDialog(QWidget* parent /*= nullptr*/)
  : QDialog(parent)
{
  QGridLayout* grid = new QGridLayout(this);

  int row = 0;

  clip_ = new AudioClipWidget(this);
  connect(clip_, &AudioClipWidget::ready, this, &AudioImportDialog::onClipReady);
  connect(clip_, &AudioClipWidget::clipChanged, this, &AudioImportDialog::onClipChanged);
  grid->addWidget(clip_, row, 0, 1, 4);
  ++row;

  QHBoxLayout* input = new QHBoxLayout();
  grid->addLayout(input, row, 0);
  input->addStretch(std::numeric_limits<int>::max());
  input->addWidget(new QLabel(tr("Start"), this));
  start_ = new QLineEdit(this);
  connect(start_, &QLineEdit::editingFinished, this, &AudioImportDialog::onEditingFinished);
  input->addWidget(start_);
  input->addStretch(std::numeric_limits<int>::max());

  QHBoxLayout* row_layout = new QHBoxLayout();
  grid->addLayout(row_layout, row, 1);
  row_layout->addStretch(std::numeric_limits<int>::max());
  row_layout->addWidget(new QLabel(tr("Clip"), this));
  mid_ = new QLineEdit(this);
  mid_->setReadOnly(true);
  row_layout->addWidget(mid_);
  row_layout->addStretch(std::numeric_limits<int>::max());

  row_layout = new QHBoxLayout();
  grid->addLayout(row_layout, row, 2);
  row_layout->addStretch(std::numeric_limits<int>::max());
  row_layout->addWidget(new QLabel(tr("End"), this));
  end_ = new QLineEdit(this);
  connect(end_, &QLineEdit::editingFinished, this, &AudioImportDialog::onEditingFinished);
  row_layout->addWidget(end_);
  row_layout->addStretch(std::numeric_limits<int>::max());

  row_layout = new QHBoxLayout();
  grid->addLayout(row_layout, row, 3);
  row_layout->addStretch(std::numeric_limits<int>::max());
  row_layout->addWidget(new QLabel(tr("LTC Channel"), this));
  ltc_channel_ = new QComboBox(this);
  row_layout->addWidget(ltc_channel_);
  row_layout->addStretch(std::numeric_limits<int>::max());
  ++row;

  row_layout = new QHBoxLayout();
  grid->addLayout(row_layout, row, 0, 1, 4);
  QPushButton* button = new QPushButton(tr("Cancel"), this);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &AudioImportDialog::reject);
  row_layout->addWidget(button);
  button = new QPushButton(tr("Import"), this);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &AudioImportDialog::onImportClicked);
  row_layout->addWidget(button);

  busy_ = new BusyOverlay(this);

  connect(&ltc_reader_, &AudioLTCReader::finished, this, &AudioImportDialog::onLTCReaderFinished);
}

void AudioImportDialog::Load(const QByteArray& file_data)
{
  clip_->Load(file_data);
  busy_->show();
}

AudioClip AudioImportDialog::GetClip() const
{
  return clip_->GetClip();
}

int AudioImportDialog::GetLTCChannel() const
{
  return ltc_channel_->currentData().toInt();
}

void AudioImportDialog::RefreshClip()
{
  AudioClip clip = clip_->GetClip();
  double mid_seconds = qMax(0.0, clip_->GetSeconds() - clip.start_seconds - clip.end_seconds);
  start_->setText(Time::ForSeconds(clip.start_seconds).ToString(Time::Format::kTime));
  mid_->setText(Time::ForSeconds(mid_seconds).ToString(Time::Format::kTime));
  end_->setText(Time::ForSeconds(clip.end_seconds).ToString(Time::Format::kTime));
}

void AudioImportDialog::onClipReady()
{
  if (!clip_->GetFormat().isValid())
  {
    QMessageBox::critical(this, QString(), qApp->tr("Unrecognized audio format"));
    reject();
    return;
  }

  busy_->hide();

  ltc_channel_->clear();
  ltc_channel_->addItem(tr("None"), -1);
  int channels = clip_->GetFormat().channelCount();
  for (int i = 0; i < channels; ++i)
    ltc_channel_->addItem(QString::number(i + 1), i);

  RefreshClip();
}

void AudioImportDialog::onClipChanged()
{
  RefreshClip();
}

void AudioImportDialog::onEditingFinished()
{
  AudioClip clip;
  clip.start_seconds = Time::StringToTime(start_->text()).GetSeconds();
  clip.end_seconds = Time::StringToTime(end_->text()).GetSeconds();
  clip_->SetClip(clip);
}

void AudioImportDialog::onImportClicked(bool /*checked*/)
{
  int ltc_channel = GetLTCChannel();
  if (ltc_channel >= 0)
  {
    ltc_reader_.Read(GetFileData(), GetClip(), ltc_channel, GetFormat());
    busy_->show();
  }
  else
    accept();
}

void AudioImportDialog::onLTCReaderFinished(const TimeList& ltc)
{
  ltc_ = ltc;
  accept();
}

void AudioImportDialog::resizeEvent(QResizeEvent* /*event*/)
{
  busy_->setGeometry(rect());
}
}  // namespace flow
