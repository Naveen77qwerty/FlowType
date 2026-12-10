#include "ui/MainWindow.h"

#include "application/PracticeContentPool.h"
#include "application/ProgressService.h"
#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonPracticeContentRepository.h"
#include "infrastructure/JsonProgressRepository.h"
#include "ui/PracticeView.h"
#include "ui/TeachingView.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <memory>
#include <stdexcept>
#include <vector>

namespace {

std::shared_ptr<typing::application::ContentRepository> createPracticeRepository(QString &errorOut) {
    const QString bundledPath =
        QCoreApplication::applicationDirPath() + QStringLiteral("/resources/practice/prompts.json");
    const QString devPath =
        QStringLiteral(TYPING_RESOURCES_DIR) + QStringLiteral("/practice/prompts.json");

    const QString chosenPath = QFileInfo::exists(bundledPath) ? bundledPath : devPath;
    try {
        return std::make_shared<typing::infrastructure::JsonPracticeContentRepository>(
            chosenPath.toStdString());
    } catch (const std::exception &ex) {
        errorOut = QString::fromUtf8(ex.what());
        return std::make_shared<typing::application::PracticeContentPool>(
            std::vector<typing::domain::PracticePrompt>{});
    }
}

std::shared_ptr<const typing::application::LessonRepository> createLessonRepository(QString &errorOut) {
    const QString bundledPath =
        QCoreApplication::applicationDirPath() + QStringLiteral("/resources/lessons/foundation.json");
    const QString devPath =
        QStringLiteral(TYPING_RESOURCES_DIR) + QStringLiteral("/lessons/foundation.json");

    const QString chosenPath = QFileInfo::exists(bundledPath) ? bundledPath : devPath;
    try {
        return std::make_shared<typing::infrastructure::JsonLessonContentRepository>(
            chosenPath.toStdString());
    } catch (const std::exception &ex) {
        errorOut = QString::fromUtf8(ex.what());
        return {};
    }
}

}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Typing Speed Tester"));
    resize(860, 560);
    setMinimumSize(600, 420);

    stack_ = new QStackedWidget(this);

    homePage_ = new QWidget(stack_);
    auto *rootLayout = new QVBoxLayout(homePage_);
    rootLayout->setContentsMargins(32, 32, 32, 32);
    rootLayout->setSpacing(20);

    auto *titleLabel = new QLabel(QStringLiteral("Typing Speed Tester"), homePage_);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(22);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);

    auto *subtitleLabel = new QLabel(
        QStringLiteral("Choose Practice to start typing with live character feedback."),
        homePage_);
    subtitleLabel->setAlignment(Qt::AlignCenter);

    auto *modesRow = new QHBoxLayout();
    modesRow->setSpacing(16);

    auto *practiceBox = new QGroupBox(QStringLiteral("Practice Mode"), homePage_);
    auto *practiceLayout = new QVBoxLayout(practiceBox);
    practiceLayout->addWidget(new QLabel(
        QStringLiteral("Varied typing passages with immediate character-level feedback."),
        practiceBox));
    auto *practiceButton = new QPushButton(QStringLiteral("Start Practice"), practiceBox);
    practiceLayout->addWidget(practiceButton);
    practiceLayout->addStretch();

    auto *teachingBox = new QGroupBox(QStringLiteral("Teaching Mode"), homePage_);
    auto *teachingLayout = new QVBoxLayout(teachingBox);
    teachingLayout->addWidget(new QLabel(
        QStringLiteral("Short lessons with hand placement guidance and focused typing practice."),
        teachingBox));
    auto *teachingButton = new QPushButton(QStringLiteral("Start Teaching"), teachingBox);
    teachingLayout->addWidget(teachingButton);
    teachingLayout->addStretch();

    modesRow->addWidget(practiceBox);
    modesRow->addWidget(teachingBox);

    homeStatusLabel_ = new QLabel(QStringLiteral("Ready."), homePage_);
    homeStatusLabel_->setAlignment(Qt::AlignCenter);
    homeStatusLabel_->setWordWrap(true);

    QString loadError;
    auto contentRepo = createPracticeRepository(loadError);
    QString lessonLoadError;
    auto lessonRepo = createLessonRepository(lessonLoadError);

    auto progressRepo = std::make_shared<typing::infrastructure::JsonProgressRepository>();
    auto progressService = std::make_shared<typing::application::ProgressService>(progressRepo);

    QStringList warnings;
    if (!loadError.isEmpty()) {
        warnings << QStringLiteral("Practice prompts: %1").arg(loadError);
    }
    if (!progressService->lastWarning().empty()) {
        warnings << QStringLiteral("Saved progress: %1")
                        .arg(QString::fromStdString(progressService->lastWarning()));
    }
    if (!lessonLoadError.isEmpty()) {
        warnings << QStringLiteral("Teaching lessons: %1").arg(lessonLoadError);
        teachingButton->setEnabled(false);
    }
    if (!warnings.isEmpty()) {
        homeStatusLabel_->setText(QStringLiteral("Warning: %1").arg(warnings.join(QStringLiteral(" | "))));
    }

    practiceView_ = new typing::ui::PracticeView(
        std::move(contentRepo), progressService, lessonRepo, stack_);
    teachingView_ = new typing::ui::TeachingView(std::move(lessonRepo), progressService, stack_);

    stack_->addWidget(homePage_);
    stack_->addWidget(practiceView_);
    stack_->addWidget(teachingView_);

    connect(practiceButton, &QPushButton::clicked, this, [this]() {
        stack_->setCurrentWidget(practiceView_);
        practiceView_->focusTypingArea();
    });
    connect(teachingButton, &QPushButton::clicked, this, [this]() {
        stack_->setCurrentWidget(teachingView_);
    });
    connect(practiceView_, &typing::ui::PracticeView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
    });
    connect(teachingView_, &typing::ui::TeachingView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
    });

    rootLayout->addStretch();
    rootLayout->addWidget(titleLabel);
    rootLayout->addWidget(subtitleLabel);
    rootLayout->addLayout(modesRow);
    rootLayout->addWidget(homeStatusLabel_);
    rootLayout->addStretch();

    setCentralWidget(stack_);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    event->accept();
}
