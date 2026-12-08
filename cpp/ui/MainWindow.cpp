#include "ui/MainWindow.h"

#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Typing Speed Tester"));
    resize(800, 520);

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(32, 32, 32, 32);
    rootLayout->setSpacing(20);

    auto *titleLabel = new QLabel(QStringLiteral("Typing Speed Tester"), central);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(22);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);

    auto *subtitleLabel = new QLabel(
        QStringLiteral("Desktop application shell — select a mode placeholder below."),
        central
    );
    subtitleLabel->setAlignment(Qt::AlignCenter);

    auto *modesRow = new QHBoxLayout();
    modesRow->setSpacing(16);

    auto *practiceBox = new QGroupBox(QStringLiteral("Practice Mode"), central);
    auto *practiceLayout = new QVBoxLayout(practiceBox);
    practiceLayout->addWidget(new QLabel(
        QStringLiteral("Varied typing passages and live feedback (placeholder)."),
        practiceBox
    ));
    auto *practiceButton = new QPushButton(QStringLiteral("Practice (Placeholder)"), practiceBox);
    practiceLayout->addWidget(practiceButton);
    practiceLayout->addStretch();

    auto *teachingBox = new QGroupBox(QStringLiteral("Teaching Mode"), central);
    auto *teachingLayout = new QVBoxLayout(teachingBox);
    teachingLayout->addWidget(new QLabel(
        QStringLiteral("Guided touch-typing course and lessons (placeholder)."),
        teachingBox
    ));
    auto *teachingButton = new QPushButton(QStringLiteral("Teaching (Placeholder)"), teachingBox);
    teachingLayout->addWidget(teachingButton);
    teachingLayout->addStretch();

    modesRow->addWidget(practiceBox);
    modesRow->addWidget(teachingBox);

    auto *statusLabel = new QLabel(QStringLiteral("Ready."), central);
    statusLabel->setAlignment(Qt::AlignCenter);

    connect(practiceButton, &QPushButton::clicked, statusLabel, [statusLabel]() {
        statusLabel->setText(QStringLiteral("Practice mode is not implemented yet."));
    });
    connect(teachingButton, &QPushButton::clicked, statusLabel, [statusLabel]() {
        statusLabel->setText(QStringLiteral("Teaching mode is not implemented yet."));
    });

    rootLayout->addStretch();
    rootLayout->addWidget(titleLabel);
    rootLayout->addWidget(subtitleLabel);
    rootLayout->addLayout(modesRow);
    rootLayout->addWidget(statusLabel);
    rootLayout->addStretch();

    setCentralWidget(central);
}
