#include "ui/MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Typing Speed Tester"));
    app.setOrganizationName(QStringLiteral("TypingSpeedTester"));

    MainWindow window;
    window.show();

    return app.exec();
}
