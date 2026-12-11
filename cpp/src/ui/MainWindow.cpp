#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include "application/PracticeContentPool.h"
#include "application/ProgressService.h"
#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonPracticeContentRepository.h"
#include "infrastructure/JsonProgressRepository.h"
#include "ui/LiveTypingWidget.h"
#include "ui/KeyboardWidget.h"
#include "ui/SettingsView.h"
#include "ui/SplashView.h"
#include "ui/PracticeView.h"
#include "ui/TeachingView.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFont>
#include <QGroupBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPalette>
#include <QScrollArea>
#include <QShortcut>
#include <QTimer>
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

/// Enter presses whichever push or tool button has keyboard focus, on every page of the window.
/// Qt only does this for default buttons outside dialogs; dialogs and the typing area keep their own handling.
class EnterClicksFocusedButton final : public QObject {
public:
    explicit EnterClicksFocusedButton(QWidget *window) : QObject(window), window_(window) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() != QEvent::KeyPress) {
            return false;
        }
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        if ((keyEvent->key() != Qt::Key_Return && keyEvent->key() != Qt::Key_Enter) || keyEvent->isAutoRepeat() ||
            (keyEvent->modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier) {
            return false;
        }
        // A key sent to the window itself (no child took it) is meant for the focused widget.
        auto *button = qobject_cast<QAbstractButton *>(watched == window_ ? QApplication::focusWidget() : watched);
        if (!button || qobject_cast<QCheckBox *>(button) || button->window() != window_ || !button->isVisible() ||
            !button->isEnabled()) {
            return false;
        }
        button->click();
        return true;
    }

private:
    QWidget *window_;
};

}  // namespace

MainWindow::MainWindow(
    QWidget *parent,
    std::shared_ptr<typing::application::ProgressService> progressService,
    int splashMilliseconds)
    : QMainWindow(parent),
      progressService_(std::move(progressService)),
      standardPalette_(QApplication::palette()) {
    setWindowTitle(QStringLiteral("FlowType"));
    resize(1280, 800);
    setMinimumSize(560, 440);  // pages scroll below their natural size

    stack_ = new QStackedWidget(this);

    homePage_ = new QWidget(stack_);
    auto *homeOuterLayout = new QHBoxLayout(homePage_);
    homeOuterLayout->setContentsMargins(32, 28, 32, 28);
    auto *homeContent = new QWidget(homePage_);
    homeContent->setMaximumWidth(720);
    auto *rootLayout = new QVBoxLayout(homeContent);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(20);
    homeOuterLayout->addStretch();
    homeOuterLayout->addWidget(homeContent, 0, Qt::AlignVCenter);
    homeOuterLayout->addStretch();

    auto *titleLabel = new QLabel(QStringLiteral("FlowType"), homePage_);
    titleLabel->setObjectName(QStringLiteral("homeTitleLabel"));
    typing::ui::theme::setTextRole(titleLabel, typing::ui::theme::TextRole::Title);
    titleLabel->setAlignment(Qt::AlignCenter);

    auto *subtitleLabel = new QLabel(
        QStringLiteral("Practice with live feedback, or follow a guided course from the first key to full sentences."),
        homePage_);
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setWordWrap(true);

    auto *modesRow = new QHBoxLayout();
    modesRow->setSpacing(16);

    auto *practiceBox = new QFrame(homeContent);
    practiceBox->setObjectName(QStringLiteral("homePracticeCard"));
    practiceBox->setFrameShape(QFrame::StyledPanel);
    practiceBox->setStyleSheet(typing::ui::theme::cardStyleSheet(QStringLiteral("QFrame#homePracticeCard"), 12));
    auto *practiceLayout = new QVBoxLayout(practiceBox);
    auto *practiceTitle = new QLabel(QStringLiteral("Practice"), practiceBox);
    typing::ui::theme::setTextRole(practiceTitle, typing::ui::theme::TextRole::Subheading);
    practiceLayout->addWidget(practiceTitle);
    auto *practiceDescription = new QLabel(
        QStringLiteral("Varied typing passages with immediate character-level feedback."), practiceBox);
    practiceDescription->setWordWrap(true);
    practiceLayout->addWidget(practiceDescription);
    auto *practiceShortcut = new QLabel(QStringLiteral("Press P to select, Enter to open"), practiceBox);
    practiceShortcut->setWordWrap(true);
    practiceLayout->addWidget(practiceShortcut);
    auto *practiceButton = new QPushButton(QStringLiteral("Start practice"), practiceBox);
    typing::ui::theme::setPrimary(practiceButton);
    practiceButton->setMinimumHeight(44);
    practiceButton->setObjectName(QStringLiteral("homePracticeButton"));
    practiceButton->setAccessibleName(QStringLiteral("Start practice. Press P to select it, then Enter"));
    practiceLayout->addWidget(practiceButton);
    practiceLayout->addStretch();

    auto *teachingBox = new QFrame(homeContent);
    teachingBox->setObjectName(QStringLiteral("homeTeachingCard"));
    teachingBox->setFrameShape(QFrame::StyledPanel);
    teachingBox->setStyleSheet(typing::ui::theme::cardStyleSheet(QStringLiteral("QFrame#homeTeachingCard"), 12));
    auto *teachingLayout = new QVBoxLayout(teachingBox);
    auto *teachingTitle = new QLabel(QStringLiteral("Lessons"), teachingBox);
    typing::ui::theme::setTextRole(teachingTitle, typing::ui::theme::TextRole::Subheading);
    teachingLayout->addWidget(teachingTitle);
    auto *teachingDescription = new QLabel(
        QStringLiteral("Build typing skills through short guided lessons and focused practice."), teachingBox);
    teachingDescription->setWordWrap(true);
    teachingLayout->addWidget(teachingDescription);
    auto *teachingShortcut = new QLabel(QStringLiteral("Press L to select, Enter to open"), teachingBox);
    teachingShortcut->setWordWrap(true);
    teachingLayout->addWidget(teachingShortcut);
    auto *teachingButton = new QPushButton(QStringLiteral("Start lessons"), teachingBox);
    typing::ui::theme::setPrimary(teachingButton);
    teachingButton->setMinimumHeight(44);
    teachingButton->setObjectName(QStringLiteral("homeTeachingButton"));
    teachingButton->setAccessibleName(QStringLiteral("Start lessons. Press L to select it, then Enter"));
    teachingLayout->addWidget(teachingButton);
    teachingLayout->addStretch();

    modesRow->addWidget(practiceBox);
    modesRow->addWidget(teachingBox);

    homeStatusLabel_ = new QLabel(homePage_);  // only shown when something failed to load
    homeStatusLabel_->setVisible(false);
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
        warnings << QStringLiteral("Lessons: %1").arg(lessonLoadError);
        teachingButton->setEnabled(false);
    }
    if (!warnings.isEmpty()) {
        homeStatusLabel_->setText(QStringLiteral("Warning: %1").arg(warnings.join(QStringLiteral(" | "))));
        homeStatusLabel_->setVisible(true);
    }

    practiceView_ = new typing::ui::PracticeView(
        std::move(contentRepo), progressService_, lessonRepo, stack_);
    teachingView_ = new typing::ui::TeachingView(std::move(lessonRepo), progressService_, stack_);
    settingsView_ = new typing::ui::SettingsView(progressService_, stack_);

    stack_->addWidget(homePage_);
    stack_->addWidget(practiceView_);
    stack_->addWidget(teachingView_);
    stack_->addWidget(settingsView_);

    auto *settingsButton = new QPushButton(QStringLiteral("Accessibility and settings (S)"), homeContent);
    settingsButton->setObjectName(QStringLiteral("homeSettingsButton"));
    settingsButton->setAccessibleName(QStringLiteral("Accessibility and settings. Press S to select it, then Enter"));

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

    // Home page keys: P, L and S highlight a choice, Enter opens the highlighted one (as on every page). These are plain letters, so
    // they are only enabled while the home page is showing; everywhere else the letters belong to typing.
    for (QPushButton *button : {practiceButton, teachingButton, settingsButton}) {
        button->setStyleSheet(typing::ui::theme::focusButtonStyleSheet());
    }
    std::vector<QShortcut *> homeShortcuts;
    const auto addSelectShortcut = [this, &homeShortcuts](Qt::Key key, QPushButton *button) {
        auto *shortcut = new QShortcut(QKeySequence(key), this);
        shortcut->setContext(Qt::WindowShortcut);
        connect(shortcut, &QShortcut::activated, button, [button]() { button->setFocus(Qt::ShortcutFocusReason); });
        homeShortcuts.push_back(shortcut);
    };
    addSelectShortcut(Qt::Key_P, practiceButton);
    addSelectShortcut(Qt::Key_L, teachingButton);
    addSelectShortcut(Qt::Key_S, settingsButton);
    const auto updateHomeShortcuts = [this, homeShortcuts]() {
        const bool onHome = stack_->currentWidget() == homePage_;
        for (QShortcut *shortcut : homeShortcuts) {
            shortcut->setEnabled(onHome);
        }
    };
    connect(stack_, &QStackedWidget::currentChanged, this, updateHomeShortcuts);
    updateHomeShortcuts();

    // The highlighted choice also lights its card.
    connect(qApp, &QApplication::focusChanged, this,
            [practiceBox, teachingBox, practiceButton, teachingButton](QWidget *, QWidget *now) {
                using typing::ui::theme::cardStyleSheet;
                practiceBox->setStyleSheet(cardStyleSheet(QStringLiteral("QFrame#homePracticeCard"), 12,
                                                          typing::ui::theme::metrics::cardRadius, now == practiceButton));
                teachingBox->setStyleSheet(cardStyleSheet(QStringLiteral("QFrame#homeTeachingCard"), 12,
                                                          typing::ui::theme::metrics::cardRadius, now == teachingButton));
            });

    rootLayout->addStretch();
    rootLayout->addWidget(titleLabel);
    rootLayout->addWidget(subtitleLabel);
    rootLayout->addLayout(modesRow);
    rootLayout->addWidget(settingsButton, 0, Qt::AlignHCenter);
    rootLayout->addWidget(homeStatusLabel_);
    rootLayout->addStretch();

    setCentralWidget(stack_);
    stack_->setStyleSheet(typing::ui::theme::focusButtonStyleSheet());  // one button look on every page

    QWidget::setTabOrder(practiceButton, teachingButton);
    QWidget::setTabOrder(teachingButton, settingsButton);

    if (splashMilliseconds > 0) {
        splashView_ = new typing::ui::SplashView(stack_);
        stack_->addWidget(splashView_);
    }
    applyPreferences();
    if (splashView_) {
        stack_->setCurrentWidget(splashView_);
        connect(splashView_, &typing::ui::SplashView::finished, this, &MainWindow::showHome);
        splashView_->start(splashMilliseconds);
    }
    qApp->installEventFilter(new EnterClicksFocusedButton(this));
    // Keyboard focus must stay visible: when it lands on a widget below the fold of a scrolling page (large text,
    // small window), scroll the page to it. Deferred one turn so the page has laid out the widget first.
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *now) {
        if (!now || now->window() != this) {
            return;
        }
        QTimer::singleShot(0, now, [now]() {
            for (QWidget *parent = now->parentWidget(); parent; parent = parent->parentWidget()) {
                if (auto *scroll = qobject_cast<QScrollArea *>(parent)) {
                    scroll->ensureWidgetVisible(now, 16, 16);
                    return;
                }
            }
        });
    });
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::WindowShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, &MainWindow::navigateBack);
}

void MainWindow::showHome() {
    stack_->setCurrentWidget(homePage_);
    if (auto *button = findChild<QPushButton *>(QStringLiteral("homePracticeButton"))) {
        button->setFocus(Qt::OtherFocusReason);
    }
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
    // Style sheets resolve palette(...) when they are applied, so re-apply them to pick up the new colours.
    for (QWidget *widget : widgets) {
        if (!widget->styleSheet().isEmpty()) {
            widget->setStyleSheet(widget->styleSheet());
        }
    }
    practiceView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled, preferences.highContrast);
    teachingView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled, preferences.highContrast);
    if (auto *practiceKeyboard = practiceView_->findChild<typing::ui::KeyboardWidget *>(
            QStringLiteral("onScreenKeyboard"))) {
        practiceKeyboard->setHighContrast(preferences.highContrast);
    }
    if (auto *teachingKeyboard = teachingView_->findChild<typing::ui::KeyboardWidget *>(
            QStringLiteral("onScreenKeyboard"))) {
        teachingKeyboard->setHighContrast(preferences.highContrast);
    }
}

void MainWindow::navigateBack() {
    QWidget *current = stack_->currentWidget();
    if (current == practiceView_) {
        practiceView_->requestBack();
    } else if (current == settingsView_) {
        settingsView_->requestBack();
    } else if (current == teachingView_) {
        if (!teachingView_->isCoursePageVisible()) {
            teachingView_->requestReturnToCourseList();
        } else {
            stack_->setCurrentWidget(homePage_);
            findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->setFocus(Qt::OtherFocusReason);
        }
    }
}
