#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("云智铎的记事本"));
    QApplication::setOrganizationName(QStringLiteral("云智铎"));

    MainWindow window;
    window.show();

    return app.exec();
}
