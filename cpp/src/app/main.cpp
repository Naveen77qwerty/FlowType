#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FlowType"));
    app.setOrganizationName(QStringLiteral("FlowType"));

    MainWindow window;
    window.show();

    return app.exec();
}
