#include "flow_audio.h"
#include "flow_lib.h"
#include "flow_log.h"
#include "flow_assert.h"
#include "flow_utils.h"
#include "etc_compiler.h"
#include "ltc.h"

#include <optional>

#include "flow_leak_detector.h"

#define LOG_AUTHOR QLatin1String("Audio")

namespace flow
{
AudioCache AudioDecoder::cache_;

QAudioDevice ChooseAudioDevice(const QString& name)
{
  QByteArray id = name.toUtf8();
  if (!id.isEmpty())
  {
    QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    for (QList<QAudioDevice>::const_iterator i = devices.begin(); i != devices.end(); ++i)
    {
      if (i->id() == id)
        return *i;
    }
  }

  return QMediaDevices::defaultAudioOutput();
}

void AudioCache::Find(QAudioFormat& format, const QByteArray& file_data, QByteArray& decoded) const
{
  decoded.clear();

  if (file_data.isEmpty())
    return;

  QMutexLocker locker(const_cast<QMutex*>(&mutex_));
  size_t i = Find(format, file_data);
  if (i < cache_.size())
  {
    format = cache_[i].format;
    decoded = cache_[i].decoded;
    decoded.detach();
  }
}

size_t AudioCache::Find(const QAudioFormat& format, const QByteArray& file_data) const
{
  for (size_t i = 0; i < cache_.size(); ++i)
  {
    const CacheItem& item = cache_[i];
    if (format.isValid())
    {
      if (item.format == format && item.file_data == file_data)
        return i;
    }
    else if (item.format_from_audio && item.file_data == file_data)
      return i;
  }

  return cache_.size();
}

void AudioCache::Add(const QAudioFormat& format, bool format_from_audio, const QByteArray& file_data, const QByteArray& decoded)
{
  if (file_data.isEmpty())
    return;

  QMutexLocker locker(const_cast<QMutex*>(&mutex_));
  size_t i = Find(format, file_data);
  if (i < cache_.size())
  {
    cache_[i].format_from_audio = format_from_audio;
    cache_[i].decoded = decoded;
    cache_[i].decoded.detach();
  }
  else
  {
    CacheItem item;
    item.format = format;
    item.format_from_audio = format_from_audio;
    item.file_data = file_data;
    item.decoded = decoded;

    CacheItem& inserted = cache_.emplace_back(item);
    inserted.file_data.detach();
    inserted.decoded.detach();
  }
}

AudioDecoder::AudioDecoder(QObject* parent /*= nullptr*/)
  : QObject(parent)
{
  connect(&decoder_, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error), this, &AudioDecoder::onError);
  connect(&decoder_, &QAudioDecoder::bufferReady, this, &AudioDecoder::onBufferReady);
  connect(&decoder_, &QAudioDecoder::finished, this, &AudioDecoder::onFinished);
}

void AudioDecoder::Decode(const QByteArray& file_data, const AudioClip& clip, const QAudioFormat& format /*= QAudioFormat()*/)
{
  decoder_.stop();
  output_buffer_.close();
  input_buffer_.close();
  file_data_ = file_data;
  file_data_.detach();
  clip_ = clip;
  format_ = format;
  format_from_audio_ = !format_.isValid();
  decoded_.clear();

  // check cache
  cache_.Find(format_, file_data_, decoded_);
  if (!decoded_.isEmpty())
  {
    ApplyClip();
    emit finished();
    return;
  }

  input_buffer_.setBuffer(&file_data_);
  if (!input_buffer_.open(QFile::ReadOnly))
  {
    FLOWLOG.AddCritical(LOG_AUTHOR, QLatin1String("AudioDecoder failed to open input buffer"));
    emit finished();
    return;
  }

  output_buffer_.setBuffer(&decoded_);
  if (!output_buffer_.open(QBuffer::WriteOnly))
  {
    input_buffer_.close();
    FLOWLOG.AddCritical(LOG_AUTHOR, QLatin1String("AudioDecoder failed to open output buffer"));
    emit finished();
    return;
  }

  decoder_.setAudioFormat(format_);
  format_ = QAudioFormat();  // clear and set from actual decoded audio
  decoder_.setSourceDevice(&input_buffer_);
  running_ = true;
  decoder_.start();
}

double AudioDecoder::GetSeconds(const QByteArray& decoded, const QAudioFormat& format)
{
  qint32 frames = format.framesForBytes(static_cast<qint32>(decoded.size()));
  return format.durationForFrames(frames) / 1000000.0;
}

void AudioDecoder::ApplyClip()
{
  int start_frames = qMax(0, format_.framesForDuration(qRound64(clip_.start_seconds * 1000000.0)));
  int end_frames = qMax(0, format_.framesForDuration(qRound64(clip_.end_seconds * 1000000.0)));

  int bytes_per_frame = format_.bytesPerFrame();
  int start_bytes = bytes_per_frame * start_frames;
  int end_bytes = bytes_per_frame * end_frames;
  int total_bytes = start_bytes + end_bytes;
  if (total_bytes < 1)
    return;  // no clipping

  if (total_bytes >= decoded_.size())
  {
    decoded_.clear();  // fully clipped
    return;
  }

  decoded_ = decoded_.mid(start_bytes, decoded_.size() - total_bytes);
}

void AudioDecoder::onError(QAudioDecoder::Error error)
{
  QString str;
  QDebug(&str).nospace() << error;
  FLOWLOG.AddInfo(LOG_AUTHOR, QLatin1String("AudioDecoder error: ") + str);
  onFinished();
}

void AudioDecoder::onBufferReady()
{
  QAudioBuffer audio = decoder_.read();
  qint64 length = audio.byteCount();
  if (length < 1)
    return;

  if (!format_.isValid())
    format_ = audio.format();

  if (output_buffer_.write(audio.constData<char>(), length) == length)
    return;

  FLOWLOG.AddCritical(LOG_AUTHOR, QLatin1String("AudioDecoder read failed"));
  onFinished();
}

void AudioDecoder::onFinished()
{
  if (!running_)
    return;

  output_buffer_.close();
  input_buffer_.close();
  running_ = false;
  cache_.Add(format_, format_from_audio_, file_data_, decoded_);
  ApplyClip();
  emit finished();
}

bool AudioDecoder::StripChannels(const QAudioFormat& format, const std::unordered_set<int>& channels, QByteArray& data)
{
  QAudioFormat::SampleFormat sample_type = format.sampleFormat();
  if (sample_type == QAudioFormat::Unknown)
    return false;

  int sample_bytes = format.bytesPerSample();
  if (sample_bytes < 1)
    return false;

  int frame_bytes = format.channelCount() * sample_bytes;
  if (frame_bytes < 1)
    return false;

  int frame_count = static_cast<int>(data.size()) / frame_bytes;
  if (frame_count < 1)
    return false;

  int new_channel_count = 0;
  for (int channel = 0; channel < format.channelCount(); ++channel)
  {
    if (channels.find(channel) == channels.end())
      new_channel_count++;
  }

  if (new_channel_count < 1 || new_channel_count == format.channelCount())
    return false;

  QByteArray new_data;
  new_data.resize(frame_count * new_channel_count * sample_bytes);
  char* new_bytes = new_data.data();

  int end = static_cast<int>(data.size()) - frame_bytes;
  for (int frame_offset = 0; frame_offset <= end; frame_offset += frame_bytes)
  {
    for (int channel = 0; channel < format.channelCount(); ++channel)
    {
      if (channels.find(channel) != channels.end())
        continue;  // stripped

      memcpy(new_bytes, &data.constData()[frame_offset + channel * sample_bytes], sample_bytes);
      new_bytes += sample_bytes;
    }
  }

  data.swap(new_data);
  return true;
}

AudioDevice::AudioDevice(QObject* parent /*= nullptr*/)
  : QIODevice(parent)
{
  setOpenMode(QIODevice::ReadOnly);
  buffer_.setBuffer(&data_);
}

bool AudioDevice::Load(const QByteArray& data)
{
  buffer_.close();
  data_ = data;
  data_.detach();

  if (!buffer_.open(QBuffer::ReadOnly))
  {
    FLOWLOG.AddCritical(LOG_AUTHOR, QLatin1String("AudioDevice failed to open buffer"));
    return false;
  }

  return true;
}

qint64 AudioDevice::readData(char* data, qint64 max_size)
{
  if (!data || max_size < 1)
    return 0;

  return buffer_.read(data, max_size);
}

qint64 AudioDevice::writeData(const char* data, qint64 max_size)
{
  Q_UNUSED(data);
  Q_UNUSED(max_size);
  return 0;
}

AudioOutput::AudioOutput(const QAudioDevice& info, const QAudioFormat& format, QIODevice& device, QObject* parent /*= nullptr*/)
  : QObject(parent)
  , info_(info)
  , format_(format)
  , device_(device)
{
}

void AudioOutput::Init()
{
  if (!output_)
    output_ = new QAudioSink(info_, format_);
}

void AudioOutput::play()
{
  Init();

  if (output_->state() == QAudio::SuspendedState)
    output_->resume();
  else if (output_->state() != QAudio::ActiveState)
    output_->start(&device_);
}

void AudioOutput::pause()
{
  Init();
  output_->suspend();
}

void AudioOutput::seek(double seconds)
{
  Init();

  int frame = output_->format().framesForDuration(qRound64(seconds * 1000000.0));
  device_.seek(frame * output_->format().bytesPerFrame());
  output_->reset();
}

void AudioOutput::stop()
{
  if (output_)
    output_->stop();
}

AudioPlayer::AudioPlayer(QObject* parent /*= nullptr*/)
  : QThread(parent)
{
  connect(this, &QThread::finished, this, &AudioPlayer::onThreadFinished, Qt::QueuedConnection);
  connect(this, &AudioPlayer::internalLoadFinished, this, &AudioPlayer::onInternalLoadFinished, Qt::QueuedConnection);
  connect(this, &AudioPlayer::internalStopOutputting, this, &AudioPlayer::onInternalStopOutputting, Qt::QueuedConnection);
}

AudioPlayer::~AudioPlayer()
{
  Stop();
  wait();
}

void AudioPlayer::Load(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const QString& device_name)
{
  if (state_ == State::kLoading || state_ == State::kOutputting)
  {
    pending_.data.file_data = file_data;
    pending_.data.clip = clip;
    pending_.data.ltc_channel = ltc_channel;
    pending_.data.device_name = device_name;
    pending_.active = true;

    if (state_ == State::kOutputting)
      emit internalStopOutputting();

    return;
  }

  // start image generation
  data_.file_data = file_data;
  data_.clip = clip;
  data_.ltc_channel = ltc_channel;
  data_.device_name = device_name;
  pending_ = Pending();
  state_ = State::kLoading;
  start();
}

void AudioPlayer::Stop()
{
  if (state_ == State::kOutputting)
  {
    state_ = State::kNone;
    emit internalStopOutputting();
  }
  else
    state_ = State::kNone;
}

void AudioPlayer::onDecoderFinished()
{
  exit();
}

void AudioPlayer::onThreadFinished()
{
  if (state_ != State::kNone && pending_.active)
  {
    state_ = State::kNone;
    Load(pending_.data.file_data, pending_.data.clip, pending_.data.ltc_channel, pending_.data.device_name);
  }
  else
    emit finished();
}

void AudioPlayer::onInternalLoadFinished()
{
  if (state_ == State::kNone)
  {
    emit internalStopOutputting();
    return;
  }

  state_ = State::kOutputting;

  if (pending_.active)
    emit internalStopOutputting();
  else
    emit loaded();
}

void AudioPlayer::onInternalStopOutputting()
{
  exit();
}

void AudioPlayer::run()
{
  QAudioDevice info = ChooseAudioDevice(data_.device_name);

  QAudioFormat format = info.preferredFormat();

  AudioDecoder decoder;
  connect(&decoder, &AudioDecoder::finished, this, &AudioPlayer::onDecoderFinished, Qt::DirectConnection);
  decoder.Decode(data_.file_data, data_.clip, format);

  exec();

  QByteArray data = decoder.GetDecoded();

  if (data_.ltc_channel >= 0 && data_.ltc_channel < format.channelCount())
  {
    QAudioFormat strippedFormat = format;
    strippedFormat.setChannelCount(format.channelCount() - 1);
    if (strippedFormat.channelCount() == 1)
      strippedFormat.setChannelConfig(QAudioFormat::ChannelConfigMono);

    if (info.isFormatSupported(strippedFormat) && AudioDecoder::StripChannels(format, {data_.ltc_channel}, data))
      format = strippedFormat;
  }

  AudioDevice device;
  if (!device.Load(data))
    return;

  AudioOutput output(info, format, device);
  connect(this, &AudioPlayer::play, &output, &AudioOutput::play, Qt::QueuedConnection);
  connect(this, &AudioPlayer::pause, &output, &AudioOutput::pause, Qt::QueuedConnection);
  connect(this, &AudioPlayer::seek, &output, &AudioOutput::seek, Qt::QueuedConnection);
  connect(this, &AudioPlayer::stop, &output, &AudioOutput::stop, Qt::QueuedConnection);

  emit internalLoadFinished();

  exec();
}

bool AudioImager::Options::operator==(const Options& other) const
{
  return (qFuzzyCompare(pixelsPerSecond, other.pixelsPerSecond) && size == other.size && qFuzzyCompare(devicePixelRatio, other.devicePixelRatio) && pen == other.pen && brush == other.brush);
}

AudioImager::AudioImager(QObject* parent /*= nullptr*/)
  : QThread(parent)
{
  connect(this, &QThread::finished, this, &AudioImager::onThreadFinished, Qt::QueuedConnection);
}

AudioImager::~AudioImager()
{
  wait();
}

void AudioImager::Generate(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const Options& options)
{
  bool matching_options = (data_.ltc_channel == ltc_channel && data_.options == options);
  bool matching_file_data = (data_.file_data == file_data && data_.clip == clip);
  bool matching_all = (matching_options && matching_file_data);

  if (running_)
  {
    if (matching_all)
      return;  // identical request already in progress

    // discard current request once it completes and then Generate again with the new options
    pending_.data.file_data = file_data;
    pending_.data.clip = clip;
    pending_.data.ltc_channel = ltc_channel;
    pending_.data.options = options;
    pending_.active = true;
    return;
  }
  else if (matching_all)
  {
    // have identical result already
    pending_.active = false;
    emit finished(image_, format_, seconds_);
    return;
  }

  // start image generation
  data_.file_data = file_data;
  data_.clip = clip;
  data_.ltc_channel = ltc_channel;
  data_.options = options;
  pending_ = Pending();
  image_ = QImage();
  if (!matching_file_data)
  {
    decoded_.clear();
    format_ = QAudioFormat();
    seconds_ = 0;
  }
  running_ = true;
  start();
}

void AudioImager::onDecoderFinished()
{
  exit();
}

void AudioImager::run()
{
  if (decoded_.isEmpty())
  {
    AudioDecoder decoder;
    connect(&decoder, &AudioDecoder::finished, this, &AudioImager::onDecoderFinished, Qt::DirectConnection);
    decoder.Decode(data_.file_data, data_.clip);

    exec();

    decoded_ = decoder.GetDecoded();
    format_ = decoder.GetFormat();
    seconds_ = decoder.GetSeconds();
  }

  MakeImage();
}

void AudioImager::onThreadFinished()
{
  if (!running_)
    return;

  running_ = false;

  if (pending_.active)
    Generate(pending_.data.file_data, pending_.data.clip, pending_.data.ltc_channel, pending_.data.options);
  else
    emit finished(image_, format_, seconds_);
}

float GetLevel(QAudioFormat::SampleFormat type, const void* data)
{
  QSysInfo::Endian endian = QSysInfo::ByteOrder;

  switch (type)
  {
    case QAudioFormat::UInt8: return static_cast<float>(static_cast<const uint8_t*>(data)[0]);
    case QAudioFormat::Int16: return static_cast<float>((endian == QSysInfo::BigEndian) ? qFromBigEndian<int16_t>(data) : qFromLittleEndian<int16_t>(data));
    case QAudioFormat::Int32: return static_cast<float>((endian == QSysInfo::BigEndian) ? qFromBigEndian<int32_t>(data) : qFromLittleEndian<int32_t>(data));
    case QAudioFormat::Float: return ((endian == QSysInfo::BigEndian) ? qFromBigEndian<float>(data) : qFromLittleEndian<float>(data));
    default: break;
  }

  return 0;
}

void AudioImager::MakeImage()
{
  qreal dpr = data_.options.devicePixelRatio;
  if (dpr <= 0)
    dpr = 1;

  int w = data_.options.size.width();
  if (data_.options.pixelsPerSecond > 0)
    w = qRound(seconds_ * data_.options.pixelsPerSecond);

  QSize img_size(qRound(w * dpr), qRound(data_.options.size.height() * dpr));
  if (img_size.isEmpty())
    return;

  QAudioFormat::SampleFormat sample_type = format_.sampleFormat();
  if (sample_type == QAudioFormat::Unknown)
    return;

  int sample_bytes = format_.bytesPerSample();
  if (sample_bytes < 1)
    return;

  int frame_bytes = format_.channelCount() * sample_bytes;
  if (frame_bytes < 1)
    return;

  int frame_count = static_cast<int>(decoded_.size()) / frame_bytes;
  if (frame_count < 1)
    return;

  std::vector<float> levels;
  levels.reserve(static_cast<size_t>(img_size.width()));

  float frames_per_pixel = frame_count / static_cast<float>(img_size.width());

  float pixel = 0;
  std::optional<float> pixel_peak;
  std::optional<float> global_peak;
  int end = static_cast<int>(decoded_.size()) - frame_bytes;
  for (int frame_offset = 0; frame_offset <= end; frame_offset += frame_bytes)
  {
    float frame_peak = 0;
    for (int channel = 0; channel < format_.channelCount(); ++channel)
    {
      if (channel == data_.ltc_channel)
        continue;

      float level = GetLevel(sample_type, &decoded_.constData()[frame_offset + channel * sample_bytes]);
      if (frame_peak < level)
        frame_peak = level;
    }

    if (!global_peak.has_value())
      global_peak = frame_peak;
    else if (global_peak.value() < frame_peak)
      global_peak = frame_peak;

    if (!pixel_peak.has_value())
      pixel_peak = frame_peak;
    else if (pixel_peak.value() < frame_peak)
      pixel_peak = frame_peak;

    pixel += 1;

    if (pixel >= frames_per_pixel || frame_offset >= end)
    {
      pixel -= frames_per_pixel;
      levels.push_back(pixel_peak.value());
      pixel_peak.reset();
    }
  }

  if (levels.empty() || !global_peak.has_value())
    return;

  image_ = QImage(img_size, QImage::Format_ARGB32);

  if (image_.isNull())
    return;

  image_.fill(data_.options.brush);

  QPainter painter;
  if (painter.begin(&image_))
  {
    const int kMargin = 4;
    for (size_t i = 0; i < levels.size(); ++i)
    {
      float percent = levels[i] / global_peak.value();
      int h = std::max(1, qRound((img_size.height() - kMargin) * percent));
      int y = qRound((img_size.height() - h) / 2.0);
      painter.fillRect(QRect(static_cast<int>(i), y, 1, h), data_.options.pen);
    }

    painter.end();
  }

  image_.setDevicePixelRatio(dpr);
}

AudioLTCReader::AudioLTCReader(QObject* parent /*= nullptr*/)
  : QThread(parent)
{
  connect(this, &QThread::finished, this, &AudioLTCReader::onThreadFinished, Qt::QueuedConnection);
}

AudioLTCReader::~AudioLTCReader()
{
  wait();
}

void AudioLTCReader::Read(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const QAudioFormat& format /*= QAudioFormat()*/)
{
  if (running_)
    wait();

  file_data_ = file_data;
  clip_ = clip;
  ltc_channel_ = ltc_channel;
  format_ = format;
  ltc_.clear();
  running_ = true;
  start();
}

void AudioLTCReader::onDecoderFinished()
{
  exit();
}

void AudioLTCReader::run()
{
  if (ltc_channel_ < 0)
  {
    FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader invalid LTC channel"));
    return;
  }

  AudioDecoder decoder;
  connect(&decoder, &AudioDecoder::finished, this, &AudioLTCReader::onDecoderFinished, Qt::DirectConnection);

  if (!format_.isValid())
  {
    decoder.Decode(file_data_, clip_);

    exec();

    format_ = decoder.GetFormat();
  }

  // convert to QAudioFormat::UInt8
  if (!format_.isValid())
  {
    FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader invalid audio format"));
    return;
  }

  if (ltc_channel_ >= format_.channelCount())
  {
    FLOWLOG.AddWarning(LOG_AUTHOR, QStringLiteral("AudioLTCReader invalid LTC channel (%1 of %2)").arg(ltc_channel_).arg(format_.channelCount()));
    return;
  }

  if (format_.sampleFormat() != QAudioFormat::UInt8)
  {
    format_.setSampleFormat(QAudioFormat::UInt8);
    decoder.Decode(file_data_, clip_, format_);

    exec();

    format_ = decoder.GetFormat();

    if (format_.sampleFormat() != QAudioFormat::UInt8 || ltc_channel_ >= format_.channelCount())
      return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader invalid decoded LTC format"));
  }

  ReadLTC(decoder);
}

void AudioLTCReader::onThreadFinished()
{
  if (!running_)
    return;

  running_ = false;
  emit finished(ltc_);
}

void AudioLTCReader::ReadLTC(const AudioDecoder& decoder)
{
  int sample_bytes = decoder.GetFormat().bytesPerSample();
  if (sample_bytes < 1)
    return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader no LTC samples"));

  int frame_bytes = decoder.GetFormat().channelCount() * sample_bytes;
  if (frame_bytes < 1)
    return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader no LTC samples"));

  int frame_count = static_cast<int>(decoder.GetDecoded().size()) / frame_bytes;
  if (frame_count < 1)
    return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader no LTC samples"));

  LTCFrameExt ltc_frame;
  SMPTETimecode stime;
  QByteArray channelData;
  channelData.reserve(static_cast<qsizetype>(frame_count * sample_bytes));
  int end = static_cast<int>(decoder.GetDecoded().size()) - frame_bytes;
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(decoder.GetDecoded().constData());

  for (int frame_offset = 0; frame_offset <= end; frame_offset += frame_bytes)
  {
    uint8_t level = bytes[frame_offset + ltc_channel_ * sample_bytes];
    channelData.push_back(level);
  }

  if (channelData.size() < 1)
    return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader no LTC samples"));

  LTCDecoder* ltc_decoder = ltc_decoder_create(/*apv*/ 1920, static_cast<int>(channelData.size()));
  if (!ltc_decoder)
    return FLOWLOG.AddWarning(LOG_AUTHOR, QLatin1String("AudioLTCReader no LTC decoder"));

  ltc_.reserve(static_cast<size_t>(decoder.GetSeconds() * 30));

  ltc_decoder_write(ltc_decoder, reinterpret_cast<ltcsnd_sample_t*>(channelData.data()), static_cast<size_t>(channelData.size()), /*ltc_off_t*/ 0);
  while (ltc_decoder_read(ltc_decoder, &ltc_frame))
  {
    ltc_frame_to_time(&stime, &ltc_frame.ltc, /*flags*/ 0);
    ltc_.push_back(Time::ForSeconds(stime.hours * 3600.0 + stime.mins * 60.0 + stime.secs + stime.frame / 30.0));
  }

  ltc_decoder_free(ltc_decoder);
}
}  // namespace flow
