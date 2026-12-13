#include <QApplication>
#include <QDebug>
#include <QFile>

#include "cli/cli.h"
#include "config/config.h"
#include "mainwindow.h"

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
