#include "mainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include "zonesensor.h"
#include "greenhousecontroller.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "GreenhouseMonitor_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;
    GreenhouseController* control = new GreenhouseController();
    w.connectToController(control);
    w.show();

    int exit = a.exec();
    return exit;
}
