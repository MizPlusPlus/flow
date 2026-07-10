#include "flow_ui_about_dialog.h"
#include "flow_app_version.h"

#include "flow_leak_detector.h"

namespace flow
{
AboutDialog::AboutDialog(QWidget* parent /*= nullptr*/)
  : QDialog(parent)
{
  setWindowModality(Qt::ApplicationModal);
  setAttribute(Qt::WA_DeleteOnClose);

  QGridLayout* grid = new QGridLayout(this);
  int row = 0;

  QLabel* icon = new QLabel(this);
  grid->addWidget(icon, row, 0, Qt::AlignCenter);
  icon->setPixmap(QPixmap(QStringLiteral(":/rc/images/icon.png")).scaledToWidth(200, Qt::SmoothTransformation));
  ++row;

  grid->addWidget(new QLabel(QLatin1String(VER_PRODUCTNAME_STR) + QLatin1Char(' ') + QLatin1String(FLOW_FILEVERSION_STR), this), row, 0, Qt::AlignCenter);
  ++row;

  grid->addWidget(new QLabel(QStringLiteral("%1 %2 Electronic Theatre Controls, Inc.").arg(QChar(0xa9)).arg(QDate::currentDate().year()), this), row, 0, Qt::AlignCenter);
  ++row;

  QTextBrowser* browser = new QTextBrowser(this);
  grid->addWidget(browser, row, 0);
  browser->setOpenExternalLinks(true);
  browser->setWordWrapMode(QTextOption::NoWrap);
  browser->setText(
      QStringLiteral("<h2>Third Party Software</h2>"
                     "<b>libLTC - Linear/Logitudinal Time Code (LTC) Library</b>"
                     "<br>"
                     "Website: <a href=\"https://github.com/x42/libltc\">https://github.com/x42/libltc</a>"
                     "<br>"
                     "License: <a href=\"https://github.com/x42/libltc/blob/master/COPYING\">https://github.com/x42/libltc/blob/master/COPYING</a>"));
}
}  // namespace flow
