#include "clockdialog.h"

#include <QColor>
#include <QFont>
#include <QImage>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QRegion>
#include <QTimer>

namespace {
QString formatDuration(qint64 totalMs)
{
    const qint64 ms = totalMs % 1000;
    const qint64 totalSec = totalMs / 1000;
    const qint64 sec = totalSec % 60;
    const qint64 totalMin = totalSec / 60;
    const qint64 min = totalMin % 60;
    const qint64 hour = totalMin / 60;
    return QStringLiteral("%1小时%2分钟%3秒钟%4毫秒").arg(hour).arg(min).arg(sec).arg(ms);
}

QFont clockFont(const QString &family, double pointSize, bool bold = false, bool italic = false)
{
    QFont f(family);
    f.setPointSizeF(pointSize);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

void colorLabel(QLabel *label, const QColor &color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, color);
    label->setPalette(p);
}

void styleButton(QPushButton *button, const QColor &fg)
{
    button->setStyleSheet(QStringLiteral(
        "QPushButton{background-color: rgb(64,64,64); color: %1; border: 1px solid rgb(32,32,32); padding: 1px;}"
        "QPushButton:pressed{background-color: rgb(96,96,96);}").arg(fg.name()));
}
} // namespace

ClockDialog::ClockDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("clock"));
    setFixedSize(474, 251);
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);

    m_background.load(QStringLiteral(":/resources/clock_bg.png"));
    if (!m_background.isNull()) {
        QImage img = m_background.toImage().convertToFormat(QImage::Format_ARGB32);
        QRegion region;
        const int w = qMin(img.width(), width());
        const int h = qMin(img.height(), height());
        for (int y = 0; y < h; ++y) {
            int runStart = -1;
            for (int x = 0; x < w; ++x) {
                const QRgb px = img.pixel(x, y);
                const bool opaqueNonWhite = qAlpha(px) > 0 &&
                    !(qRed(px) >= 250 && qGreen(px) >= 250 && qBlue(px) >= 250);
                if (opaqueNonWhite && runStart < 0) {
                    runStart = x;
                } else if (!opaqueNonWhite && runStart >= 0) {
                    region += QRect(runStart, y, x - runStart, 1);
                    runStart = -1;
                }
            }
            if (runStart >= 0)
                region += QRect(runStart, y, w - runStart, 1);
        }
        setMask(region);
    }

    m_date = new QLabel(QStringLiteral("Label1"), this);
    m_date->setGeometry(164, 38, 82, 24);
    m_date->setFont(clockFont(QStringLiteral("幼圆"), 18.0, false, true));
    colorLabel(m_date, QColor(255, 255, 255));

    m_clock = new QLabel(QStringLiteral("Label1"), this);
    m_clock->setGeometry(118, 147, 109, 29);
    m_clock->setFont(clockFont(QStringLiteral("宋体"), 21.75, true));
    colorLabel(m_clock, QColor(255, 255, 255));

    auto *labelStart = new QLabel(QStringLiteral("开始时间"), this);
    labelStart->setGeometry(117, 74, 72, 16);
    labelStart->setFont(clockFont(QStringLiteral("幼圆"), 12.0));
    colorLabel(labelStart, QColor(0, 192, 0));

    auto *labelEnd = new QLabel(QStringLiteral("停止时间"), this);
    labelEnd->setGeometry(260, 74, 72, 16);
    labelEnd->setFont(clockFont(QStringLiteral("幼圆"), 12.0));
    colorLabel(labelEnd, QColor(255, 0, 0));

    m_startTime = new QLabel(QStringLiteral("00:00:00(000)"), this);
    m_startTime->setGeometry(116, 93, 112, 16);
    m_startTime->setFont(clockFont(QStringLiteral("宋体"), 12.0));
    colorLabel(m_startTime, QColor(0, 192, 0));

    m_stopTime = new QLabel(QStringLiteral("00:00:00(000)"), this);
    m_stopTime->setGeometry(259, 93, 112, 16);
    m_stopTime->setFont(clockFont(QStringLiteral("宋体"), 12.0));
    colorLabel(m_stopTime, QColor(255, 0, 0));

    auto *labelDuration = new QLabel(QStringLiteral("时长："), this);
    labelDuration->setGeometry(117, 119, 56, 16);
    labelDuration->setFont(clockFont(QStringLiteral("幼圆"), 12.0));
    colorLabel(labelDuration, QColor(255, 255, 255));

    m_duration = new QLabel(QStringLiteral("0小时0分钟0秒钟0毫秒"), this);
    m_duration->setGeometry(167, 121, 168, 16);
    m_duration->setFont(clockFont(QStringLiteral("宋体"), 12.0));
    colorLabel(m_duration, QColor(255, 255, 255));

    auto *closeBtn = new QPushButton(QStringLiteral("关闭"), this);
    closeBtn->setGeometry(356, 38, 40, 24);
    closeBtn->setFont(clockFont(QStringLiteral("新宋体"), 9.0));
    styleButton(closeBtn, QColor(255, 0, 0));
    connect(closeBtn, &QPushButton::clicked, this, &ClockDialog::close);

    m_countBtn = new QPushButton(QStringLiteral("开始"), this);
    m_countBtn->setGeometry(302, 189, 40, 24);
    m_countBtn->setFont(clockFont(QStringLiteral("新宋体"), 9.0));
    styleButton(m_countBtn, QColor(0, 192, 0));
    connect(m_countBtn, &QPushButton::clicked, this, &ClockDialog::toggleCounting);

    auto *resetBtn = new QPushButton(QStringLiteral("复位"), this);
    resetBtn->setGeometry(356, 189, 40, 24);
    resetBtn->setFont(clockFont(QStringLiteral("新宋体"), 9.0));
    styleButton(resetBtn, QColor(0, 192, 0));
    connect(resetBtn, &QPushButton::clicked, this, &ClockDialog::resetCount);

    m_topBtn = new QPushButton(QStringLiteral("窗口置顶"), this);
    m_topBtn->setGeometry(101, 189, 66, 24);
    m_topBtn->setFont(clockFont(QStringLiteral("新宋体"), 9.0));
    styleButton(m_topBtn, QColor(0, 192, 0));
    connect(m_topBtn, &QPushButton::clicked, this, &ClockDialog::toggleTopMost);

    m_timer = new QTimer(this);
    m_timer->setInterval(100);
    connect(m_timer, &QTimer::timeout, this, &ClockDialog::tick);
    m_timer->start();
    tick();
}

void ClockDialog::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    if (!m_background.isNull()) {
        painter.drawPixmap(0, 0, m_background);
        if (m_background.height() < height())
            painter.drawPixmap(0, m_background.height(), m_background);
    }
}

void ClockDialog::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
    }
    QDialog::mousePressEvent(event);
}

void ClockDialog::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_dragOffset);
        return;
    }
    QDialog::mouseMoveEvent(event);
}

void ClockDialog::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragging = false;
    QDialog::mouseReleaseEvent(event);
}

void ClockDialog::tick()
{
    const QDateTime now = QDateTime::currentDateTime();
    m_date->setText(now.toString(QStringLiteral("yyyy-MM-dd ")));
    m_clock->setText(now.toString(QStringLiteral("HH:mm:ss(zzz)")));
    if (m_date->sizeHint().width() > m_date->width())
        m_date->resize(m_date->sizeHint().width(), 24);
    if (m_clock->sizeHint().width() > m_clock->width())
        m_clock->resize(m_clock->sizeHint().width(), m_clock->height());
}

void ClockDialog::toggleCounting()
{
    if (!m_running) {
        m_startTime->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss(zzz)")));
        m_elapsed.start();
        m_running = true;
        m_countBtn->setText(QStringLiteral("停止"));
    } else {
        m_running = false;
        m_stopTime->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss(zzz)")));
        m_duration->setText(formatDuration(m_elapsed.elapsed()));
        m_countBtn->setText(QStringLiteral("开始"));
    }
}

void ClockDialog::resetCount()
{
    m_running = false;
    m_countBtn->setText(QStringLiteral("开始"));
    m_startTime->setText(QStringLiteral("00:00:00(000)"));
    m_stopTime->setText(QStringLiteral("00:00:00(000)"));
    m_duration->setText(QStringLiteral("0小时0分钟0秒钟0毫秒"));
}

void ClockDialog::toggleTopMost()
{
    const bool on = !(windowFlags() & Qt::WindowStaysOnTopHint);
    setWindowFlag(Qt::WindowStaysOnTopHint, on);
    m_topBtn->setText(on ? QStringLiteral("取消置顶") : QStringLiteral("窗口置顶"));
    show();
}
