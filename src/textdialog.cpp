#include "textdialog.h"

#include <QCheckBox>
#include <QColor>
#include <QDialog>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>

namespace {

QString notesText()
{
    return QStringLiteral(
        "*****************************************************************************\r\n"
        "阿猫串口 V2.0 功能说明（原版功能）\r\n"
        "*****************************************************************************\r\n"
        "1. 支持串口参数设置（COM 口、波特率、数据位、校验位、停止位）。\r\n"
        "2. 支持十六进制与 GB2312/GBK 中文文本收发。\r\n"
        "3. 支持 3 个发送区：十六进制发送、定时循环发送、清空、打开文件发送。\r\n"
        "4. 发送 3 区支持“实时”模式：每次发送前重新读取指定文本文件。\r\n"
        "5. 支持 Sum、CRC8（Poly 0x07）、CRC16/MODBUS、CRC32（IEEE）校验，\r\n"
        "   校验结果字节序可选仅低字节、低高、高低。\r\n"
        "6. 支持发送后指定字节自增：起始字节 n、步长、1~4 字节周期（小端）。\r\n"
        "7. 支持“自增时发送区自动校验”，自增后自动重算末尾校验字节。\r\n"
        "8. 支持接收显示：十六进制/普通字符切换、不显示日期/时间、仅显示数据、\r\n"
        "   不显示发送、自动清空接收（>32 行）。\r\n"
        "9. 支持过滤帧关键字、同步高亮接收关键字、查找关键字（7 色循环高亮）。\r\n"
        "10. 支持接收数据保存到文件、保存当前显示区内容。\r\n"
        "11. 支持收/发帧数与字节数统计、清零计数。\r\n"
        "12. 支持快捷键：Ctrl+1/2/3 发送、Alt+1/2/3 清空发送区、Ctrl+S 保存当前显示、\r\n"
        "    Alt+C 清空接收并重置计数、F2 暂停/继续显示、F3 打开校验方式设置。\r\n"
        "13. 支持接收合并延时设置（高级设置）、辅助时钟（秒表）、暂停显示等辅助功能。\r\n"
        "\r\n"
        "*****************************************************************************\r\n"
        "Qt 重构版说明\r\n"
        "*****************************************************************************\r\n"
        "本项目基于原作者阿猫的原创作品《阿猫串口调试助手 V2.0》的界面与功能进行 Qt 6 重构，\r\n"
        "原界面布局、控件位置与操作方式均按原作者的设计复原，在此向原作者阿猫致谢。\r\n"
        "原程序版权归原作者阿猫所有。\r\n"
        "重构版仅修正了停止位映射、十六进制解析、保存路径权限等问题，\r\n"
        "并移除了原版中与串口调试功能无关的推广链接、代码获取/分享窗口等内容。\r\n"
        "本软件仅供学习交流使用。\r\n");
}

void styleLabelColor(QLabel *label, const QColor &color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, color);
    label->setPalette(p);
}

} // namespace

void showNotesDialog(QWidget *parent)
{
    auto *dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setWindowTitle(QStringLiteral("使用注意事项简要说明"));
    if (parent)
        dialog->setWindowIcon(parent->windowIcon());
    dialog->setFixedSize(603, 511);
    QPalette pal = dialog->palette();
    pal.setColor(QPalette::Window, QColor(255, 255, 255));
    dialog->setPalette(pal);
    dialog->setAutoFillBackground(true);

    auto *edit = new QPlainTextEdit(dialog);
    edit->setGeometry(0, 2, 603, 508);
    edit->setReadOnly(true);
    edit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    edit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QFont f(QStringLiteral("微软雅黑"));
    f.setPointSizeF(10.5);
    f.setBold(true);
    edit->setFont(f);
    edit->setStyleSheet(QStringLiteral("QPlainTextEdit{background-color: white; color: black;}"));
    edit->setPlainText(notesText());
    dialog->show();
}

void showAboutDialog(QWidget *parent)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("关于 阿猫串口 V2.0（Qt 重构版）"));
    if (parent)
        dialog.setWindowIcon(parent->windowIcon());
    dialog.setFixedSize(450, 269);
    QPalette pal = dialog.palette();
    pal.setColor(QPalette::Window, QColor(0, 192, 192));
    pal.setColor(QPalette::WindowText, QColor(0, 0, 0));
    dialog.setPalette(pal);
    dialog.setAutoFillBackground(true);

    auto addLabel = [&dialog](const QString &text, int x, int y, int w, int h) {
        auto *label = new QLabel(text, &dialog);
        label->setGeometry(x, y, w, h);
        label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        return label;
    };
    addLabel(QStringLiteral("作品：阿猫串口调试助手 V2.0"), 157, 8, 281, 16);
    addLabel(QStringLiteral("原作者：阿猫"), 157, 33, 281, 16);
    addLabel(QStringLiteral("重构：基于原作者作品重构（Qt 6）"), 157, 58, 281, 16);
    addLabel(QStringLiteral("版权：原程序版权归原作者所有"), 157, 83, 281, 16);

    auto *description = new QPlainTextEdit(&dialog);
    description->setGeometry(157, 111, 281, 120);
    description->setReadOnly(true);
    description->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    description->setFrameShape(QFrame::NoFrame);
    description->setStyleSheet(QStringLiteral("QPlainTextEdit{background-color: rgb(0,192,192); color: black; border: 1px solid #7F9DB9;}"));
    description->setPlainText(QStringLiteral(
        "本项目是基于阿猫原创作品《阿猫串口调试助手 V2.0》的界面与功能进行的 Qt 重写版本，"
        "感谢原作者阿猫的原创工作。原界面布局、控件位置与操作方式均按原作者的设计复原。\r\n\r\n"
        "重构版仅修正了若干使用问题，并移除了原版中与串口调试功能无关的推广链接、"
        "代码获取/分享窗口等广告相关内容。本软件仅供学习交流使用。\r\n\r\n"
        "再次向原作者阿猫致谢。"));

    auto *ok = new QPushButton(QStringLiteral("确定(&O)"), &dialog);
    ok->setGeometry(363, 237, 75, 21);
    QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

AutoChecksumHelpDialog::AutoChecksumHelpDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("自动校验提示说明"));
    if (parent)
        setWindowIcon(parent->windowIcon());
    setFixedSize(499, 174);

    auto *label = new QLabel(QStringLiteral("建议先手动校验一次，阿猫串口会根据校验方式确定最后几位为校验字节"), this);
    label->setGeometry(39, 58, 389, 16);

    m_check = new QCheckBox(QStringLiteral("不再提示"), this);
    m_check->setGeometry(42, 136, 72, 16);

    auto *ok = new QPushButton(QStringLiteral("确定"), this);
    ok->setGeometry(329, 116, 123, 43);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
}

bool AutoChecksumHelpDialog::dontShowAgain() const
{
    return m_check && m_check->isChecked();
}
