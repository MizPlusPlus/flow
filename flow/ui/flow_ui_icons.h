#pragma once
#include "flow_globals.h"
#include "etc_qt_gui.h"

#include <unordered_map>

namespace flow
{
struct IconKey
{
  IconType type = IconType::kInvalid;
  QSize size;
  qreal devicePixelRatio = 1;
  QColor pen;
  QColor brush;
  QColor font;
  qreal pen_width = 1.1;
  int custom = 0;

  IconKey(IconType Type = IconType::kInvalid, const QSize& Size = QSize(), const qreal& DevicePixelRatio = 1, const QColor& Pen = QColor(), const QColor& Brush = QColor(), const qreal& Pen_Width = -1,
          int Custom = 0);

  bool operator==(const IconKey& other) const;
};

struct IconKeyHasher
{
  std::size_t operator()(const IconKey& key) const;
};

class Icons
{
public:
  Icons() = default;

  const QImage& Get(const IconKey& key);

private:
  typedef std::unordered_map<IconKey, QImage, IconKeyHasher> IconList;

  IconList icons_;

  void MakeKeyframe(const IconKey& key, QImage& icon);
  void MakeTriggerKeyframe(const IconKey& key, QImage& icon);
  void MakeBranchOpen(const IconKey& key, QImage& icon);
  void MakeBranchClosed(const IconKey& key, QImage& icon);
  void MakeCurve(const IconKey& key, QImage& icon);
  void MakePlayhead(const IconKey& key, QImage& icon);
  void MakePlayback(const IconKey& key, QImage& icon);
  void MakeBookmark(const IconKey& key, QImage& icon);
  void MakeOutOfBounds(const IconKey& key, QImage& icon);
  void MakeLetter(const IconKey& key, QImage& icon);
};
}  // namespace flow
