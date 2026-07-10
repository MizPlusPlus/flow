#include "flow_ui_icons.h"
#include "flow_utils.h"
#include "etc_compiler.h"

#include "flow_leak_detector.h"

namespace flow
{
IconKey::IconKey(IconType Type /*= IconType::kInvalid*/, const QSize& Size /*= QSize()*/, const qreal& DevicePixelRatio /*= 0*/, const QColor& Pen /*= QColor()*/, const QColor& Brush /*= QColor()*/,
                 const qreal& Pen_Width /*= -1*/, int Custom /*= 0*/)
  : type(Type)
  , size(Size)
  , devicePixelRatio(DevicePixelRatio)
  , pen(Pen)
  , brush(Brush)
  , pen_width(Pen_Width)
  , custom(Custom)
{
  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (type)
  {
    case IconType::kKeyframe:
    case IconType::kTriggerKeyframe:
    {
      if (!pen.isValid())
        pen = QColor(0, 0, 0);

      if (!brush.isValid())
        brush = QColor(255, 190, 51);
    }
    break;

    case IconType::kBranchOpen:
    case IconType::kBranchClosed:
    {
      if (!pen.isValid())
        pen = Qt::transparent;

      if (!brush.isValid())
        brush = QColor(156, 156, 156);
    }
    break;

    case IconType::kCurve:
    {
      if (!pen.isValid())
        pen = QColor(255, 255, 255);

      if (!brush.isValid())
        brush = QColor(0, 0, 0);
    }
    break;

    case IconType::kPlayhead:
    {
      if (!pen.isValid())
        pen = Qt::transparent;

      if (!brush.isValid())
        brush = QColor(52, 140, 229);
    }
    break;

    case IconType::kSeekStart:
    case IconType::kSeekPrev:
    case IconType::kPlay:
    case IconType::kPause:
    case IconType::kSeekNext:
    case IconType::kSeekEnd:
    {
      if (!pen.isValid())
        pen = QColor(200, 200, 200);

      if (pen_width < 0)
        pen_width = 2;

      if (!brush.isValid())
        brush = Qt::transparent;
    }
    break;

    case IconType::kLoop:
    case IconType::kSpeaker:
    {
      if (!pen.isValid())
        pen = QColor(52, 140, 229);

      if (pen_width < 0)
        pen_width = 2;

      if (!brush.isValid())
        brush = Qt::transparent;
    }
    break;

    case IconType::kNetwork:
    {
      if (!pen.isValid())
        pen = QColor(52, 140, 229);

      if (pen_width < 0)
        pen_width = 4;

      if (!brush.isValid())
        brush = Qt::transparent;
    }
    break;

    case IconType::kBookmark:
    {
      if (!pen.isValid())
        pen = Qt::transparent;

      if (!brush.isValid())
        brush = QColor(113, 96, 232);
    }
    break;

    case IconType::kBookmarkPause:
    {
      if (!pen.isValid())
        pen = Qt::transparent;

      if (!brush.isValid())
        brush = QColor(252, 66, 65);
    }
    break;

    case IconType::kOutOfBounds:
    {
      if (pen_width < 0)
        pen_width = 4;

      if (!brush.isValid())
        brush = Qt::transparent;
    }
    break;

    case IconType::kLetter:
    {
      if (!pen.isValid())
        pen = QColor(52, 140, 229);

      if (!font.isValid())
        font = pen;

      if (pen_width < 0)
        pen_width = 2;

      if (!brush.isValid())
        brush = Qt::transparent;
    }
    break;

    case IconType::kCount:
    case IconType::kInvalid: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  if (pen_width < 0)
    pen_width = 1.1;
}

bool IconKey::operator==(const IconKey& other) const
{
  return (type == other.type && size == other.size && qFuzzyCompare(devicePixelRatio, other.devicePixelRatio) && pen == other.pen && brush == other.brush &&
          qFuzzyCompare(pen_width, other.pen_width) && custom == other.custom);
}

std::size_t IconKeyHasher::operator()(const IconKey& key) const
{
  size_t result = 0;
  hash_combine(result, key.type, key.size.width(), key.size.height(), key.devicePixelRatio, key.pen.rgba(), key.brush.rgba(), key.pen_width, key.custom);
  return result;
}

const QImage& Icons::Get(const IconKey& key)
{
  IconList::const_iterator i = icons_.find(key);
  if (i != icons_.end())
    return i->second;

  QImage icon;

  BEGIN_SWITCH_ENUM_ERROR_CHECK;

  switch (key.type)
  {
    case IconType::kKeyframe: MakeKeyframe(key, icon); break;
    case IconType::kTriggerKeyframe: MakeTriggerKeyframe(key, icon); break;
    case IconType::kBranchOpen: MakeBranchOpen(key, icon); break;
    case IconType::kBranchClosed: MakeBranchClosed(key, icon); break;
    case IconType::kCurve: MakeCurve(key, icon); break;
    case IconType::kPlayhead: MakePlayhead(key, icon); break;
    case IconType::kOutOfBounds: MakeOutOfBounds(key, icon); break;
    case IconType::kLetter: MakeLetter(key, icon); break;

    case IconType::kSeekStart:
    case IconType::kSeekPrev:
    case IconType::kPlay:
    case IconType::kPause:
    case IconType::kSeekNext:
    case IconType::kSeekEnd:
    case IconType::kLoop:
    case IconType::kSpeaker:
    case IconType::kNetwork: MakePlayback(key, icon); break;

    case IconType::kBookmark:
    case IconType::kBookmarkPause: MakeBookmark(key, icon); break;

    case IconType::kCount:
    case IconType::kInvalid: break;
  }

  END_SWITCH_ENUM_ERROR_CHECK;

  return icons_.insert(std::make_pair(key, icon)).first->second;
}

void Icons::MakeKeyframe(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  int s = qMin(size.width(), size.height());
  const qreal kMargin = 1;
  const qreal mid = s / 2.0;
  icon = QImage(s, s, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QPolygonF poly;
  poly << QPointF(mid, kMargin) << QPointF(kMargin, mid) << QPointF(mid, s - kMargin - 1) << QPointF(s - kMargin - 1, mid);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeTriggerKeyframe(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  int s = qMin(size.width(), size.height());
  const qreal kMargin = 1;
  const qreal mid = s / 2.0;
  icon = QImage(s, s, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QPolygonF poly;
  poly << QPointF(mid, kMargin) << QPointF(kMargin, s - kMargin - 1) << QPointF(s - kMargin - 1, s - kMargin - 1);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeBranchOpen(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  int s = qMin(size.width(), size.height());
  const qreal kMargin = 1;
  const qreal y1 = s / 4.0;
  const qreal y2 = s - y1 - 1;
  icon = QImage(s, s, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QPolygonF poly;
  poly << QPointF(kMargin, y1) << QPointF(s - kMargin - 1, y1) << QPointF(s / 2.0, y2);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeBranchClosed(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  int s = qMin(size.width(), size.height());
  const qreal kMargin = 1;
  const qreal x1 = s / 4.0;
  const qreal x2 = s - x1 - 1;
  icon = QImage(s, s, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QPolygonF poly;
  poly << QPointF(x1, kMargin) << QPointF(x2, s / 2.0) << QPointF(x1, s - kMargin - 1);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeCurve(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  icon = QImage(size, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QRect r(0, 0, size.width(), size.height());
  r.adjust(2, 2, -2, -2);

  if (std::min(r.width(), r.height()) < 2)
    return;

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.fillRect(r, key.brush);

    r.adjust(12, 12, -12, -12);
    if (std::min(r.width(), r.height()) > 1)
    {
      QPolygonF poly;
      poly.resize(r.width());
      for (int i = 0; i < poly.size(); ++i)
      {
        float percent = i / static_cast<float>(poly.size() - 1);
        float value = GetCurveValue(static_cast<CurveType>(key.custom), percent);
        poly[i] = QPointF(r.x() + i, r.y() + (r.height() - 1) * (1 - value));
      }

      painter.setRenderHint(QPainter::Antialiasing);
      painter.setPen(QPen(key.pen, key.pen_width));
      painter.drawPolyline(poly);
    }

    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakePlayhead(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  icon = QImage(size, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QRect r(0, 0, size.width() + 1, size.height() + 1);
  qreal x = r.x() + r.width() * 0.5;
  qreal y = r.x() + r.height() * 0.7;

  QPolygonF poly;
  poly << QPointF(r.x(), r.y()) << QPointF(r.right(), r.y()) << QPointF(r.right(), y) << QPointF(x, r.bottom()) << QPointF(r.x(), y);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakePlayback(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  icon = QImage(size, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QRect r(0, 0, size.width(), size.height());

  if (key.custom == 0)
  {
    const qreal kMargin = 0.27;
    if (r.width() > r.height())
    {
      int my = qRound(r.height() * kMargin);
      int h = r.height() - 2 * my;
      int mx = qRound((r.width() - h) * 0.5);
      r.adjust(mx, my, -mx, -my);
    }
    else
    {
      int mx = qRound(r.width() * kMargin);
      int w = r.width() - 2 * mx;
      int my = qRound((r.height() - w) * 0.5);
      r.adjust(mx, my, -mx, -my);
    }
  }
  else
    r.adjust(key.custom, key.custom, -key.custom, -key.custom);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);

    if (key.brush.alpha() > 0)
    {
      painter.setBrush(key.brush);
      painter.setPen(Qt::NoPen);
      painter.drawRoundedRect(QRect(0, 0, size.width(), size.height()), 3, 3);
    }

    painter.setPen(QPen(key.pen, key.pen_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    switch (key.type)
    {
      case IconType::kSeekStart:
      {
        painter.drawLine(r.left(), r.top(), r.left(), r.bottom());

        int hw = qRound(r.width() * 0.5);
        r.adjust(hw, 0, 0, 0);
        QPolygonF poly;
        poly << QPointF(r.right(), r.bottom()) << QPointF(r.left(), r.center().y()) << QPointF(r.right(), r.top());
        painter.drawPolyline(poly);
      }
      break;

      case IconType::kSeekPrev:
      {
        int hw = qRound(r.width() * 0.25);
        r.adjust(hw, 0, -hw, 0);
        QPolygonF poly;
        poly << QPointF(r.right(), r.bottom()) << QPointF(r.left(), r.center().y()) << QPointF(r.right(), r.top());
        painter.drawPolyline(poly);
      }
      break;

      case IconType::kPlay:
      {
        QPolygonF poly;
        poly << QPointF(r.left(), r.top()) << QPointF(r.right(), r.center().y()) << QPointF(r.left(), r.bottom());
        painter.drawPolygon(poly);
      }
      break;

      case IconType::kPause:
      {
        int hw = qRound(r.width() * 0.25);
        r.adjust(hw, 0, -hw, 0);
        painter.drawLine(r.left(), r.top(), r.left(), r.bottom());
        painter.drawLine(r.right(), r.top(), r.right(), r.bottom());
      }
      break;

      case IconType::kSeekNext:
      {
        int hw = qRound(r.width() * 0.25);
        r.adjust(hw, 0, -hw, 0);
        QPolygonF poly;
        poly << QPointF(r.left(), r.top()) << QPointF(r.right(), r.center().y()) << QPointF(r.left(), r.bottom());
        painter.drawPolyline(poly);
      }
      break;

      case IconType::kSeekEnd:
      {
        painter.drawLine(r.right(), r.top(), r.right(), r.bottom());

        int hw = qRound(r.width() * 0.5);
        r.adjust(0, 0, -hw, 0);
        QPolygonF poly;
        poly << QPointF(r.left(), r.top()) << QPointF(r.right(), r.center().y()) << QPointF(r.left(), r.bottom());
        painter.drawPolyline(poly);
      }
      break;

      case IconType::kLoop:
      {
        const qreal kStartAngle = 120;
        const qreal kAngleSpan = 305;
        const qreal kArrowLength = r.width() * 0.35;

        QPainterPath path;
        path.arcMoveTo(r, kStartAngle);
        path.arcTo(r, kStartAngle, kAngleSpan);
        QPointF p = path.currentPosition();
        path.lineTo(p.x(), p.y() + kArrowLength);
        path.moveTo(p);
        path.lineTo(p.x() + kArrowLength, p.y());
        painter.drawPath(path);
      }
      break;

      case IconType::kSpeaker:
      {
        const qreal x1 = r.x() + r.width() * 0.15;
        const qreal x2 = r.x() + r.width() * 0.5;
        const qreal y1 = r.y() + r.height() * 0.25;
        const qreal y2 = r.y() + r.height() * 0.75;
        const qreal kStartAngle = 315;
        const qreal kAngleSpan = 90;

        QPainterPath path(QPointF(r.x(), y1));
        path.lineTo(r.x(), y2);
        path.lineTo(x1, y2);
        path.lineTo(x2, r.bottom());
        path.lineTo(x2, r.y());
        path.lineTo(x1, y1);
        path.closeSubpath();
        path.arcMoveTo(r, kStartAngle);
        path.arcTo(r, kStartAngle, kAngleSpan);
        r.adjust(4, 4, -4, -4);
        path.arcMoveTo(r, kStartAngle);
        path.arcTo(r, kStartAngle, kAngleSpan);
        painter.drawPath(path);
      }
      break;

      case IconType::kNetwork:
      {
        QPolygonF p;
        qreal m = r.width() / 4.0;
        p << QPointF(r.right() + m, r.top()) << QPointF(r.left() - m, r.top()) << QPointF(r.center().x(), r.bottom());

        QPainterPath path;
        path.addPolygon(p);
        painter.setClipPath(path);

        m = painter.pen().widthF() / 1.5;
        QRectF e(r.x() - r.width() / 2.0, r.y(), r.width() * 2, r.height() * 2);
        e.adjust(m, m, -m, -m);
        painter.drawEllipse(e);
        m = painter.pen().widthF() * 1.75;
        e.adjust(m, m, -m, -m);
        painter.drawEllipse(e);
        e.adjust(m, m, -m, -m);
        painter.drawEllipse(e);
      }
      break;

      default: break;
    }

    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeBookmark(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  icon = QImage(size, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);

  QRect r(0, 0, size.width(), size.height());

  const int kMargin = qCeil(key.pen_width / 2);
  r.adjust(kMargin, kMargin, -kMargin, -kMargin);

  if (r.width() > r.height())
  {
    int margin = qRound((r.width() - r.height()) / 2.0);
    r.adjust(margin, 0, -margin, 0);
  }
  else if (r.height() > r.width())
  {
    int margin = qRound((r.height() - r.width()) / 2.0);
    r.adjust(0, margin, 0, -margin);
  }

  QPolygonF poly;
  if (key.type == IconType::kBookmark)
  {
    qreal x = r.center().x();
    qreal y = r.bottom() - r.height() / 3.0;

    poly << QPointF(r.x(), r.y()) << QPointF(r.right(), r.y()) << QPointF(r.right(), r.bottom()) << QPointF(x, y) << QPointF(r.x(), r.bottom());
  }
  else
  {
    qreal w = r.width() / 4.0;
    qreal x1 = r.x() + w;
    qreal x2 = r.right() - w;

    qreal h = r.height() / 4.0;
    qreal y1 = r.y() + h;
    qreal y2 = r.bottom() - h;

    poly << QPointF(r.x(), y1) << QPointF(x1, r.y()) << QPointF(x2, r.y()) << QPointF(r.right(), y1) << QPointF(r.right(), y2) << QPointF(x2, r.bottom()) << QPointF(x1, r.bottom())
         << QPointF(r.x(), y2);
  }

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawPolygon(poly);
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeOutOfBounds(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  icon = QImage(size, QImage::Format_ARGB32);
  icon.fill(key.brush);

  if (key.pen_width > 0)
  {
    QPainter painter;
    if (painter.begin(&icon))
    {
      painter.setRenderHint(QPainter::Antialiasing);
      painter.setPen(QPen(key.pen, key.pen_width));

      int spacing = static_cast<int>(key.pen_width * 4);
      int r = size.width() * 2;
      for (int x = 0; x <= r; x += spacing)
        painter.drawLine(-spacing, x + spacing, x + spacing, -spacing);
    }
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}

void Icons::MakeLetter(const IconKey& key, QImage& icon)
{
  icon = QImage();

  QSize size = key.size;
  if (key.devicePixelRatio > 0)
    size *= key.devicePixelRatio;

  if (size.isEmpty())
    return;

  int s = qMin(size.width(), size.height());
  const int kMargin = 1;
  icon = QImage(s, s, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);
  QRect r(0, 0, icon.width(), icon.height());
  r.adjust(kMargin, kMargin, -kMargin, -kMargin);

  QPainter painter;
  if (painter.begin(&icon))
  {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(key.pen, key.pen_width));
    painter.setBrush(key.brush);
    painter.drawRoundedRect(r, 5, 5);
    QFont fnt(painter.font());
    fnt.setPixelSize(qRound(r.height() * 0.8));
    painter.setFont(fnt);
    painter.setPen(key.font);
    painter.drawText(r, Qt::AlignCenter, QString(QLatin1Char(static_cast<char>(key.custom))));
    painter.end();
  }

  if (key.devicePixelRatio > 0)
    icon.setDevicePixelRatio(key.devicePixelRatio);
}
}  // namespace flow
