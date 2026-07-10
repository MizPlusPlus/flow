#include "flow_ui_script_editor.h"
#include "flow_engine.h"
#include "flow_keyframe.h"

#include "flow_leak_detector.h"

namespace flow
{
class TextEdit : public QTextEdit
{
public:
  TextEdit(QWidget* parent = nullptr)
    : QTextEdit(parent)
  {
  }

protected:
  void resizeEvent(QResizeEvent* event) override { QTextEdit::resizeEvent(event); }
};

ScriptEditor::ScriptEditor(QWidget* parent /*= nullptr*/)
  : QWidget(parent)
{
  QGridLayout* grid = new QGridLayout(this);
  grid->setContentsMargins(0, 0, 0, 0);

  int row = 0;

  edit_ = new QTextEdit(this);
  edit_->setAcceptRichText(false);
  edit_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  edit_->setWordWrapMode(QTextOption::NoWrap);
  edit_->setLineWrapMode(QTextEdit::NoWrap);
  edit_->setPlaceholderText(QLatin1String("OSC + '=' + AB[0]"));
  grid->addWidget(edit_, row, 0, 1, 2);
  ++row;

  output_ = new QTextEdit(this);
  output_->setAcceptRichText(false);
  output_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  output_->setWordWrapMode(QTextOption::NoWrap);
  output_->setLineWrapMode(QTextEdit::NoWrap);
  output_->setReadOnly(true);
  output_->setStyleSheet(QLatin1String("QTextEdit {color: #fc4241;}"));
  output_->hide();
  grid->addWidget(output_, row, 0, 1, 2);
  ++row;

  QPushButton* button = new QPushButton(tr("Help"), this);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &ScriptEditor::onHelpClicked);
  grid->addWidget(button, row, 0);

  button = new QPushButton(tr("Apply"), this);
  button->setCursor(Qt::PointingHandCursor);
  connect(button, &QPushButton::clicked, this, &ScriptEditor::onApplyClicked);
  grid->addWidget(button, row, 1);

  Keyframe keyframe;
  Keyframe next_keyframe;
  next_keyframe.SetValue3(QVector3D(1, 1, 1));
  Engine::SetScriptGlobals(Time(), Time(), keyframe, next_keyframe, 0, QVector3D(), /*components*/ 3, QLatin1String("/osc"), js_);

  UpdateOutput();
}

void ScriptEditor::SetText(const QString& text)
{
  if (edit_->toPlainText() == text)
    return;

  edit_->setPlainText(text);
  UpdateOutput();
}

void ScriptEditor::UpdateOutput()
{
  QString output;

  QString script = edit_->toPlainText();
  if (!script.isEmpty())
  {
    QStringList stack_trace;
    QJSValue result = js_.evaluate(script, QString(), 1, &stack_trace);

    if (result.isError() || !stack_trace.isEmpty())
    {
      output = tr("Error:");

      if (result.isError())
      {
        output += QLatin1Char(' ');
        output += result.toString();
      }

      if (!stack_trace.isEmpty())
      {
        output += QLatin1Char('\n');
        output += stack_trace.join(QLatin1Char('\n'));
      }
    }
  }

  if (!output.isEmpty())
  {
    output_->setPlainText(output);
    output_->show();
  }
  else
    output_->hide();
}

void ScriptEditor::onHelpClicked(bool /*checked*/)
{
  if (!help_)
  {
    QString text;
    text += tr("Javascript") + QLatin1Char('\n');
    text += QLatin1String("----------\n");
    text += tr("Build an OSC string in the format: /osc/path=arg1,arg2") + QLatin1String("\n\n");
    text += tr("Example") + QLatin1Char('\n');
    text += QLatin1String("-------\n");
    text += tr("OSC + '=' + AB[0]") + QLatin1String("\n\n");
    text += tr("Globals") + QLatin1Char('\n');
    text += QLatin1String("-------\n");
    text += tr("OSC           = string: /osc/output/path") + QLatin1Char('\n');
    text += tr("A[3]          = number array[3]: keyframe A values") + QLatin1Char('\n');
    text += tr("B[3]          = number array[3]: keyframe B values") + QLatin1Char('\n');
    text += tr("AB[3]         = number array[3]: computed values between A and B at Percent") + QLatin1Char('\n');
    text += tr("Percent       = number: percent between A and B") + QLatin1Char('\n');
    text += tr("GlobalSeconds = number: global timeline seconds") + QLatin1Char('\n');
    text += tr("LocalSeconds  = number: local event seconds") + QLatin1Char('\n');
    text += tr("GlobalFrame   = number: global timeline frame") + QLatin1Char('\n');
    text += tr("LocalFrame    = number: local event frame");

    help_ = std::make_unique<TextEdit>();
    help_->setAcceptRichText(false);
    help_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    help_->setWordWrapMode(QTextOption::NoWrap);
    help_->setLineWrapMode(QTextEdit::NoWrap);
    help_->setReadOnly(true);
    help_->setPlainText(text);
    QTextDocument* doc = help_->document();
    if (doc)
    {
      qreal m = doc->documentMargin();
      help_->resize(doc->size().grownBy(QMarginsF(m, m, m, m)).toSize());
    }
  }

  help_->show();
}

void ScriptEditor::onApplyClicked(bool /*checked*/)
{
  UpdateOutput();
  emit changed();
}

void ScriptEditor::hideEvent(QHideEvent* /*event*/)
{
  if (help_)
    help_->hide();
}
}  // namespace flow
