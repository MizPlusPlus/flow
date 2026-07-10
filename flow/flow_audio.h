#pragma once
#include "flow_audio_clip.h"
#include "flow_time.h"
#include "etc_qt_multimedia.h"

#include <vector>
#include <unordered_set>

namespace flow
{
class AudioCache
{
public:
  AudioCache() = default;

  void Find(QAudioFormat& format, const QByteArray& file_data, QByteArray& decoded) const;
  void Add(const QAudioFormat& format, bool format_from_audio, const QByteArray& file_data, const QByteArray& decoded);

private:
  struct CacheItem
  {
    QAudioFormat format;
    bool format_from_audio = false;
    QByteArray file_data;
    QByteArray decoded;
  };

  typedef std::vector<CacheItem> Cache;

  QMutex mutex_;
  Cache cache_;

  size_t Find(const QAudioFormat& format, const QByteArray& file_data) const;
};

class AudioDecoder : public QObject
{
  Q_OBJECT

public:
  AudioDecoder(QObject* parent = nullptr);

  void Decode(const QByteArray& file_data, const AudioClip& clip, const QAudioFormat& format = QAudioFormat());
  const QByteArray& GetFileData() const { return file_data_; }
  const AudioClip& GetClip() const { return clip_; }
  const QByteArray& GetDecoded() const { return decoded_; }
  const QAudioFormat& GetFormat() const { return format_; }
  double GetSeconds() const { return GetSeconds(decoded_, format_); }

  static double GetSeconds(const QByteArray& decoded, const QAudioFormat& format);
  static bool StripChannels(const QAudioFormat& format, const std::unordered_set<int>& channels, QByteArray& data);

Q_SIGNALS:
  void finished();

private Q_SLOTS:
  void onError(QAudioDecoder::Error error);
  void onBufferReady();
  void onFinished();

private:
  QByteArray file_data_;
  AudioClip clip_;
  QAudioFormat format_;
  bool format_from_audio_ = false;
  QByteArray decoded_;
  QAudioDecoder decoder_;
  QBuffer input_buffer_;
  QBuffer output_buffer_;
  bool running_ = false;
  static AudioCache cache_;

  void ApplyClip();
};

class AudioDevice : public QIODevice
{
  Q_OBJECT

public:
  AudioDevice(QObject* parent = nullptr);

  bool Load(const QByteArray& data);
  const QByteArray& GetData() const { return data_; }
  bool seek(qint64 offset) override { return buffer_.seek(offset); }
  bool atEnd() const override { return buffer_.atEnd(); }
  qint64 bytesAvailable() const override { return buffer_.bytesAvailable(); }

protected:
  qint64 readData(char* data, qint64 max_size) override;
  qint64 writeData(const char* data, qint64 max_size) override;

private:
  QByteArray data_;
  QBuffer buffer_;
};

class AudioOutput : public QObject
{
  Q_OBJECT

public:
  AudioOutput(const QAudioDevice& info, const QAudioFormat& format, QIODevice& device, QObject* parent = nullptr);

public Q_SLOTS:
  void play();
  void pause();
  void seek(double seconds);
  void stop();

private:
  QAudioDevice info_;
  QAudioFormat format_;
  QIODevice& device_;
  QAudioSink* output_ = nullptr;

  void Init();
};

class AudioPlayer : public QThread
{
  Q_OBJECT

public:
  AudioPlayer(QObject* parent = nullptr);
  ~AudioPlayer() override;

  void Load(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const QString& device_name);
  bool GetLoaded() const { return (state_ == State::kOutputting); }
  const QString& GetDeviceName() const { return data_.device_name; }
  void Play() { emit play(); }
  void Pause() { emit pause(); }
  void Seek(double seconds) { emit seek(seconds); }
  void Stop();

Q_SIGNALS:
  void loaded();
  void finished();
  void play();
  void pause();
  void seek(qreal seconds);
  void stop();
  void internalLoadFinished();
  void internalStopOutputting();

private Q_SLOTS:
  void onDecoderFinished();
  void onThreadFinished();
  void onInternalLoadFinished();
  void onInternalStopOutputting();

protected:
  void run() override;

private:
  enum class State
  {
    kNone,
    kLoading,
    kOutputting
  };

  struct Data
  {
    QByteArray file_data;
    AudioClip clip;
    int ltc_channel = -1;
    QString device_name;
  };

  struct Pending
  {
    bool active = false;
    Data data;
  };

  State state_ = State::kNone;
  Data data_;
  Pending pending_;
};

class AudioImager : public QThread
{
  Q_OBJECT

public:
  struct Options
  {
    qreal pixelsPerSecond = -1;
    QSize size;
    qreal devicePixelRatio = 1;
    QColor pen = QColor(68, 60, 143);
    QColor brush = QColor(34, 30, 71);

    bool operator==(const Options& other) const;
    bool operator!=(const Options& other) const { return !operator==(other); }
  };

  AudioImager(QObject* parent = nullptr);
  ~AudioImager() override;

  void Generate(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const Options& options);

Q_SIGNALS:
  void finished(const QImage& image, const QAudioFormat& format, double seconds);

private Q_SLOTS:
  void onDecoderFinished();
  void onThreadFinished();

protected:
  void run() override;

private:
  struct Data
  {
    QByteArray file_data;
    AudioClip clip;
    int ltc_channel = -1;
    Options options;
  };

  struct Pending
  {
    bool active = false;
    Data data;
  };

  Data data_;
  Pending pending_;
  QByteArray decoded_;
  QAudioFormat format_;
  double seconds_ = 0;
  QImage image_;
  bool running_ = false;

  void MakeImage();
};

class AudioLTCReader : public QThread
{
  Q_OBJECT

public:
  AudioLTCReader(QObject* parent = nullptr);
  ~AudioLTCReader() override;

  void Read(const QByteArray& file_data, const AudioClip& clip, int ltc_channel, const QAudioFormat& format = QAudioFormat());

Q_SIGNALS:
  void finished(const TimeList& ltc);

private Q_SLOTS:
  void onDecoderFinished();
  void onThreadFinished();

protected:
  void run() override;

private:
  QByteArray file_data_;
  AudioClip clip_;
  int ltc_channel_ = -1;
  QAudioFormat format_;
  TimeList ltc_;
  bool running_ = false;

  void ReadLTC(const AudioDecoder& decoder);
};
}  // namespace flow
