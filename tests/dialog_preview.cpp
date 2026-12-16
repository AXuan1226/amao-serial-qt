#include <QApplication>
#include <QDir>
#include <QFont>
#include <QStyle>
#include <QStyleFactory>

#include "advanceddialog.h"
#include "checksumdialog.h"
#include "clockdialog.h"
#include "textdialog.h"

static void grabWidget(QWidget &widget, const QString &path)
{
    widget.show();
    QApplication::processEvents();
    widget.grab().save(path);
    widget.close();
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (QStyle *style = QStyleFactory::create(QStringLiteral("windows")))
        QApplication::setStyle(style);
    QFont f(QStringLiteral("宋体"));
    f.setPointSize(9);
    app.setFont(f);
    const QString dir = QDir::current().filePath(QStringLiteral("dialog_preview"));
    QDir().mkpath(dir);

    ChecksumDialog checksum({ChecksumType::Crc16Modbus, ChecksumType::Crc16Modbus, ChecksumType::Crc16Modbus});
    grabWidget(checksum, dir + QStringLiteral("/checksum.png"));

    AdvancedDialog advanced(25);
    grabWidget(advanced, dir + QStringLiteral("/advanced.png"));

    ClockDialog clock;
    grabWidget(clock, dir + QStringLiteral("/clock.png"));

    AutoChecksumHelpDialog help;
    grabWidget(help, dir + QStringLiteral("/help.png"));

    showNotesDialog(nullptr);
    QApplication::processEvents();
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget *w : widgets) {
        if (w->isVisible() && w->windowTitle() == QStringLiteral("使用注意事项简要说明")) {
            w->grab().save(dir + QStringLiteral("/notes.png"));
            w->close();
        }
    }
    return 0;
}
