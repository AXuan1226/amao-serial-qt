#include "mainwindow.h"

#include "advanceddialog.h"
#include "checksumdialog.h"
#include "clockdialog.h"
#include "textdialog.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTextCharFormat>
#include <QTextCodec>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextOption>
#include <QTimer>
#include <QUrl>

namespace {

constexpr int kBaseWidth = 959;
constexpr int kBaseHeight = 585;

double vbVal(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("^\\s*([+-]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?)"));
    const QRegularExpressionMatch match = re.match(text);
    if (!match.hasMatch())
        return 0.0;
    return match.captured(1).toDouble();
}

int vbValInt(const QString &text)
{
    return qRound(vbVal(text));
}

QFont makeFont(const QString &family, double pointSize, bool bold = false, bool italic = false)
{
    QFont f(family);
    f.setPointSizeF(pointSize);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

void setLabelColor(QLabel *label, const QColor &color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, color);
    label->setPalette(p);
}

void setButtonColors(QAbstractButton *button, const QColor &background, const QColor &foreground)
{
    QPalette p = button->palette();
    p.setColor(QPalette::Button, background);
    p.setColor(QPalette::ButtonText, foreground);
    button->setPalette(p);
}

void setButtonBackground(QAbstractButton *button, const QColor &background)
{
    QPalette p = button->palette();
    p.setColor(QPalette::Button, background);
    button->setPalette(p);
}

void setButtonForeground(QAbstractButton *button, const QColor &foreground)
{
    QPalette p = button->palette();
    p.setColor(QPalette::ButtonText, foreground);
    button->setPalette(p);
}

void setLineEditColors(QLineEdit *edit, const QColor &background, const QColor &foreground)
{
    QPalette p = edit->palette();
    for (QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        p.setColor(group, QPalette::Base, background);
        p.setColor(group, QPalette::Text, foreground);
    }
    edit->setPalette(p);
}

QString formatHexSpacedUpper(const QByteArray &data)
{
    QString result;
    for (int i = 0; i < data.size(); ++i) {
        if (i)
            result += QLatin1Char(' ');
        result += QString::number(static_cast<quint8>(data.at(i)), 16)
                      .rightJustified(2, QLatin1Char('0')).toUpper();
    }
    return result;
}

QString defaultSavePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (dir.isEmpty())
        dir = QDir::homePath();
    return QDir::toNativeSeparators(QDir(dir).filePath(QStringLiteral("amao_serial_data.txt")));
}

QString decodeTextBytes(const QByteArray &bytes)
{
    QTextCodec *utf8 = QTextCodec::codecForName("UTF-8");
    if (utf8) {
        QTextCodec::ConverterState state;
        const QString text = utf8->toUnicode(bytes.constData(), bytes.size(), &state);
        if (state.invalidChars == 0)
            return text.startsWith(QChar(0xFEFF)) ? text.mid(1) : text;
    }
    return decodeGb2312(bytes);
}

bool regBool(const QSettings &settings, const QString &key, bool defaultValue)
{
    if (!settings.contains(key))
        return defaultValue;
    const QString s = settings.value(key).toString().trimmed();
    if (s.compare(QStringLiteral("True"), Qt::CaseInsensitive) == 0 || s == QStringLiteral("1"))
        return true;
    if (s.compare(QStringLiteral("False"), Qt::CaseInsensitive) == 0 || s == QStringLiteral("0"))
        return false;
    return settings.value(key).toBool();
}

QString checksumMethodSuffix(ChecksumType method)
{
    switch (method) {
    case ChecksumType::Sum: return QStringLiteral("Sum");
    case ChecksumType::Crc8: return QStringLiteral("CRC8");
    case ChecksumType::Crc16Modbus: return QStringLiteral("CRC16");
    case ChecksumType::Crc32: return QStringLiteral("CRC32");
    }
    return QStringLiteral("Sum");
}

QString checksumMethodFromRegistry(const QSettings &reg, int area)
{
    const QString suffix = QString::number(area + 1);
    if (regBool(reg, QStringLiteral("rdbCRC16_") + suffix, false))
        return QStringLiteral("CRC16");
    if (regBool(reg, QStringLiteral("rdbCRC8_") + suffix, false))
        return QStringLiteral("CRC8");
    if (regBool(reg, QStringLiteral("rdbCRC32_") + suffix, false))
        return QStringLiteral("CRC32");
    if (regBool(reg, QStringLiteral("rdbSum") + suffix, false))
        return QStringLiteral("Sum");
    return QString();
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("阿猫串口V2.0（Qt 重构版） - 基于阿猫原创作品"));
    setWindowIcon(QIcon(QStringLiteral(":/resources/app.ico")));
    resize(kBaseWidth, kBaseHeight);
    setMinimumSize(kBaseWidth, kBaseHeight);

    m_serial = new QSerialPort(this);
    m_rxTimer = new QTimer(this);
    m_rxTimer->setSingleShot(true);
    connect(m_rxTimer, &QTimer::timeout, this, &MainWindow::processPendingReceive);

    buildUi();
    loadSettings();
    connectSignals();
    syncUiState();
    m_display->setFocus(Qt::OtherFocusReason);

    if (QScreen *screen = QApplication::primaryScreen()) {
        const QRect ag = screen->availableGeometry();
        move(ag.center().x() - width() / 2, ag.center().y() - height() / 2);
    }
}

MainWindow::~MainWindow()
{
    if (m_serial && m_serial->isOpen())
        m_serial->close();
}

void MainWindow::place(QWidget *w, int x, int y, int ww, int hh,
                       bool left, bool top, bool right, bool bottom)
{
    w->setGeometry(x, y, ww, hh);
    if (w->parentWidget() == m_central) {
        AnchorEntry e;
        e.widget = w;
        e.base = QRect(x, y, ww, hh);
        e.left = left;
        e.top = top;
        e.right = right;
        e.bottom = bottom;
        m_anchors.append(e);
    }
}

void MainWindow::layoutAnchors()
{
    if (!m_central)
        return;
    const int dw = m_central->width() - kBaseWidth;
    const int dh = m_central->height() - kBaseHeight;
    for (const AnchorEntry &e : m_anchors) {
        if (!e.widget)
            continue;
        int x = e.base.x();
        int y = e.base.y();
        int w = e.base.width();
        int h = e.base.height();
        if (e.left && e.right)
            w += dw;
        else if (e.right)
            x += dw;
        if (e.top && e.bottom)
            h += dh;
        else if (e.bottom)
            y += dh;
        e.widget->setGeometry(x, y, w, h);
    }
}

void MainWindow::buildUi()
{
    m_central = new QWidget(this);
    QPalette cp = m_central->palette();
    cp.setColor(QPalette::Window, QColor(0, 192, 192));
    m_central->setPalette(cp);
    m_central->setAutoFillBackground(true);
    m_central->installEventFilter(this);
    setCentralWidget(m_central);

    buildSerialGroup();
    buildChecksumGroup();
    buildDataGroup();
    buildDisplay();
    buildSendAreas();
    buildBottomRow();

    // Shortcuts matching the original form.
    auto addShortcut = [this](const QKeySequence &sequence, auto fn) {
        auto *shortcut = new QShortcut(sequence, this);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, this, fn);
    };
    addShortcut(QKeySequence(QStringLiteral("Ctrl+1")), [this] { requestSend(0); });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+2")), [this] { requestSend(1); });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+3")), [this] { requestSend(2); });
    addShortcut(QKeySequence(QStringLiteral("Alt+1")), [this] { m_areas[0].input->clear(); });
    addShortcut(QKeySequence(QStringLiteral("Alt+2")), [this] { m_areas[1].input->clear(); });
    addShortcut(QKeySequence(QStringLiteral("Alt+3")), [this] { m_areas[2].input->clear(); });
    addShortcut(QKeySequence(QStringLiteral("Ctrl+S")), [this] { saveDisplayAs(); });
    addShortcut(QKeySequence(QStringLiteral("Alt+C")), [this] { clearAll(); });
    addShortcut(QKeySequence(Qt::Key_F2), [this] { togglePause(); });
    addShortcut(QKeySequence(Qt::Key_F3), [this] { openChecksumDialog(); });
}

void MainWindow::buildSerialGroup()
{
    auto *group = new QGroupBox(QStringLiteral("COM源设置"), m_central);
    place(group, 13, 10, 117, 161);

    auto *label1 = new QLabel(QStringLiteral("COM口"), group);
    label1->setGeometry(7, 20, 35, 12);
    m_portCombo = new QComboBox(group);
    m_portCombo->setGeometry(49, 15, 64, 20);
    for (int i = 1; i <= 20; ++i)
        m_portCombo->addItem(QStringLiteral("COM%1").arg(i));

    auto *label2 = new QLabel(QStringLiteral("波特率"), group);
    label2->setGeometry(6, 42, 41, 12);
    m_baudCombo = new QComboBox(group);
    m_baudCombo->setGeometry(49, 37, 64, 20);
    m_baudCombo->addItems({QStringLiteral("110"), QStringLiteral("300"), QStringLiteral("600"),
                           QStringLiteral("1200"), QStringLiteral("2400"), QStringLiteral("4800"),
                           QStringLiteral("9600"), QStringLiteral("14400"), QStringLiteral("28800"),
                           QStringLiteral("19200"), QStringLiteral("38400"), QStringLiteral("56000"),
                           QStringLiteral("57600"), QStringLiteral("115200"), QStringLiteral("230400"),
                           QStringLiteral("460800"), QStringLiteral("921600")});
    m_baudCombo->setCurrentIndex(6);

    auto *label3 = new QLabel(QStringLiteral("数据位"), group);
    label3->setGeometry(6, 64, 41, 12);
    m_dataBitsCombo = new QComboBox(group);
    m_dataBitsCombo->setGeometry(49, 59, 64, 20);
    m_dataBitsCombo->addItems({QStringLiteral("8"), QStringLiteral("7"),
                               QStringLiteral("6"), QStringLiteral("5")});

    auto *label4 = new QLabel(QStringLiteral("校验位"), group);
    label4->setGeometry(6, 86, 41, 12);
    m_parityCombo = new QComboBox(group);
    m_parityCombo->setGeometry(49, 81, 64, 20);
    m_parityCombo->addItem(QStringLiteral("0"), static_cast<int>(QSerialPort::NoParity));
    m_parityCombo->addItem(QStringLiteral("1"), static_cast<int>(QSerialPort::OddParity));
    m_parityCombo->addItem(QStringLiteral("2"), static_cast<int>(QSerialPort::EvenParity));

    auto *label5 = new QLabel(QStringLiteral("停止位"), group);
    label5->setGeometry(6, 108, 41, 12);
    m_stopBitsCombo = new QComboBox(group);
    m_stopBitsCombo->setGeometry(49, 103, 64, 20);
    m_stopBitsCombo->addItem(QStringLiteral("1"), static_cast<int>(QSerialPort::OneStop));
    m_stopBitsCombo->addItem(QStringLiteral("1.5"), static_cast<int>(QSerialPort::OneAndHalfStop));
    m_stopBitsCombo->addItem(QStringLiteral("2"), static_cast<int>(QSerialPort::TwoStop));

    m_openBtn = new QPushButton(QStringLiteral("打开串口"), group);
    m_openBtn->setGeometry(46, 127, 67, 26);

    m_statusDot = new QLabel(QStringLiteral("●"), group);
    m_statusDot->setGeometry(4, 117, 39, 41);
    m_statusDot->setFont(makeFont(QStringLiteral("微软雅黑"), 24.0));
    setLabelColor(m_statusDot, Qt::black);

    m_exitBtn = new QPushButton(QStringLiteral("退出"), m_central);
    place(m_exitBtn, 13, 177, 42, 23);
    m_aboutBtn = new QPushButton(QStringLiteral("关于软件"), m_central);
    place(m_aboutBtn, 60, 177, 70, 23);
    m_advancedBtn = new QPushButton(QStringLiteral("高级"), m_central);
    place(m_advancedBtn, 13, 206, 42, 23);
    m_clockBtn = new QPushButton(QStringLiteral("辅助时钟"), m_central);
    place(m_clockBtn, 60, 206, 70, 23);
    m_clockBtn->setFont(makeFont(QStringLiteral("宋体"), 9.0));
    setButtonColors(m_clockBtn, QColor(0, 0, 0), QColor(255, 0, 0));
}

void MainWindow::buildChecksumGroup()
{
    auto *group = new QGroupBox(QStringLiteral("发送区校验"), m_central);
    place(group, 12, 237, 115, 157);

    m_parityLowByte = new QRadioButton(QStringLiteral("仅低字节"), group);
    m_parityLowByte->setGeometry(7, 16, 71, 16);
    m_parityLowByte->setChecked(true);
    m_parityLowHigh = new QRadioButton(QStringLiteral("低高"), group);
    m_parityLowHigh->setGeometry(7, 33, 47, 16);
    m_parityHighLow = new QRadioButton(QStringLiteral("高低"), group);
    m_parityHighLow->setGeometry(58, 33, 47, 16);

    for (int i = 0; i < 3; ++i) {
        m_areas[i].checksumBtn = new QPushButton(QStringLiteral("发送%1 Sum").arg(i + 1), group);
        m_areas[i].checksumBtn->setGeometry(7, 52 + i * 25, 93, 23);
    }

    m_moreParityBtn = new QPushButton(QStringLiteral("更多校验类型"), group);
    m_moreParityBtn->setGeometry(7, 127, 93, 23);
    setButtonColors(m_moreParityBtn, QColor(255, 128, 0), Qt::black);
}

void MainWindow::buildDataGroup()
{
    auto *group = new QGroupBox(QStringLiteral("数据区"), m_central);
    place(group, 141, 10, 114, 384);

    m_pauseBtn = new QPushButton(QStringLiteral("暂停显示"), group);
    m_pauseBtn->setGeometry(5, 15, 103, 28);

    auto *label19 = new QLabel(QStringLiteral("收帧数"), group);
    label19->setGeometry(3, 46, 41, 12);
    m_frameCountLabel = new QLabel(QStringLiteral("0"), group);
    m_frameCountLabel->setGeometry(42, 46, 11, 12);

    auto *label18 = new QLabel(QStringLiteral("收字节"), group);
    label18->setGeometry(3, 60, 41, 12);
    m_byteCountLabel = new QLabel(QStringLiteral("0"), group);
    m_byteCountLabel->setGeometry(42, 60, 11, 12);

    auto *label6 = new QLabel(QStringLiteral("发帧数"), group);
    label6->setGeometry(3, 74, 41, 12);
    m_sendFrameLabel = new QLabel(QStringLiteral("0"), group);
    m_sendFrameLabel->setGeometry(42, 75, 11, 12);

    auto *label9 = new QLabel(QStringLiteral("发字节"), group);
    label9->setGeometry(3, 89, 41, 12);
    m_sendByteLabel = new QLabel(QStringLiteral("0"), group);
    m_sendByteLabel->setGeometry(42, 90, 11, 12);

    m_clearDataBtn = new QPushButton(QStringLiteral("清空接收"), group);
    m_clearDataBtn->setGeometry(5, 104, 103, 22);

    m_clearCountBtn = new QPushButton(QStringLiteral("清零计数"), group);
    m_clearCountBtn->setGeometry(5, 129, 103, 21);

    m_autoClearCheck = new QCheckBox(QStringLiteral("自动清空接收"), group);
    m_autoClearCheck->setGeometry(5, 153, 96, 16);
    m_autoClearCheck->setChecked(true);

    auto *label17 = new QLabel(QStringLiteral("过滤帧关键字"), group);
    label17->setGeometry(4, 171, 77, 12);
    m_filterEdit = new QLineEdit(group);
    m_filterEdit->setGeometry(6, 188, 102, 21);
    m_clearFilterBtn = new QPushButton(QStringLiteral("清"), group);
    m_clearFilterBtn->setGeometry(83, 168, 25, 20);

    m_syncHighlightCheck = new QCheckBox(QStringLiteral("高亮接收关键字"), group);
    m_syncHighlightCheck->setGeometry(6, 211, 108, 16);
    m_syncHighlightCheck->setChecked(true);
    QPalette shPalette = m_syncHighlightCheck->palette();
    shPalette.setColor(QPalette::WindowText, QColor(192, 0, 0));
    m_syncHighlightCheck->setPalette(shPalette);

    m_findBtn = new QPushButton(QStringLiteral("查找关键字"), group);
    m_findBtn->setGeometry(6, 227, 102, 23);
    m_findBtn->setFont(makeFont(QStringLiteral("宋体"), 9.0));
    setButtonColors(m_findBtn, QColor(0, 192, 0), QColor(255, 255, 255));

    m_saveBtn = new QPushButton(QStringLiteral("保存数据"), group);
    m_saveBtn->setGeometry(6, 251, 102, 27);
    m_saveBtn->setFont(makeFont(QStringLiteral("宋体"), 9.0, true));

    m_changeSavePathBtn = new QPushButton(QStringLiteral("更改保存路径"), group);
    m_changeSavePathBtn->setGeometry(6, 280, 102, 23);

    m_savePathEdit = new QLineEdit(group);
    m_savePathEdit->setGeometry(6, 305, 102, 21);
    m_savePathEdit->setText(defaultSavePath());
    m_savePathEdit->setCursorPosition(0);

    m_hexRecvBtn = new QPushButton(QStringLiteral("当前接收\n十六进制"), group);
    m_hexRecvBtn->setGeometry(6, 331, 102, 47);
    m_hexRecvBtn->setFont(makeFont(QStringLiteral("华文中宋"), 10.5, true));
    setButtonColors(m_hexRecvBtn, QColor(0, 0, 0), QColor(255, 0, 0));
}

void MainWindow::buildDisplay()
{
    m_display = new QTextEdit(m_central);
    place(m_display, 259, 18, 685, 376, true, true, true, true);
    m_display->setReadOnly(true);
    m_display->setAcceptRichText(false);
    m_display->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    m_display->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QPalette dp = m_display->palette();
    dp.setColor(QPalette::Base, QColor(255, 255, 192));
    dp.setColor(QPalette::Text, QColor(0, 0, 255));
    m_display->setPalette(dp);

    m_linkLabel1 = new QLabel(QStringLiteral("基于阿猫原创作品重构"), m_central);
    place(m_linkLabel1, 266, 3, 209, 12);
    setLabelColor(m_linkLabel1, QColor(128, 0, 0));

    m_linkLabel2 = new QLabel(QStringLiteral("原作者：阿猫"), m_central);
    place(m_linkLabel2, 517, 3, 263, 12);
    setLabelColor(m_linkLabel2, QColor(128, 0, 0));

    // Bottom-row display control checkboxes.
    m_autoParityCheck = new QCheckBox(QStringLiteral("自增时发送区自动检验"), m_central);
    place(m_autoParityCheck, 19, 399, 144, 16, true, false, false, true);

    m_hexFormatLabel = new QLabel(QStringLiteral("HEX格式 5a AA"), m_central);
    place(m_hexFormatLabel, 169, 404, 83, 12, true, false, false, true);
    m_hexFormatLabel->setFont(makeFont(QStringLiteral("宋体"), 9.0));

    m_noSendDisplayCheck = new QCheckBox(QStringLiteral("不显示发送"), m_central);
    place(m_noSendDisplayCheck, 259, 403, 84, 16, true, false, false, true);
    m_noDateCheck = new QCheckBox(QStringLiteral("不显示日期"), m_central);
    place(m_noDateCheck, 346, 403, 84, 16, true, false, false, true);
    QPalette dcp = m_noDateCheck->palette();
    dcp.setColor(QPalette::WindowText, Qt::black);
    m_noDateCheck->setPalette(dcp);
    m_noTimeCheck = new QCheckBox(QStringLiteral("不显示时间"), m_central);
    place(m_noTimeCheck, 430, 403, 84, 16, true, false, false, true);
    m_onlyDataCheck = new QCheckBox(QStringLiteral("仅显示数据"), m_central);
    place(m_onlyDataCheck, 516, 403, 84, 16, true, false, false, true);

    m_hintLabel20 = new QLabel(QStringLiteral("自加周期设置"), m_central);
    place(m_hintLabel20, 634, 397, 77, 12, false, false, true, true);
    setLabelColor(m_hintLabel20, Qt::black);
    m_hintLabel20->installEventFilter(this);

    m_hintLabel22 = new QLabel(QStringLiteral("字节底前高后"), m_central);
    place(m_hintLabel22, 634, 413, 77, 12, false, false, true, true);
    setLabelColor(m_hintLabel22, Qt::black);

    const int rx[4] = {716, 775, 834, 893};
    const int ry[4] = {404, 399, 399, 405};
    const QString rtext[4] = {QStringLiteral("1byte"), QStringLiteral("2byte"),
                              QStringLiteral("3byte"), QStringLiteral("4byte")};
    for (int i = 0; i < 4; ++i) {
        m_cycleRadios[i] = new QRadioButton(rtext[i], m_central);
        place(m_cycleRadios[i], rx[i], ry[i], 53, 16, false, false, true, true);
        QPalette rp = m_cycleRadios[i]->palette();
        rp.setColor(QPalette::WindowText, QColor(139, 0, 0));
        m_cycleRadios[i]->setPalette(rp);
    }
    m_cycleRadios[0]->setChecked(true);
}

void MainWindow::buildSendAreas()
{
    auto *group = new QGroupBox(QStringLiteral("发送区设置"), m_central);
    place(group, 13, 418, 242, 140, true, false, false, true);

    const int baseY[3] = {0, 40, 81};
    const int timerY[3] = {19, 59, 101};
    const int labelY[3] = {37, 75, 117};
    const int editY[3] = {34, 73, 114};
    const int msY[3] = {36, 75, 116};
    const int hexY[3] = {18, 58, 99};
    const int sendY[3] = {18, 59, 100};
    const int sendH[3] = {33, 34, 33};
    const int clearH[3] = {33, 34, 33};
    const QString defaults[3] = {QStringLiteral("1000"), QStringLiteral("500"), QStringLiteral("1000")};

    for (int i = 0; i < 3; ++i) {
        SendArea &a = m_areas[i];
        a.timerCheck = new QCheckBox(QStringLiteral("定时"), group);
        a.timerCheck->setGeometry(6, timerY[i], 48, 16);

        auto *periodLabel = new QLabel(QStringLiteral("发送周期"), group);
        periodLabel->setGeometry(4, labelY[i], 53, 12);

        a.timerEdit = new QLineEdit(group);
        a.timerEdit->setGeometry(58, editY[i], 50, 16);
        a.timerEdit->setText(defaults[i]);

        auto *msLabel = new QLabel(QStringLiteral("ms"), group);
        msLabel->setGeometry(110, msY[i], 17, 12);

        a.hexCheck = new QCheckBox(QStringLiteral("十六进制"), group);
        a.hexCheck->setGeometry(57, hexY[i], 72, 16);
        a.hexCheck->setChecked(true);

        a.clearBtn = new QPushButton(QStringLiteral("清空"), group);
        a.clearBtn->setGeometry(130, sendY[i], 42, clearH[i]);

        a.sendBtn = new QPushButton(QStringLiteral("发送%1").arg(i + 1), group);
        a.sendBtn->setGeometry(173, sendY[i], 58, sendH[i]);
    }

    const int inputY[3] = {428, 471, 514};
    for (int i = 0; i < 3; ++i) {
        SendArea &a = m_areas[i];
        a.input = new QPlainTextEdit(m_central);
        place(a.input, 259, inputY[i], 532, 41, true, false, true, true);
        a.input->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
        a.input->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        a.input->setTabChangesFocus(true);
        a.timer = new QTimer(this);
        a.timer->setInterval(vbValInt(a.timerEdit->text()));
    }

    const int openY[3] = {427, 473, 516};
    const int openH[3] = {41, 39, 20};
    const QString openText[3] = {QStringLiteral("打开"), QStringLiteral("打开"), QStringLiteral("路径")};
    for (int i = 0; i < 3; ++i) {
        SendArea &a = m_areas[i];
        a.openFileBtn = new QPushButton(openText[i], m_central);
        place(a.openFileBtn, 898, openY[i], 48, openH[i], false, false, true, true);
        a.openFileBtn->setFont(makeFont(QStringLiteral("宋体"), 9.0, true));
        if (i == 2)
            setButtonColors(a.openFileBtn, QColor(128, 0, 0), QColor(255, 255, 255));
        else
            setButtonColors(a.openFileBtn, QColor(240, 240, 240), Qt::black);
    }

    m_realTimeCheck = new QCheckBox(QStringLiteral("实时"), m_central);
    place(m_realTimeCheck, 898, 539, 48, 16, false, false, true, true);

    auto *autoGroup = new QGroupBox(QStringLiteral("发送后值自加"), m_central);
    place(autoGroup, 797, 418, 95, 136, false, false, true, true);

    auto *label10 = new QLabel(QStringLiteral("起始字节n"), autoGroup);
    label10->setGeometry(3, 58, 59, 12);
    auto *label23 = new QLabel(QStringLiteral("起始字节n"), autoGroup);
    label23->setGeometry(3, 98, 59, 12);
    auto *lblNum = new QLabel(QStringLiteral("1"), autoGroup);
    lblNum->setGeometry(42, 16, 11, 12);
    QPalette np = lblNum->palette();
    np.setColor(QPalette::WindowText, QColor(192, 0, 192));
    lblNum->setPalette(np);

    const int startY[3] = {14, 56, 96};
    const int valueY[3] = {32, 74, 114};
    const int checkY[3] = {33, 75, 115};
    for (int j = 0; j < 3; ++j) {
        const int i = j;
        SendArea &a = m_areas[i];
        a.startEdit = new QLineEdit(autoGroup);
        a.startEdit->setGeometry(62, startY[j], 29, 16);
        a.startEdit->setText(QStringLiteral("1"));
        setLineEditColors(a.startEdit, QColor(0, 0, 0), QColor(0, 192, 0));

        a.stepEdit = new QLineEdit(autoGroup);
        a.stepEdit->setGeometry(62, valueY[j], 29, 16);
        a.stepEdit->setText(QStringLiteral("1"));
        a.stepEdit->setEnabled(false);
        setLineEditColors(a.stepEdit, QColor(0, 0, 0), QColor(255, 0, 0));

        a.autoAddCheck = new QCheckBox(QStringLiteral("步长值"), autoGroup);
        a.autoAddCheck->setGeometry(5, checkY[j], 60, 16);
    }

    m_hintLabel21 = new QLabel(QStringLiteral("起始字节n"), m_central);
    place(m_hintLabel21, 800, 434, 59, 12, false, false, true, true);
    setLabelColor(m_hintLabel21, Qt::black);
    m_hintLabel21->installEventFilter(this);
    m_hintLabel21->raise();
}

void MainWindow::buildBottomRow()
{
    m_topMostBtn = new QPushButton(QStringLiteral("活"), m_central);
    place(m_topMostBtn, 2, 560, 27, 23, true, false, false, true);
    setButtonColors(m_topMostBtn, QColor(0, 192, 0), QColor(255, 255, 255));

    m_informLabel = new QLabel(QStringLiteral("Ready."), m_central);
    place(m_informLabel, 35, 569, 41, 12, true, false, false, true);

}

void MainWindow::connectSignals()
{
    connect(m_serial, &QSerialPort::readyRead, this, &MainWindow::onReadyRead);
    connect(m_serial, &QSerialPort::errorOccurred, this, &MainWindow::onSerialError);
    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::toggleSerial);
    connect(m_portCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSerialConfigChanged);
    connect(m_baudCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSerialConfigChanged);
    connect(m_dataBitsCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSerialConfigChanged);
    connect(m_parityCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSerialConfigChanged);
    connect(m_stopBitsCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onSerialConfigChanged);

    connect(m_exitBtn, &QPushButton::clicked, this, &MainWindow::close);
    connect(m_aboutBtn, &QPushButton::clicked, this, [this] { showAboutDialog(this); });
    connect(m_advancedBtn, &QPushButton::clicked, this, &MainWindow::openAdvancedDialog);
    connect(m_clockBtn, &QPushButton::clicked, this, &MainWindow::openClockDialog);
    connect(m_moreParityBtn, &QPushButton::clicked, this, &MainWindow::openChecksumDialog);

    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::togglePause);
    connect(m_clearDataBtn, &QPushButton::clicked, this, &MainWindow::clearDisplay);
    connect(m_clearCountBtn, &QPushButton::clicked, this, &MainWindow::clearCounters);
    connect(m_clearFilterBtn, &QPushButton::clicked, this, [this] { m_filterEdit->clear(); });
    connect(m_findBtn, &QPushButton::clicked, this, &MainWindow::findNext);
    connect(m_saveBtn, &QPushButton::clicked, this, [this] { setSaving(!m_saving); });
    connect(m_changeSavePathBtn, &QPushButton::clicked, this, &MainWindow::chooseSavePath);
    connect(m_hexRecvBtn, &QPushButton::clicked, this, &MainWindow::toggleHexReceive);
    connect(m_filterEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(m_syncHighlightCheck, &QCheckBox::toggled, this, [this] { updateExtraSelections(); });
    connect(m_onlyDataCheck, &QCheckBox::toggled, this, [this] {
        if (!m_loading)
            syncUiState();
    });
    connect(m_topMostBtn, &QPushButton::clicked, this, &MainWindow::toggleTopMost);
    connect(m_autoParityCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if (!checked || m_loading)
            return;
        QSettings st(QSettings::IniFormat, QSettings::UserScope,
                     QStringLiteral("AmaoSerialQt"), QStringLiteral("AmaoSerialQt"));
        bool noHelp = st.value(QStringLiteral("help/noHelp"), false).toBool();
        if (!noHelp) {
            QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\VB and VBA Program Settings\\SerialPort1\\help"),
                          QSettings::NativeFormat);
            noHelp = regBool(reg, QStringLiteral("chxNoHelp"), false);
        }
        if (noHelp)
            return;
        AutoChecksumHelpDialog dlg(this);
        dlg.exec();
        if (dlg.dontShowAgain()) {
            st.setValue(QStringLiteral("help/noHelp"), true);
            st.sync();
        }
    });

    for (int idx = 0; idx < 3; ++idx) {
        SendArea &a = m_areas[idx];
        connect(a.sendBtn, &QPushButton::clicked, this, [this, idx] { requestSend(idx); });
        connect(a.clearBtn, &QPushButton::clicked, this, [this, idx] { m_areas[idx].input->clear(); });
        connect(a.openFileBtn, &QPushButton::clicked, this, [this, idx] { chooseSendFile(idx); });
        connect(a.hexCheck, &QCheckBox::toggled, this, [this, idx](bool checked) {
            if (!checked && m_areas[idx].autoAddCheck->isChecked())
                m_areas[idx].autoAddCheck->setChecked(false);
            updateSendAreaState(idx);
        });
        connect(a.timerCheck, &QCheckBox::toggled, this, [this, idx] { updateTimerState(idx); });
        connect(a.timerEdit, &QLineEdit::textChanged, this, [this, idx] {
            if (m_loading)
                return;
            SendArea &area = m_areas[idx];
            int value = vbValInt(area.timerEdit->text());
            if (vbVal(area.timerEdit->text()) <= 1.0) {
                value = 1;
                QSignalBlocker blocker(area.timerEdit);
                area.timerEdit->setText(QStringLiteral("1"));
            }
            area.timer->setInterval(value);
        });
        connect(a.autoAddCheck, &QCheckBox::toggled, this, [this, idx](bool checked) {
            SendArea &area = m_areas[idx];
            if (checked && !area.hexCheck->isChecked()) {
                QSignalBlocker blocker(area.autoAddCheck);
                area.autoAddCheck->setChecked(false);
                QMessageBox::information(this, QStringLiteral("错误提示"),
                                         QStringLiteral("只有在十六进制发送情况下才可以进行自加"));
            }
            updateSendAreaState(idx);
        });
        connect(a.startEdit, &QLineEdit::textChanged, this, [this, idx] { updateStartByteClamp(idx); });
        connect(a.checksumBtn, &QPushButton::clicked, this, [this, idx] { appendChecksum(idx); });
        connect(a.timer, &QTimer::timeout, this, [this, idx] {
            if (!m_serial->isOpen())
                return;
            if (!sendArea(idx, true)) {
                if (m_areas[idx].timerCheck->isChecked())
                    m_areas[idx].timerCheck->setChecked(false);
            }
        });
    }
}

bool MainWindow::loadLegacySettings(LoadedSettings &s) const
{
    QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\VB and VBA Program Settings\\SerialPort1\\MySerialStartup"),
                  QSettings::NativeFormat);
    if (reg.allKeys().isEmpty())
        return false;
    QSettings regCrc(QStringLiteral("HKEY_CURRENT_USER\\Software\\VB and VBA Program Settings\\SerialPort1\\crc"),
                     QSettings::NativeFormat);

    s.portIndex = reg.value(QStringLiteral("cbxComName"), 0).toInt();
    s.baudIndex = reg.value(QStringLiteral("cbxBoudRate"), 6).toInt();
    s.dataBitsIndex = reg.value(QStringLiteral("cbxDataBits"), 0).toInt();
    s.parityIndex = reg.value(QStringLiteral("cbxParityBits"), 0).toInt();
    s.stopBitsIndex = reg.value(QStringLiteral("cbxStopBits"), 0).toInt();
    s.hexReceive = true;
    s.noDate = regBool(reg, QStringLiteral("chxCloseDate"), false);
    s.noTime = regBool(reg, QStringLiteral("chxCloseTime"), false);
    s.onlyData = regBool(reg, QStringLiteral("chxOnlyDataDisplay"), false);
    s.noSendDisplay = regBool(reg, QStringLiteral("chxSendDisplay"), false);
    s.autoClear = regBool(reg, QStringLiteral("chxAutoClear"), true);
    s.syncHighlight = true;
    s.autoParity = regBool(reg, QStringLiteral("chxAutoSearchSerial"), false);
    const bool lowByte = regBool(reg, QStringLiteral("rabtnParityLowByte"), true);
    const bool lowHigh = regBool(reg, QStringLiteral("rabtnParitySumHLByte"), false);
    const bool highLow = regBool(reg, QStringLiteral("rabtnParitySumHL"), false);
    Q_UNUSED(lowByte);
    s.order = highLow ? 2 : (lowHigh ? 1 : 0);
    s.savePath = reg.value(QStringLiteral("txtDisplaySavePath")).toString();
    if (s.savePath.isEmpty() || s.savePath.startsWith(QStringLiteral("C:\\Program Files"), Qt::CaseInsensitive))
        s.savePath = defaultSavePath();

    for (int i = 0; i < 3; ++i) {
        const QString n = QString::number(i + 1);
        s.areaHex[i] = regBool(reg, QStringLiteral("chxHexSend") + n, true);
        s.areaTimer[i] = reg.value(QStringLiteral("txtTimerSend") + n, s.areaTimer[i]).toString();
        s.areaInput[i] = reg.value(QStringLiteral("txtSendData") + n, QString()).toString();
        s.areaStart[i] = reg.value(QStringLiteral("txtAutoAddByteNum") + n, QStringLiteral("1")).toString();
        s.areaStep[i] = reg.value(QStringLiteral("txtAutoAddValue") + n, QStringLiteral("1")).toString();
        s.areaAutoAdd[i] = false;
        s.areaFile[i].clear();
        int cycle = 1;
        for (int c = 1; c <= 4; ++c) {
            if (regBool(reg, QStringLiteral("rdbAddCycle%1").arg(c), c == 1)) {
                cycle = c;
                break;
            }
        }
        s.areaCycle[i] = cycle;
        const QString method = checksumMethodFromRegistry(regCrc, i);
        if (method == QStringLiteral("CRC16")) {
            s.areaMethod[i] = ChecksumType::Crc16Modbus;
        } else if (method == QStringLiteral("CRC8")) {
            s.areaMethod[i] = ChecksumType::Crc8;
        } else if (method == QStringLiteral("CRC32")) {
            s.areaMethod[i] = ChecksumType::Crc32;
        } else {
            s.areaMethod[i] = ChecksumType::Sum;
        }
    }
    return true;
}

void MainWindow::loadSettings()
{
    m_loading = true;
    LoadedSettings s;
    s.savePath = defaultSavePath();
    QSettings st(QSettings::IniFormat, QSettings::UserScope,
                 QStringLiteral("AmaoSerialQt"), QStringLiteral("AmaoSerialQt"));
    const bool haveOwn = st.contains(QStringLiteral("serial/portIndex"));
    if (haveOwn) {
        s.portIndex = st.value(QStringLiteral("serial/portIndex"), 0).toInt();
        s.baudIndex = st.value(QStringLiteral("serial/baudIndex"), 6).toInt();
        s.dataBitsIndex = st.value(QStringLiteral("serial/dataBitsIndex"), 0).toInt();
        s.parityIndex = st.value(QStringLiteral("serial/parityIndex"), 0).toInt();
        s.stopBitsIndex = st.value(QStringLiteral("serial/stopBitsIndex"), 0).toInt();
        s.hexReceive = st.value(QStringLiteral("display/hexReceive"), true).toBool();
        s.noDate = st.value(QStringLiteral("display/noDate"), false).toBool();
        s.noTime = st.value(QStringLiteral("display/noTime"), false).toBool();
        s.onlyData = st.value(QStringLiteral("display/onlyData"), false).toBool();
        s.noSendDisplay = st.value(QStringLiteral("display/noSend"), false).toBool();
        s.autoClear = st.value(QStringLiteral("display/autoClear"), true).toBool();
        s.syncHighlight = st.value(QStringLiteral("display/syncHighlight"), true).toBool();
        s.autoParity = st.value(QStringLiteral("display/autoParity"), false).toBool();
        s.order = st.value(QStringLiteral("display/checksumOrder"), 0).toInt();
        s.savePath = st.value(QStringLiteral("display/savePath"), defaultSavePath()).toString();
        s.receiveDelay = st.value(QStringLiteral("advanced/receiveDelay"), 25).toInt();
        for (int i = 0; i < 3; ++i) {
            const QString prefix = QStringLiteral("send/area%1/").arg(i + 1);
            s.areaHex[i] = st.value(prefix + QStringLiteral("hex"), true).toBool();
            s.areaTimer[i] = st.value(prefix + QStringLiteral("timerMs"), s.areaTimer[i]).toString();
            s.areaMethod[i] = static_cast<ChecksumType>(st.value(prefix + QStringLiteral("method"), 0).toInt());
            s.areaAutoAdd[i] = st.value(prefix + QStringLiteral("autoAdd"), false).toBool();
            s.areaStart[i] = st.value(prefix + QStringLiteral("startByte"), QStringLiteral("1")).toString();
            s.areaStep[i] = st.value(prefix + QStringLiteral("step"), QStringLiteral("1")).toString();
            s.areaCycle[i] = st.value(prefix + QStringLiteral("cycle"), 1).toInt();
            s.areaInput[i] = st.value(prefix + QStringLiteral("input"), QString()).toString();
            s.areaFile[i] = st.value(prefix + QStringLiteral("filePath"), QString()).toString();
        }
    } else {
        if (!loadLegacySettings(s)) {
            // Keep defaults prepared in LoadedSettings.
        }
    }
    if (s.savePath.trimmed().isEmpty())
        s.savePath = defaultSavePath();
    applySettings(s);
    m_loading = false;
}

void MainWindow::applySettings(const LoadedSettings &s)
{
    m_portCombo->setCurrentIndex(qBound(0, s.portIndex, m_portCombo->count() - 1));
    m_baudCombo->setCurrentIndex(qBound(0, s.baudIndex, m_baudCombo->count() - 1));
    m_dataBitsCombo->setCurrentIndex(qBound(0, s.dataBitsIndex, m_dataBitsCombo->count() - 1));
    m_parityCombo->setCurrentIndex(qBound(0, s.parityIndex, m_parityCombo->count() - 1));
    m_stopBitsCombo->setCurrentIndex(qBound(0, s.stopBitsIndex, m_stopBitsCombo->count() - 1));

    m_hexReceive = s.hexReceive;
    m_noDateCheck->setChecked(s.noDate);
    m_noTimeCheck->setChecked(s.noTime);
    m_onlyDataCheck->setChecked(s.onlyData);
    m_noSendDisplayCheck->setChecked(s.noSendDisplay);
    m_autoClearCheck->setChecked(s.autoClear);
    m_syncHighlightCheck->setChecked(s.syncHighlight);
    m_autoParityCheck->setChecked(s.autoParity);
    if (s.order == 2)
        m_parityHighLow->setChecked(true);
    else if (s.order == 1)
        m_parityLowHigh->setChecked(true);
    else
        m_parityLowByte->setChecked(true);
    m_savePathEdit->setText(s.savePath);
    m_savePathEdit->setCursorPosition(0);
    m_receiveDelayMs = qBound(1, s.receiveDelay, 5000);

    for (int i = 0; i < 3; ++i) {
        SendArea &a = m_areas[i];
        m_methods[i] = s.areaMethod[i];
        a.hexCheck->setChecked(s.areaHex[i]);
        a.timerEdit->setText(s.areaTimer[i]);
        a.autoAddCheck->setChecked(s.areaHex[i] && s.areaAutoAdd[i]);
        a.startEdit->setText(s.areaStart[i]);
        a.stepEdit->setText(s.areaStep[i]);
        const int cycleIndex = qBound(1, s.areaCycle[i], 4) - 1;
        m_cycleRadios[cycleIndex]->setChecked(true);
        a.input->setPlainText(s.areaInput[i]);
        a.filePath = s.areaFile[i];
        a.timer->setInterval(qMax(1, vbValInt(a.timerEdit->text())));
    }
}

void MainWindow::saveSettings()
{
    QSettings st(QSettings::IniFormat, QSettings::UserScope,
                 QStringLiteral("AmaoSerialQt"), QStringLiteral("AmaoSerialQt"));
    st.setValue(QStringLiteral("serial/portIndex"), m_portCombo->currentIndex());
    st.setValue(QStringLiteral("serial/baudIndex"), m_baudCombo->currentIndex());
    st.setValue(QStringLiteral("serial/dataBitsIndex"), m_dataBitsCombo->currentIndex());
    st.setValue(QStringLiteral("serial/parityIndex"), m_parityCombo->currentIndex());
    st.setValue(QStringLiteral("serial/stopBitsIndex"), m_stopBitsCombo->currentIndex());
    st.setValue(QStringLiteral("display/hexReceive"), m_hexReceive);
    st.setValue(QStringLiteral("display/noDate"), m_noDateCheck->isChecked());
    st.setValue(QStringLiteral("display/noTime"), m_noTimeCheck->isChecked());
    st.setValue(QStringLiteral("display/onlyData"), m_onlyDataCheck->isChecked());
    st.setValue(QStringLiteral("display/noSend"), m_noSendDisplayCheck->isChecked());
    st.setValue(QStringLiteral("display/autoClear"), m_autoClearCheck->isChecked());
    st.setValue(QStringLiteral("display/syncHighlight"), m_syncHighlightCheck->isChecked());
    st.setValue(QStringLiteral("display/autoParity"), m_autoParityCheck->isChecked());
    st.setValue(QStringLiteral("display/checksumOrder"), static_cast<int>(currentOrder()));
    st.setValue(QStringLiteral("display/savePath"), m_savePathEdit->text());
    st.setValue(QStringLiteral("advanced/receiveDelay"), m_receiveDelayMs);
    for (int i = 0; i < 3; ++i) {
        const SendArea &a = m_areas[i];
        const QString prefix = QStringLiteral("send/area%1/").arg(i + 1);
        st.setValue(prefix + QStringLiteral("hex"), a.hexCheck->isChecked());
        st.setValue(prefix + QStringLiteral("timerMs"), a.timerEdit->text());
        st.setValue(prefix + QStringLiteral("method"), static_cast<int>(m_methods[i]));
        st.setValue(prefix + QStringLiteral("autoAdd"), a.autoAddCheck->isChecked());
        st.setValue(prefix + QStringLiteral("startByte"), a.startEdit->text());
        st.setValue(prefix + QStringLiteral("step"), a.stepEdit->text());
        int cycle = 1;
        for (int c = 0; c < 4; ++c) {
            if (m_cycleRadios[c]->isChecked()) {
                cycle = c + 1;
                break;
            }
        }
        st.setValue(prefix + QStringLiteral("cycle"), cycle);
        st.setValue(prefix + QStringLiteral("input"), a.input->toPlainText());
        st.setValue(prefix + QStringLiteral("filePath"), a.filePath);
    }
    st.sync();
}

void MainWindow::syncUiState()
{
    if (m_hexRecvBtn) {
        if (m_hexReceive) {
            m_hexRecvBtn->setText(QStringLiteral("当前接收\n十六进制"));
            setButtonColors(m_hexRecvBtn, QColor(0, 0, 0), QColor(255, 0, 0));
        } else {
            m_hexRecvBtn->setText(QStringLiteral("当前接收\n普通字符"));
            setButtonColors(m_hexRecvBtn, QColor(0, 0, 0), QColor(255, 255, 255));
        }
    }
    const bool onlyData = m_onlyDataCheck->isChecked();
    m_noDateCheck->setEnabled(!onlyData);
    m_noTimeCheck->setEnabled(!onlyData);
    updateSaveUi();
    updateSerialUi();
    updateChecksumButtons();
    updateCounters();
    for (int i = 0; i < 3; ++i) {
        updateSendAreaState(i);
        m_areas[i].timer->setInterval(qMax(1, vbValInt(m_areas[i].timerEdit->text())));
    }
}

void MainWindow::updateChecksumButtons()
{
    for (int i = 0; i < 3; ++i)
        m_areas[i].checksumBtn->setText(QStringLiteral("发送%1 %2").arg(i + 1).arg(checksumMethodSuffix(m_methods[i])));
}

ChecksumType MainWindow::currentMethod(int index) const
{
    return m_methods[index];
}

ChecksumOrder MainWindow::currentOrder() const
{
    if (m_parityHighLow->isChecked())
        return ChecksumOrder::HighLow;
    if (m_parityLowHigh->isChecked())
        return ChecksumOrder::LowHigh;
    return ChecksumOrder::LowByteOnly;
}

void MainWindow::toggleSerial()
{
    if (m_serial->isOpen()) {
        m_serial->close();
        m_initialClosedUi = false;
        updateSerialUi();
        return;
    }
    m_serial->setPortName(m_portCombo->currentText());
    m_serial->setBaudRate(m_baudCombo->currentText().toInt());
    m_serial->setDataBits(static_cast<QSerialPort::DataBits>(m_dataBitsCombo->currentText().toInt()));
    m_serial->setParity(static_cast<QSerialPort::Parity>(m_parityCombo->currentData().toInt()));
    m_serial->setStopBits(static_cast<QSerialPort::StopBits>(m_stopBitsCombo->currentData().toInt()));
    m_serial->setFlowControl(QSerialPort::NoFlowControl);
    m_handlingSerialOpen = true;
    const bool opened = m_serial->open(QIODevice::ReadWrite);
    m_handlingSerialOpen = false;
    if (!opened) {
        QMessageBox::warning(this, QStringLiteral("错误提示"), m_serial->errorString());
        m_initialClosedUi = false;
        updateSerialUi();
        return;
    }
    m_serial->clear();
    updateSerialUi();
}

void MainWindow::onSerialConfigChanged()
{
    if (m_loading)
        return;
    if (m_serial && m_serial->isOpen()) {
        m_serial->close();
        m_initialClosedUi = false;
        updateSerialUi();
    }
}

void MainWindow::onSerialError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError || !m_serial || m_handlingSerialOpen)
        return;
    const QString message = m_serial->errorString();
    if (error == QSerialPort::ResourceError || error == QSerialPort::DeviceNotFoundError ||
        error == QSerialPort::PermissionError) {
        if (m_serial->isOpen())
            m_serial->close();
        m_initialClosedUi = false;
        updateSerialUi();
        QMessageBox::warning(this, QStringLiteral("错误提示"), message);
    } else if (m_informLabel) {
        m_informLabel->setText(message);
    }
}

void MainWindow::updateSerialUi()
{
    if (!m_openBtn)
        return;
    const bool open = m_serial && m_serial->isOpen();
    if (open) {
        m_openBtn->setText(QStringLiteral("关闭串口"));
        setButtonColors(m_openBtn, QColor(0, 128, 0), QColor(255, 255, 255));
        setLabelColor(m_statusDot, QColor(255, 165, 0));
    } else {
        m_openBtn->setText(QStringLiteral("打开串口"));
        setButtonColors(m_openBtn, m_initialClosedUi ? QColor(240, 240, 240) : QColor(245, 245, 245), Qt::black);
        setLabelColor(m_statusDot, Qt::black);
    }
    updatePauseUi();
}

void MainWindow::updatePauseUi()
{
    if (!m_pauseBtn)
        return;
    if (m_paused) {
        m_pauseBtn->setText(QStringLiteral("继续显示"));
        setButtonColors(m_pauseBtn, QColor(255, 69, 0), Qt::black);
    } else {
        m_pauseBtn->setText(QStringLiteral("暂停显示"));
        if (m_serial && m_serial->isOpen())
            setButtonColors(m_pauseBtn, QColor(255, 215, 0), Qt::black);
        else
            setButtonColors(m_pauseBtn, QColor(240, 240, 240), Qt::black);
    }
}

void MainWindow::onReadyRead()
{
    const QByteArray data = m_serial->readAll();
    if (data.isEmpty())
        return;
    m_pendingRx.append(data);
    if (m_statusDot)
        setLabelColor(m_statusDot, QColor(0, 128, 0));
    if (!m_rxTimer->isActive())
        m_rxTimer->start(qMax(1, m_receiveDelayMs));
}

void MainWindow::processPendingReceive()
{
    if (m_serial && m_serial->isOpen() && m_statusDot)
        setLabelColor(m_statusDot, QColor(255, 165, 0));
    if (m_pendingRx.isEmpty())
        return;
    const QByteArray data = m_pendingRx;
    m_pendingRx.clear();
    const int byteCount = data.size();
    ++m_recvFrames;
    m_recvBytes += static_cast<quint64>(byteCount);
    updateCounters();

    const QString text = m_hexReceive ? formatHex(data, true) : decodeGb2312(data);
    if (m_paused)
        return;
    const QString filter = m_filterEdit->text();
    if (!filter.isEmpty() && !text.contains(filter, Qt::CaseInsensitive))
        return;
    const QString line = timestampPrefix(false) + text;
    appendDisplayLine(line, false);
    if (m_saving)
        saveLine(line);
}

QString MainWindow::timestampPrefix(bool isSend) const
{
    if (m_onlyDataCheck->isChecked())
        return QString();
    const bool hideDate = m_noDateCheck->isChecked();
    const bool hideTime = m_noTimeCheck->isChecked();
    QString format;
    if (!hideDate)
        format += QStringLiteral("yyyy/MM/dd ");
    if (!hideTime)
        format += QStringLiteral("HH:mm:ss(zzz)");
    QString stamp;
    if (!format.isEmpty())
        stamp = QDateTime::currentDateTime().toString(format);
    return QStringLiteral("【") + stamp + (isSend ? QStringLiteral("发送】") : QStringLiteral("收到】"));
}

void MainWindow::appendDisplayLine(const QString &line, bool isSend)
{
    QTextCursor cursor(m_display->document());
    cursor.movePosition(QTextCursor::End);
    QTextCharFormat format;
    format.setForeground(isSend ? QColor(255, 0, 0) : QColor(0, 0, 255));
    cursor.insertText(line + QLatin1Char('\n'), format);

    if (m_autoClearCheck->isChecked() && !m_paused && m_display->document()->blockCount() > 32) {
        m_display->clear();
        m_findPos = 0;
        m_findHighlightValid = false;
    } else {
        QTextCursor endCursor(m_display->document());
        endCursor.movePosition(QTextCursor::End);
        m_display->setTextCursor(endCursor);
        m_display->ensureCursorVisible();
    }
    updateExtraSelections();
}

void MainWindow::updateExtraSelections()
{
    if (!m_display)
        return;
    QList<QTextEdit::ExtraSelection> selections;
    QTextDocument *doc = m_display->document();
    const QString filter = m_filterEdit->text();
    if (m_syncHighlightCheck->isChecked() && !filter.trimmed().isEmpty()) {
        QTextCursor search(doc);
        search.setPosition(0);
        while (true) {
            QTextCursor found = doc->find(filter, search);
            if (found.isNull())
                break;
            QTextEdit::ExtraSelection sel;
            sel.cursor = found;
            sel.format.setBackground(QColor(154, 205, 50));
            selections.append(sel);
            const int end = found.selectionEnd();
            if (end <= search.position())
                break;
            search.setPosition(end);
            if (end >= doc->characterCount() - 1)
                break;
        }
    }
    if (m_findHighlightValid) {
        QTextCursor cursor(doc);
        cursor.setPosition(m_findHighlightStart);
        cursor.setPosition(m_findHighlightStart + m_findHighlightLen, QTextCursor::KeepAnchor);
        QTextEdit::ExtraSelection sel;
        sel.cursor = cursor;
        sel.format.setBackground(m_findHighlightColor);
        selections.append(sel);
    }
    m_display->setExtraSelections(selections);
}

void MainWindow::onFilterChanged()
{
    m_findPos = 0;
    m_findHighlightValid = false;
    updateExtraSelections();
}

void MainWindow::findNext()
{
    const QString key = m_filterEdit->text();
    if (key.isEmpty())
        return;
    QTextDocument *doc = m_display->document();
    if (doc->isEmpty())
        return;
    QTextCursor startCursor(doc);
    const int start = qBound(0, m_findPos, qMax(0, doc->characterCount() - 1));
    startCursor.setPosition(start);
    QTextCursor found = doc->find(key, startCursor);
    if (found.isNull() && start > 0) {
        QTextCursor beginCursor(doc);
        beginCursor.setPosition(0);
        found = doc->find(key, beginCursor);
    }
    if (found.isNull()) {
        m_findHighlightValid = false;
        updateExtraSelections();
        return;
    }
    static const QColor colors[] = {
        QColor(154, 205, 50), QColor(238, 130, 238), QColor(255, 255, 0),
        QColor(210, 180, 140), QColor(238, 232, 170), QColor(221, 160, 221),
        QColor(128, 128, 128),
    };
    static const QColor buttonColors[] = {
        QColor(154, 205, 50), QColor(238, 130, 238), QColor(255, 255, 0),
        QColor(210, 180, 140), QColor(238, 232, 170), QColor(221, 160, 221),
        QColor(128, 128, 128),
    };
    const int idx = m_findColorIndex % 7;
    m_findHighlightColor = colors[idx];
    setButtonBackground(m_findBtn, buttonColors[idx]);
    if (idx == 0)
        setButtonForeground(m_findBtn, QColor(255, 255, 255));
    else
        setButtonForeground(m_findBtn, Qt::black);
    ++m_findColorIndex;
    m_findHighlightStart = found.selectionStart();
    m_findHighlightLen = found.selectionEnd() - found.selectionStart();
    m_findHighlightValid = true;
    m_findPos = found.selectionEnd();
    if (m_findPos >= doc->characterCount() - 1)
        m_findPos = 0;
    updateExtraSelections();
}

void MainWindow::toggleHexReceive()
{
    m_hexReceive = !m_hexReceive;
    syncUiState();
}

void MainWindow::togglePause()
{
    m_paused = !m_paused;
    updatePauseUi();
}

void MainWindow::toggleTopMost()
{
    m_topMost = !m_topMost;
    if (m_topMost) {
        setWindowFlag(Qt::WindowStaysOnTopHint, true);
        m_topMostBtn->setText(QStringLiteral("顶"));
        setButtonColors(m_topMostBtn, QColor(255, 255, 0), Qt::black);
    } else {
        setWindowFlag(Qt::WindowStaysOnTopHint, false);
        m_topMostBtn->setText(QStringLiteral("活"));
        setButtonColors(m_topMostBtn, QColor(0, 192, 0), QColor(255, 255, 255));
    }
    show();
}

void MainWindow::clearDisplay()
{
    m_display->clear();
    m_findPos = 0;
    m_findHighlightValid = false;
    updateExtraSelections();
}

void MainWindow::clearCounters()
{
    m_recvFrames = 0;
    m_recvBytes = 0;
    m_sendFrames = 0;
    m_sendBytes = 0;
    updateCounters();
}

void MainWindow::clearAll()
{
    clearDisplay();
    clearCounters();
}

void MainWindow::updateCounters()
{
    if (m_frameCountLabel)
        m_frameCountLabel->setText(QString::number(m_recvFrames));
    if (m_byteCountLabel)
        m_byteCountLabel->setText(QString::number(m_recvBytes));
    if (m_sendFrameLabel)
        m_sendFrameLabel->setText(QString::number(m_sendFrames));
    if (m_sendByteLabel)
        m_sendByteLabel->setText(QString::number(m_sendBytes));
}

void MainWindow::updateSaveUi()
{
    if (!m_saveBtn)
        return;
    if (m_saving) {
        m_saveBtn->setText(QStringLiteral("停止保存"));
        setButtonColors(m_saveBtn, QColor(255, 69, 0), QColor(255, 255, 255));
    } else {
        m_saveBtn->setText(QStringLiteral("保存数据"));
        setButtonColors(m_saveBtn, QColor(240, 240, 240), Qt::black);
    }
    m_savePathEdit->setEnabled(!m_saving);
}

void MainWindow::setSaving(bool on)
{
    if (on) {
        const QString path = m_savePathEdit->text().trimmed();
        QFile file(path);
        if (path.isEmpty() || !file.open(QIODevice::WriteOnly | QIODevice::Append)) {
            QMessageBox::warning(this, QStringLiteral("错误提示"),
                                 path.isEmpty() ? QStringLiteral("请先设置保存路径") : file.errorString());
            return;
        }
        file.close();
    }
    m_saving = on;
    updateSaveUi();
}

void MainWindow::chooseSavePath()
{
    QString start = m_savePathEdit->text().trimmed();
    if (start.isEmpty())
        start = defaultSavePath();
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存接收到的数据"), start,
                                                      QStringLiteral("文本文件 (*.txt);;所有文件 (*.*)"));
    if (!path.isEmpty()) {
        m_savePathEdit->setText(path);
        m_savePathEdit->setCursorPosition(0);
    }
}

void MainWindow::saveLine(const QString &line)
{
    QFile file(m_savePathEdit->text().trimmed());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        m_saving = false;
        updateSaveUi();
        QMessageBox::warning(this, QStringLiteral("错误提示"), file.errorString());
        return;
    }
    file.write(line.toUtf8());
    file.write("\n");
}

void MainWindow::saveDisplayAs()
{
    const QString start = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                              .filePath(QStringLiteral("serial_data.txt"));
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存当前接收发送区的数据"), start,
                                                      QStringLiteral("文本文件 (*.txt);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, QStringLiteral("错误提示"), file.errorString());
        return;
    }
    file.write(m_display->toPlainText().toUtf8());
}

void MainWindow::updateStartByteClamp(int index)
{
    if (m_loading)
        return;
    SendArea &a = m_areas[index];
    const int value = vbValInt(a.startEdit->text());
    const int maxBytes = qMax(1, qRound(a.input->toPlainText().length() / 3.0));
    if (value > maxBytes) {
        QSignalBlocker blocker(a.startEdit);
        a.startEdit->setText(QString::number(maxBytes));
    }
}

void MainWindow::requestSend(int index)
{
    if (!m_serial->isOpen()) {
        QMessageBox::information(this, QStringLiteral("错误提示"), QStringLiteral("串口未打开"));
        return;
    }
    sendArea(index, false);
}

bool MainWindow::sendArea(int index, bool fromTimer)
{
    Q_UNUSED(fromTimer);
    SendArea &a = m_areas[index];
    if (!m_serial || !m_serial->isOpen())
        return false;

    if (index == 2 && m_realTimeCheck->isChecked()) {
        if (a.filePath.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("错误提示"),
                                     QStringLiteral("(先要选择要实时发送的文件数据路径，再勾选实时)"));
            QSignalBlocker blocker(m_realTimeCheck);
            m_realTimeCheck->setChecked(false);
            return false;
        }
        QFile file(a.filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            QMessageBox::information(this, QStringLiteral("错误提示"),
                                     file.errorString() + QStringLiteral("(先要选择要实时发送的文件数据路径，再勾选实时)"));
            QSignalBlocker blocker(m_realTimeCheck);
            m_realTimeCheck->setChecked(false);
            return false;
        }
        a.input->setPlainText(decodeTextBytes(file.readAll()));
    }

    const QString raw = a.input->toPlainText();
    if (raw.isEmpty())
        return true;
    const bool hex = a.hexCheck->isChecked();
    QByteArray bytes;
    QString displayText;
    if (hex) {
        QString error;
        if (!parseHexBytes(raw, bytes, &error)) {
            QMessageBox::information(this, QStringLiteral("十六进制输入错误提示"),
                                     QStringLiteral("请输入正确发送格式的十六进制数\n") + error);
            return false;
        }
        if (bytes.isEmpty())
            return true;
        displayText = formatHex(bytes);
    } else {
        bytes = encodeGb2312(raw);
        displayText = raw;
    }

    const qint64 written = m_serial->write(bytes);
    if (written < 0) {
        QMessageBox::information(this, QStringLiteral("发送数据错误提示"), m_serial->errorString());
        return false;
    }
    ++m_sendFrames;
    m_sendBytes += static_cast<quint64>(bytes.size());
    updateCounters();

    if (!m_paused && !m_noSendDisplayCheck->isChecked()) {
        const QString line = timestampPrefix(true) + displayText;
        appendDisplayLine(line, true);
        if (m_saving)
            saveLine(line);
    }

    if (a.autoAddCheck->isChecked()) {
        if (!hex)
            return true;
        int cycle = 1;
        for (int c = 0; c < 4; ++c) {
            if (m_cycleRadios[c]->isChecked()) {
                cycle = c + 1;
                break;
            }
        }
        bool ok = false;
        QString error;
        QByteArray next = incrementBytes(bytes, vbValInt(a.startEdit->text()), cycle,
                                         vbValInt(a.stepEdit->text()), &ok, &error);
        if (!ok) {
            if (m_informLabel)
                m_informLabel->setText(error);
            return true;
        }
        if (m_autoParityCheck->isChecked()) {
            const int checksumLength = checksumByteLength(m_methods[index], currentOrder());
            if (next.size() > checksumLength) {
                next.chop(checksumLength);
                next.append(checksumBytes(m_methods[index], currentOrder(), next));
            }
        }
        a.input->setPlainText(formatHex(next));
    }
    return true;
}

void MainWindow::updateSendAreaState(int index)
{
    SendArea &a = m_areas[index];
    if (!a.timerEdit)
        return;
    a.stepEdit->setEnabled(a.autoAddCheck->isChecked());
    a.timerEdit->setEnabled(!a.timerCheck->isChecked());
    if (!a.timer->isActive())
        a.timer->setInterval(qMax(1, vbValInt(a.timerEdit->text())));
    if (m_cycleRadios[0]) {
        // keep default checked state when nothing selected
        bool any = false;
        for (int c = 0; c < 4; ++c)
            any = any || m_cycleRadios[c]->isChecked();
        if (!any)
            m_cycleRadios[0]->setChecked(true);
    }
}

void MainWindow::updateTimerState(int index)
{
    SendArea &a = m_areas[index];
    if (a.timerCheck->isChecked()) {
        a.timerEdit->setEnabled(false);
        const int value = qMax(1, vbValInt(a.timerEdit->text()));
        a.timer->start(value);
    } else {
        a.timer->stop();
        a.timerEdit->setEnabled(true);
    }
}

void MainWindow::chooseSendFile(int index)
{
    SendArea &a = m_areas[index];
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("请选择要打开发送的文件"),
                                                      QString(), QStringLiteral("文本文件 (*.txt);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("错误提示"), file.errorString());
        return;
    }
    a.filePath = path;
    a.input->setPlainText(decodeTextBytes(file.readAll()));
    if (index == 2)
        setButtonColors(a.openFileBtn, QColor(255, 69, 0), Qt::black);
}

void MainWindow::appendChecksum(int index)
{
    SendArea &a = m_areas[index];
    const QString text = a.input->toPlainText();
    if (text.isEmpty())
        return;
    if (!a.hexCheck->isChecked()) {
        QMessageBox::information(this, QStringLiteral("阿猫友情提示"), QStringLiteral("请勾选十六进制"));
        return;
    }
    QByteArray bytes;
    QString error;
    if (!parseHexBytes(text, bytes, &error)) {
        QMessageBox::warning(this, QStringLiteral("错误提示"), error);
        return;
    }
    const QByteArray checksum = checksumBytes(m_methods[index], currentOrder(), bytes);
    QString result = formatHex(bytes);
    if (!checksum.isEmpty())
        result += QLatin1Char(' ') + formatHex(checksum);
    a.input->setPlainText(result);
}

void MainWindow::openChecksumDialog()
{
    if (!m_checksumDialog) {
        const std::array<ChecksumType, 3> initialMethods{m_methods[0], m_methods[1], m_methods[2]};
        m_checksumDialog = new ChecksumDialog(initialMethods, this);
        connect(m_checksumDialog, &ChecksumDialog::methodsChanged, this,
                [this](ChecksumType m0, ChecksumType m1, ChecksumType m2) {
                    m_methods[0] = m0;
                    m_methods[1] = m1;
                    m_methods[2] = m2;
                    updateChecksumButtons();
                });
    }
    m_checksumDialog->show();
    m_checksumDialog->raise();
    m_checksumDialog->activateWindow();
}

void MainWindow::openAdvancedDialog()
{
    AdvancedDialog dlg(m_receiveDelayMs, this);
    if (dlg.exec() == QDialog::Accepted)
        m_receiveDelayMs = qBound(1, dlg.delayMs(), 5000);
}

void MainWindow::openClockDialog()
{
    if (!m_clockDialog)
        m_clockDialog = new ClockDialog(this);
    m_clockDialog->show();
    m_clockDialog->raise();
    m_clockDialog->activateWindow();
}

void MainWindow::openNotes()
{
    showNotesDialog(this);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_saving)
        setSaving(false);
    saveSettings();
    if (m_serial && m_serial->isOpen())
        m_serial->close();
    if (m_checksumDialog)
        m_checksumDialog->close();
    if (m_clockDialog)
        m_clockDialog->close();
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_central && event->type() == QEvent::Resize) {
        layoutAnchors();
        return false;
    }
    if (watched == m_hintLabel21) {
        if (event->type() == QEvent::Enter) {
            m_hintLabel21->setText(QStringLiteral("n为从第几字节开始自增"));
            setLabelColor(m_hintLabel21, QColor(255, 0, 0));
            const QRect g = m_hintLabel21->geometry();
            const int right = g.right() + 1;
            const int newWidth = m_hintLabel21->sizeHint().width();
            m_hintLabel21->setGeometry(right - newWidth, g.top(), newWidth, g.height());
        } else if (event->type() == QEvent::Leave) {
            m_hintLabel21->setText(QStringLiteral("起始字节n"));
            setLabelColor(m_hintLabel21, Qt::black);
            const QRect g = m_hintLabel21->geometry();
            const int right = g.right() + 1;
            m_hintLabel21->setGeometry(right - 59, g.top(), 59, g.height());
        }
        return false;
    }
    if (watched == m_hintLabel20) {
        if (event->type() == QEvent::Enter) {
            m_hintLabel20->setText(QStringLiteral("包括起始字节在内的其后的1,2,3,4个字节为自增周期循环"));
            setLabelColor(m_hintLabel20, QColor(255, 0, 0));
            const QRect g = m_hintLabel20->geometry();
            const int right = g.right() + 1;
            const int newWidth = m_hintLabel20->sizeHint().width();
            m_hintLabel20->setGeometry(right - newWidth, g.top(), newWidth, g.height());
        } else if (event->type() == QEvent::Leave) {
            m_hintLabel20->setText(QStringLiteral("自加周期设置"));
            setLabelColor(m_hintLabel20, Qt::black);
            const QRect g = m_hintLabel20->geometry();
            const int right = g.right() + 1;
            m_hintLabel20->setGeometry(right - 77, g.top(), 77, g.height());
        }
        return false;
    }
    return QMainWindow::eventFilter(watched, event);
}
