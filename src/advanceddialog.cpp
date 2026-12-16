#include "advanceddialog.h"
#include "textdialog.h"

#include <QCheckBox>
#include <QColor>
#include <QFont>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPalette>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>

namespace {
double valOf(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("^\\s*([+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?)"));
    const QRegularExpressionMatch m = re.match(text);
    return m.hasMatch() ? m.captured(1).toDouble() : 0.0;
}
}

AdvancedDialog::AdvancedDialog(int currentDelayMs, QWidget *parent)
    : QDialog(parent)
    , m_currentDelay(currentDelayMs)
    , m_selectedValue(currentDelayMs)
{
    setWindowTitle(QStringLiteral("高级功能设置 阿猫经验之谈"));
    if (parent)
        setWindowIcon(parent->windowIcon());
    setFixedSize(519, 304);
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(0, 192, 192));
    setPalette(pal);
    setAutoFillBackground(true);

    auto addLabel = [this](const QString &text, int x, int y, int w, int h, const QColor &color = QColor()) {
        auto *label = new QLabel(text, this);
        label->setGeometry(x, y, w, h);
        if (color.isValid()) {
            QPalette p = label->palette();
            p.setColor(QPalette::WindowText, color);
            label->setPalette(p);
        }
        return label;
    };

    addLabel(QStringLiteral("这个设置应该说很有用的，保证数据有效接收"), 13, 7, 245, 12, QColor(128, 0, 0));
    addLabel(QStringLiteral("根据实际接收的每帧数据量和数据接收间隔合理"), 12, 26, 257, 12);
    addLabel(QStringLiteral("设置串口接收数据的时间，可以有效改善可能的"), 12, 44, 257, 12);
    addLabel(QStringLiteral("丢包，数据接收延时,串口堵死等情况."), 12, 63, 209, 12);

    auto addRadio = [this](const QString &text, int x, int y, int w, int h, int value) {
        auto *radio = new QRadioButton(text, this);
        radio->setGeometry(x, y, w, h);
        radio->setProperty("delayValue", value);
        return radio;
    };
    auto *rb20 = addRadio(QStringLiteral("延时20ms"), 14, 101, 71, 16, 20);
    auto *rb60 = addRadio(QStringLiteral("延时60ms"), 14, 123, 71, 16, 60);
    auto *rb100 = addRadio(QStringLiteral("延时100ms"), 14, 145, 77, 16, 100);
    auto *rbDefault = addRadio(QStringLiteral("软件默认"), 14, 81, 71, 16, 25);
    m_custom = addRadio(QStringLiteral("自定义设置"), 14, 167, 83, 16, -1);
    Q_UNUSED(rb20);
    Q_UNUSED(rb60);
    Q_UNUSED(rb100);
    Q_UNUSED(rbDefault);

    m_edit = new QLineEdit(this);
    m_edit->setGeometry(18, 189, 65, 23);
    m_edit->setFont([] {
        QFont f(QStringLiteral("宋体"));
        f.setPointSizeF(10.5);
        f.setBold(true);
        return f;
    }());
    m_edit->setText(QString::number(currentDelayMs));
    {
        QPalette p = m_edit->palette();
        p.setColor(QPalette::Text, QColor(255, 0, 0));
        m_edit->setPalette(p);
    }
    m_edit->setEnabled(false);

    addLabel(QStringLiteral("毫秒(须大于0)"), 86, 196, 83, 12);

    auto *notesBtn = new QPushButton(QStringLiteral("使用介绍及更新"), this);
    notesBtn->setGeometry(18, 227, 164, 23);
    {
        QFont f(QStringLiteral("宋体"));
        f.setPointSize(9);
        f.setBold(true);
        notesBtn->setFont(f);
        QPalette p = notesBtn->palette();
        p.setColor(QPalette::Button, QColor(0, 192, 0));
        p.setColor(QPalette::ButtonText, QColor(255, 255, 255));
        notesBtn->setPalette(p);
    }
    connect(notesBtn, &QPushButton::clicked, this, [this] { showNotesDialog(this); });

    addLabel(QStringLiteral("阿猫串口操作快捷键，效率首选："), 315, 7, 185, 12, QColor(255, 255, 255));
    const struct { const char *text; int x; int y; int w; } shortcuts[] = {
        {"Ctrl + 1：发送 发送1区数据", 322, 26, 161},
        {"Ctrl + 2：发送 发送2区数据", 322, 44, 161},
        {"Ctrl + 3：发送 发送3区数据", 322, 61, 161},
        {"Alt + 1：清空 发送1区数据", 322, 81, 155},
        {"Alt + 2：清空 发送2区数据", 322, 101, 155},
        {"Alt + 3：清空 发送3区数据", 322, 120, 155},
        {"Ctrl + S：保存当前数据区数据", 322, 144, 173},
        {"Alt + C：清空接收并重置计数", 322, 167, 167},
        {"F2：暂停或继续显示", 322, 189, 113},
        {"F3：打开校验选择窗口", 322, 210, 125},
    };
    for (const auto &s : shortcuts)
        addLabel(QString::fromUtf8(s.text), s.x, s.y, s.w, 12);

    auto *okBtn = new QPushButton(QStringLiteral("确定"), this);
    okBtn->setGeometry(183, 260, 120, 32);
    connect(okBtn, &QPushButton::clicked, this, &AdvancedDialog::accept);

    // Select the radio matching the current delay, or custom for other values.
    QRadioButton *selected = nullptr;
    const QList<QRadioButton *> radios = findChildren<QRadioButton *>();
    for (QRadioButton *radio : radios) {
        const int value = radio->property("delayValue").toInt();
        if (value >= 0 && value == currentDelayMs) {
            selected = radio;
            break;
        }
    }
    if (selected) {
        selected->setChecked(true);
        m_selectedValue = currentDelayMs;
        m_edit->setText(QStringLiteral("10"));
    } else {
        m_custom->setChecked(true);
        m_selectedValue = currentDelayMs;
        m_edit->setText(QString::number(currentDelayMs));
    }
    connect(m_custom, &QRadioButton::toggled, this, &AdvancedDialog::onCustomToggled);
    onCustomToggled(m_custom->isChecked());
}

void AdvancedDialog::onCustomToggled(bool checked)
{
    m_edit->setEnabled(checked);
    if (checked) {
        QPalette p = m_edit->palette();
        p.setColor(QPalette::Base, QColor(0, 0, 0));
        p.setColor(QPalette::Text, QColor(255, 0, 0));
        m_edit->setPalette(p);
    }
}

int AdvancedDialog::delayMs() const
{
    if (m_custom->isChecked()) {
        const double v = valOf(m_edit->text());
        return v > 0.0 ? qRound(v) : m_currentDelay;
    }
    const QList<QRadioButton *> radios = findChildren<QRadioButton *>();
    for (QRadioButton *radio : radios) {
        if (radio->isChecked() && radio->property("delayValue").toInt() >= 0)
            return radio->property("delayValue").toInt();
    }
    return m_currentDelay;
}

void AdvancedDialog::accept()
{
    if (m_custom->isChecked() && valOf(m_edit->text()) <= 0.0) {
        m_edit->setText(QString::number(m_currentDelay));
        QMessageBox::information(this, QStringLiteral("错误提示"),
                                 QStringLiteral("输入有误，请检查是否为大于0的数"));
        return;
    }
    QDialog::accept();
}
