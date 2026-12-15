#include "ui/MainWindow.h"

#include <QApplication>
#include <QGuiApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FlowType"));
    app.setOrganizationName(QStringLiteral("FlowType"));
    // On Linux the desktop entry (flowtype.desktop) gives the window its icon and name.
    QGuiApplication::setDesktopFileName(QStringLiteral("flowtype"));

    MainWindow window;
    window.show();

    return app.exec();
}
