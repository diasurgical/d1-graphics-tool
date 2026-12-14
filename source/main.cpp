#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QPalette>
#include <QtPlugin>

#include "cli/cli.h"
#include "config/config.h"
#include "mainwindow.h"

// PCX support for QImage, QImageReader and QImageWriter (d1formats/d1pcxplugin.cpp)
Q_IMPORT_PLUGIN(D1PcxPlugin)

int main(int argc, char *argv[])
{
    if (Cli::isCliInvocation(argc, argv)) {
        return Cli::run(argc, argv);
    }

    QApplication a(argc, argv);

    Config::loadConfiguration();

    { // load style-sheet
        const char *qssName = ":/D1GraphicsTool.qss";
        QFile file(qssName);
        if (!file.open(QIODevice::ReadOnly)) {
            qDebug() << "Failed to open " << qssName;
            return -1;
        }
        QString styleSheet = QTextStream(&file).readAll();
        // read-only fields are shown greyed out, in the colors of the light or dark theme
        const QPalette palette = QApplication::palette();
        styleSheet += QString("QLineEdit[readOnly=\"true\"] { color: %1; background-color: %2; }\n")
                          .arg(palette.color(QPalette::Disabled, QPalette::Text).name(), palette.color(QPalette::Window).name());
        a.setStyleSheet(styleSheet);
    }

    int result;
    { // run the application
        MainWindow w;
        w.show();

        result = a.exec();
    }

    Config::storeConfiguration();

    return result;
}
