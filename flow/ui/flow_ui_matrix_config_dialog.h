#pragma once
#include "flow_globals.h"
#include "flow_engine_object.h"
#include "etc_qt_widgets.h"

#include <array>

namespace flow
{
class IconButton;

class MatrixConfigDialog : public QDialog
{
  Q_OBJECT

public:
  struct Settings
  {
    std::optional<QUuid> sequence;
    bool loop = true;
    float fps = 30;
    QColor color = Qt::transparent;
    Playback playback;
  };

  MatrixConfigDialog(const Settings& settings, QWidget* parent = nullptr);

  Settings GetSettings() const;

private Q_SLOTS:
  void onIconClicked(IconType icon, bool on);
  void onColorSwatchClicked(bool checked);
  void onColorChanged(const QColor& color);

private:
  struct Buttons
  {
    QComboBox* press = nullptr;
    QComboBox* release = nullptr;
  };

  QComboBox* sequence_ = nullptr;
  QLineEdit* fps_ = nullptr;
  IconButton* loop_ = nullptr;
  QPushButton* color_swatch_ = nullptr;
  QColor color_ = Qt::transparent;
  std::array<Buttons, static_cast<size_t>(ModifierKey::kCount)> actions_;
  std::array<QCheckBox*, static_cast<size_t>(PlaybackBehavior::kCount)> behaviors_;

  void Populate(const Settings& settings);
};
}  // namespace flow
