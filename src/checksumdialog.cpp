#include "checksumdialog.h"

#include <QButtonGroup>
#include <QColor>
#include <QGroupBox>
#include <QIcon>
#include <QPalette>
#include <QRadioButton>
#include <QTextEdit>
#include <QTextOption>
#include <QVBoxLayout>
#include <QAbstractButton>

ChecksumDialog::ChecksumDialog(const std::array<ChecksumType, 3> &methods, QWidget *parent)
    : QDialog(parent)
    , m_methods(methods)
{
    setWindowTitle(QStringLiteral("校验方式设置"));
    if (parent)
        setWindowIcon(parent->windowIcon());
    setFixedSize(418, 325);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(32, 178, 170)); // LightSeaGreen
    setPalette(pal);
    setAutoFillBackground(true);

    const char *groupTitles[3] = {"发送1区校验方式设置", "发送2区校验方式设置", "发送3区校验方式设置"};
    const char *optionTexts[4] = {"sum和校验", "CRC8", "CRC16 (ModBus)", "CRC32"};
    const QPoint groupPos[3] = {QPoint(12, 12), QPoint(222, 12), QPoint(12, 169)};
    const QPoint radioPos[4] = {QPoint(17, 21), QPoint(17, 40), QPoint(17, 62), QPoint(17, 84)};
    const QSize radioSize[4] = {QSize(77, 16), QSize(47, 16), QSize(107, 16), QSize(53, 16)};

    for (int area = 0; area < 3; ++area) {
        auto *box = new QGroupBox(QString::fromUtf8(groupTitles[area]), this);
        box->setGeometry(groupPos[area].x(), groupPos[area].y(), 168, 129);
        auto *group = new QButtonGroup(this);
        group->setExclusive(true);
        m_methodGroups[area] = group;
        for (int m = 0; m < 4; ++m) {
            auto *radio = new QRadioButton(QString::fromUtf8(optionTexts[m]), box);
            radio->setGeometry(radioPos[m].x(), radioPos[m].y(), radioSize[m].width(), radioSize[m].height());
            group->addButton(radio, m);
            if (static_cast<int>(m_methods[static_cast<size_t>(area)]) == m)
                radio->setChecked(true);
        }
        connect(group, &QButtonGroup::idToggled, this,
                [this, area](int id, bool checked) {
                    if (!checked)
                        return;
                    m_methods[static_cast<size_t>(area)] = static_cast<ChecksumType>(id);
                    emit methodsChanged(m_methods[0], m_methods[1], m_methods[2]);
                });
    }

    auto *notes = new QTextEdit(this);
    notes->setGeometry(222, 169, 168, 129);
    notes->setReadOnly(true);
    notes->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    notes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    notes->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    notes->setPlainText(QStringLiteral(
        "校验简要说明:CRC校验方式多样,阿猫所使用的校验方式及结果，均用专门的CRC-Cal验证过,校验方式给出如下:\r\n\r\n"
        "1.CRC-8校验:Poly 0x07:(X8+X2 +X1+1)\r\n\r\n"
        "2.CRC-16校验:CRC-16/MODBUS,Poly 0x8005:(x16+x15+x2+1)\r\n\r\n"
        "3.CRC-32:Poly 0x4C11DB7:(x32+x26+x23+x22+x16+x12+x11+x10+x8+x7+x5+x4+x2+x+1)\r\n\r\n"
        "4.阿猫定义了几种字节结果输出方式,仅低字节,高前低后和低前高后,可在主面板自由选择\r\n\r\n"));
}

std::array<ChecksumType, 3> ChecksumDialog::methods() const
{
    return m_methods;
}

void ChecksumDialog::onRadioToggled(int area)
{
    if (area < 0 || area >= 3)
        return;
    const int id = m_methodGroups[area]->checkedId();
    if (id >= 0)
        m_methods[static_cast<size_t>(area)] = static_cast<ChecksumType>(id);
}
