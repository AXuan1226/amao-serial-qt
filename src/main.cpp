#include "mainwindow.h"

#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QFont>
#include <QStyle>
#include <QStyleFactory>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("AmaoSerialQt"));
    app.setApplicationName(QStringLiteral("AmaoSerialQt"));

    if (QStyle *style = QStyleFactory::create(QStringLiteral("windows")))
        QApplication::setStyle(style);
    QFont appFont(QStringLiteral("宋体"));
    appFont.setPointSize(9);
    app.setFont(appFont);

    QTranslator qtTranslator;
    const QStringList translationDirs = {
        QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
        QLibraryInfo::path(QLibraryInfo::TranslationsPath),
    };
    for (const QString &dir : translationDirs) {
        if (qtTranslator.load(QStringLiteral("qt_zh_CN"), dir)) {
            app.installTranslator(&qtTranslator);
            break;
        }
    }

    MainWindow window;
    window.show();
    return app.exec();
}
