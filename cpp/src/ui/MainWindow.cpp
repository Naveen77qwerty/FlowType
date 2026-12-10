#include "ui/MainWindow.h"

#include "application/PracticeContentPool.h"
#include "application/ProgressService.h"
#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonPracticeContentRepository.h"
#include "infrastructure/JsonProgressRepository.h"
#include "ui/LiveTypingWidget.h"
#include "ui/SettingsView.h"
#include "ui/PracticeView.h"
#include "ui/TeachingView.h"

#include <QCloseEvent>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPalette>
#include <QShortcut>
#include <QStackedWidget>
#include <QKeySequence>
#include <QListWidget>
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

MainWindow::MainWindow(
    QWidget *parent,
    std::shared_ptr<typing::application::ProgressService> progressService)
    : QMainWindow(parent),
      progressService_(std::move(progressService)),
      standardPalette_(QApplication::palette()) {
    setWindowTitle(QStringLiteral("Typing Speed Tester"));
    resize(860, 560);
    setMinimumSize(600, 420);

    stack_ = new QStackedWidget(this);

    homePage_ = new QWidget(stack_);
    auto *rootLayout = new QVBoxLayout(homePage_);
    rootLayout->setContentsMargins(32, 32, 32, 32);
    rootLayout->setSpacing(20);

    auto *titleLabel = new QLabel(QStringLiteral("Typing Speed Tester"), homePage_);
    titleLabel->setObjectName(QStringLiteral("homeTitleLabel"));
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
    auto *practiceButton = new QPushButton(QStringLiteral("Start Practice (Alt+P)"), practiceBox);
    practiceButton->setObjectName(QStringLiteral("homePracticeButton"));
    practiceButton->setAccessibleName(QStringLiteral("Start Practice, Alt plus P"));
    practiceLayout->addWidget(practiceButton);
    practiceLayout->addStretch();

    auto *teachingBox = new QGroupBox(QStringLiteral("Teaching Mode"), homePage_);
    auto *teachingLayout = new QVBoxLayout(teachingBox);
    teachingLayout->addWidget(new QLabel(
        QStringLiteral("Short lessons with hand placement guidance and focused typing practice."),
        teachingBox));
    auto *teachingButton = new QPushButton(QStringLiteral("Start Teaching (Alt+T)"), teachingBox);
    teachingButton->setObjectName(QStringLiteral("homeTeachingButton"));
    teachingButton->setAccessibleName(QStringLiteral("Start Teaching, Alt plus T"));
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

    if (!progressService_) {
        auto progressRepo = std::make_shared<typing::infrastructure::JsonProgressRepository>();
        progressService_ = std::make_shared<typing::application::ProgressService>(progressRepo);
    }

    QStringList warnings;
    if (!loadError.isEmpty()) {
        warnings << QStringLiteral("Practice prompts: %1").arg(loadError);
    }
    if (!progressService_->lastWarning().empty()) {
        warnings << QStringLiteral("Saved progress: %1")
                        .arg(QString::fromStdString(progressService_->lastWarning()));
    }
    if (!lessonLoadError.isEmpty()) {
        warnings << QStringLiteral("Teaching lessons: %1").arg(lessonLoadError);
        teachingButton->setEnabled(false);
    }
    if (!warnings.isEmpty()) {
        homeStatusLabel_->setText(QStringLiteral("Warning: %1").arg(warnings.join(QStringLiteral(" | "))));
    }

    practiceView_ = new typing::ui::PracticeView(
        std::move(contentRepo), progressService_, lessonRepo, stack_);
    teachingView_ = new typing::ui::TeachingView(std::move(lessonRepo), progressService_, stack_);
    settingsView_ = new typing::ui::SettingsView(progressService_, stack_);

    stack_->addWidget(homePage_);
    stack_->addWidget(practiceView_);
    stack_->addWidget(teachingView_);
    stack_->addWidget(settingsView_);

    auto *settingsButton = new QPushButton(QStringLiteral("Accessibility & Settings (Alt+S)"), homePage_);
    settingsButton->setObjectName(QStringLiteral("homeSettingsButton"));
    settingsButton->setAccessibleName(QStringLiteral("Accessibility and settings, Alt plus S"));

    connect(practiceButton, &QPushButton::clicked, this, [this]() {
        stack_->setCurrentWidget(practiceView_);
        practiceView_->focusTypingArea();
    });
    connect(teachingButton, &QPushButton::clicked, this, [this]() {
        stack_->setCurrentWidget(teachingView_);
        if (auto *lessonList = teachingView_->findChild<QListWidget *>(QStringLiteral("lessonList"))) {
            lessonList->setFocus(Qt::OtherFocusReason);
        }
    });
    connect(settingsButton, &QPushButton::clicked, this, [this]() {
        stack_->setCurrentWidget(settingsView_);
        settingsView_->findChild<QPushButton *>(QStringLiteral("settingsBackButton"))
            ->setFocus(Qt::OtherFocusReason);
    });
    connect(practiceView_, &typing::ui::PracticeView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->setFocus(Qt::OtherFocusReason);
    });
    connect(teachingView_, &typing::ui::TeachingView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->setFocus(Qt::OtherFocusReason);
    });
    connect(settingsView_, &typing::ui::SettingsView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homeSettingsButton"))->setFocus(Qt::OtherFocusReason);
    });
    connect(settingsView_, &typing::ui::SettingsView::settingsSaved,
            this, &MainWindow::applyPreferences);

    const auto addNavigationShortcut = [this](const QString &sequence, QPushButton *button) {
        auto *shortcut = new QShortcut(QKeySequence(sequence), this);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, button, &QPushButton::click);
    };
    addNavigationShortcut(QStringLiteral("Alt+P"), practiceButton);
    addNavigationShortcut(QStringLiteral("Alt+T"), teachingButton);
    addNavigationShortcut(QStringLiteral("Alt+S"), settingsButton);

    rootLayout->addStretch();
    rootLayout->addWidget(titleLabel);
    rootLayout->addWidget(subtitleLabel);
    rootLayout->addLayout(modesRow);
    rootLayout->addWidget(settingsButton, 0, Qt::AlignHCenter);
    rootLayout->addWidget(homeStatusLabel_);
    rootLayout->addStretch();

    setCentralWidget(stack_);

    QWidget::setTabOrder(practiceButton, teachingButton);
    QWidget::setTabOrder(teachingButton, settingsButton);
    applyPreferences();
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::WindowShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, &MainWindow::navigateBack);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    event->accept();
}

void MainWindow::applyPreferences() {
    if (!progressService_) {
        return;
    }
    const auto &preferences = progressService_->profile().preferences();
    const qreal scale = static_cast<qreal>(preferences.textScalePercent) / 100.0;
    const auto widgets = findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (!widget->property("baseFontPointSize").isValid()) {
            widget->setProperty("baseFontPointSize", widget->font().pointSizeF());
        }
    }
    for (QWidget *widget : widgets) {
        QFont font = widget->font();
        font.setPointSizeF(widget->property("baseFontPointSize").toReal() * scale);
        widget->setFont(font);
    }

    QPalette palette = standardPalette_;
    if (preferences.highContrast) {
        palette.setColor(QPalette::Window, Qt::black);
        palette.setColor(QPalette::WindowText, Qt::yellow);
        palette.setColor(QPalette::Base, Qt::black);
        palette.setColor(QPalette::AlternateBase, QColor(24, 24, 24));
        palette.setColor(QPalette::Text, Qt::yellow);
        palette.setColor(QPalette::Button, Qt::black);
        palette.setColor(QPalette::ButtonText, Qt::yellow);
        palette.setColor(QPalette::Highlight, Qt::cyan);
        palette.setColor(QPalette::HighlightedText, Qt::black);
        palette.setColor(QPalette::Mid, Qt::yellow);
        palette.setColor(QPalette::ToolTipBase, Qt::yellow);
        palette.setColor(QPalette::ToolTipText, Qt::black);
    }
    QApplication::setPalette(palette);
    setPalette(palette);
    practiceView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled, preferences.highContrast);
    teachingView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled, preferences.highContrast);
}

void MainWindow::navigateBack() {
    QWidget *current = stack_->currentWidget();
    if (current == practiceView_) {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->setFocus(Qt::OtherFocusReason);
    } else if (current == settingsView_) {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homeSettingsButton"))->setFocus(Qt::OtherFocusReason);
    } else if (current == teachingView_) {
        if (!teachingView_->isCoursePageVisible()) {
            teachingView_->returnToCourseList();
        } else {
            stack_->setCurrentWidget(homePage_);
            findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->setFocus(Qt::OtherFocusReason);
        }
    }
}
