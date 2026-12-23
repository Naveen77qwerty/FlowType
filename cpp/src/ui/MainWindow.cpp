#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include "application/KeyboardLayout.h"
#include "application/PracticeContentPool.h"
#include "application/ProgressService.h"
#include "infrastructure/JsonLessonContentRepository.h"
#include "infrastructure/JsonPracticeContentRepository.h"
#include "infrastructure/JsonUserDirectory.h"
#include "infrastructure/ResourceLocator.h"
#include "ui/FingerColors.h"
#include "ui/FontLibrary.h"
#include "ui/LiveTypingWidget.h"
#include "ui/KeyboardWidget.h"
#include "ui/SettingsView.h"
#include "ui/SplashView.h"
#include "ui/PracticeView.h"
#include "ui/TeachingView.h"
#include "ui/TypewriterText.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFont>
#include <QIcon>
#include <QFontDatabase>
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
#include <QLayout>
#include <QListWidget>
#include <QMargins>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>

#include <memory>
#include <stdexcept>
#include <vector>

namespace {

/// Where a content file is: beside the program, in a bundle or in an install tree (see ResourceLocator.h). The test
/// programs run from the build tree without a copy of the content, so they also name the source folder; the shipped
/// program does not, so it never carries a path from the machine that built it.
QString locateResource(const QString &relativePath) {
    const QString found = typing::infrastructure::findResource(QCoreApplication::applicationDirPath(), relativePath);
#ifdef TYPING_RESOURCES_DIR
    const QString source = QStringLiteral(TYPING_RESOURCES_DIR) + QLatin1Char('/') + relativePath;
    if (!QFileInfo::exists(found) && QFileInfo::exists(source)) {
        return source;
    }
#endif
    return found;
}

std::shared_ptr<typing::application::ContentRepository> createPracticeRepository(QString &errorOut) {
    const QString chosenPath = locateResource(QStringLiteral("practice/prompts.json"));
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
    const QString chosenPath = locateResource(QStringLiteral("lessons/foundation.json"));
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
      defaultFontFamily_(QApplication::font().family()),
      standardPalette_(typing::ui::theme::systemPalette()) {
    setWindowTitle(QStringLiteral("FlowType_"));
    setWindowIcon(QIcon(locateResource(QStringLiteral("icons/flowtype.png"))));
    resize(1280, 800);
    setMinimumSize(560, 440);  // pages scroll below their natural size

    stack_ = new QStackedWidget(this);

    homePage_ = new QWidget(stack_);
    auto *homeOuterLayout = new QVBoxLayout(homePage_);
    homeOuterLayout->setContentsMargins(32, 28, 32, 28);
    // One framed panel fills the page and its contents are spread over it, so the home never looks empty.
    auto *homeContent = new QFrame(homePage_);
    homeContent->setObjectName(QStringLiteral("homeFrame"));
    homeContent->setStyleSheet(QStringLiteral("QFrame#homeFrame { border: 1px solid palette(midlight); border-radius: 16px; }"));
    auto *rootLayout = new QVBoxLayout(homeContent);
    rootLayout->setContentsMargins(40, 28, 40, 20);
    rootLayout->setSpacing(24);
    // Like the other pages, the home scrolls instead of squeezing when the window is small or the text is large.
    auto *homeScroll = new QScrollArea(homePage_);
    homeScroll->setObjectName(QStringLiteral("homeScrollArea"));
    homeScroll->setFrameShape(QFrame::NoFrame);
    homeScroll->setWidgetResizable(true);
    homeScroll->setFocusPolicy(Qt::NoFocus);
    homeScroll->setWidget(homeContent);
    homeOuterLayout->addWidget(homeScroll, 1);

    // The app is called FlowType_: the trailing underscore is the typing cursor and part of the name.
    auto *titleLabel = new typing::ui::typewriter::TypewriterLabel(QStringLiteral("FlowType_"), homePage_);
    titleLabel->setObjectName(QStringLiteral("homeTitleLabel"));
    titleLabel->setAccessibleName(QStringLiteral("FlowType_"));
    typing::ui::theme::setTextRole(titleLabel, typing::ui::theme::TextRole::Title);
    {
        QFont titleFont = titleLabel->font();
        titleFont.setPointSize(34);
        titleLabel->setFont(titleFont);
    }
    titleLabel->setAlignment(Qt::AlignCenter);

    auto *subtitleLabel = new typing::ui::typewriter::TypewriterLabel(
        QStringLiteral("Practice with live feedback, or follow a guided course from the first key to full sentences."),
        homePage_);
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setWordWrap(true);
    subtitleLabel->setMaximumWidth(520);
    const auto makeRule = [this]() {
        auto *rule = new QFrame(homePage_);
        rule->setFixedHeight(1);
        rule->setStyleSheet(QStringLiteral("background: palette(midlight); border: none;"));
        return rule;
    };
    auto *subtitleRow = new QHBoxLayout();
    subtitleRow->setSpacing(20);
    subtitleRow->addWidget(makeRule(), 1);
    subtitleRow->addWidget(subtitleLabel, 3);  // a wrapping label would otherwise shrink to a narrow column
    subtitleRow->addWidget(makeRule(), 1);

    auto *modesRow = new QHBoxLayout();
    modesRow->setSpacing(24);

    auto *practiceBox = new QFrame(homeContent);
    practiceBox->setObjectName(QStringLiteral("homePracticeCard"));
    practiceBox->setFrameShape(QFrame::StyledPanel);
    practiceBox->setStyleSheet(typing::ui::theme::cardStyleSheet(QStringLiteral("QFrame#homePracticeCard"), 24));
    auto *practiceLayout = new QVBoxLayout(practiceBox);
    auto *practiceTitle = new typing::ui::typewriter::TypewriterLabel(QStringLiteral("> Practice"), practiceBox);
    typing::ui::theme::setTextRole(practiceTitle, typing::ui::theme::TextRole::Subheading);
    practiceLayout->addWidget(practiceTitle);
    auto *practiceDescription = new typing::ui::typewriter::TypewriterLabel(
        QStringLiteral("Varied typing passages with immediate character-level feedback."), practiceBox);
    practiceDescription->setWordWrap(true);
    practiceLayout->addWidget(practiceDescription);
    practiceLayout->addStretch();  // the key hint and the button sit at the bottom of the card
    auto *practiceShortcut = new typing::ui::typewriter::TypewriterLabel(QStringLiteral("Press P to select, Enter to open"), practiceBox);
    practiceShortcut->setWordWrap(true);
    practiceLayout->addWidget(practiceShortcut);
    auto *practiceButton = new typing::ui::typewriter::TypewriterButton(QStringLiteral("▶ Start practice"), practiceBox);
    typing::ui::theme::setPrimary(practiceButton);
    practiceButton->setObjectName(QStringLiteral("homePracticeButton"));
    practiceButton->setAccessibleName(QStringLiteral("Start practice. Press P to select it, then Enter"));
    practiceLayout->addWidget(practiceButton);

    auto *teachingBox = new QFrame(homeContent);
    teachingBox->setObjectName(QStringLiteral("homeTeachingCard"));
    teachingBox->setFrameShape(QFrame::StyledPanel);
    teachingBox->setStyleSheet(typing::ui::theme::cardStyleSheet(QStringLiteral("QFrame#homeTeachingCard"), 24));
    auto *teachingLayout = new QVBoxLayout(teachingBox);
    auto *teachingTitle = new typing::ui::typewriter::TypewriterLabel(QStringLiteral("> Lessons"), teachingBox);
    typing::ui::theme::setTextRole(teachingTitle, typing::ui::theme::TextRole::Subheading);
    teachingLayout->addWidget(teachingTitle);
    auto *teachingDescription = new typing::ui::typewriter::TypewriterLabel(
        QStringLiteral("Build typing skills through short guided lessons and focused practice."), teachingBox);
    teachingDescription->setWordWrap(true);
    teachingLayout->addWidget(teachingDescription);
    teachingLayout->addStretch();
    auto *teachingShortcut = new typing::ui::typewriter::TypewriterLabel(QStringLiteral("Press L to select, Enter to open"), teachingBox);
    teachingShortcut->setWordWrap(true);
    teachingLayout->addWidget(teachingShortcut);
    auto *teachingButton = new typing::ui::typewriter::TypewriterButton(QStringLiteral("▶ Start lessons"), teachingBox);
    typing::ui::theme::setPrimary(teachingButton);
    teachingButton->setObjectName(QStringLiteral("homeTeachingButton"));
    teachingButton->setAccessibleName(QStringLiteral("Start lessons. Press L to select it, then Enter"));
    teachingLayout->addWidget(teachingButton);

    for (QFrame *card : {practiceBox, teachingBox}) {
        card->setMinimumHeight(240);
        card->setMaximumHeight(460);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    modesRow->addWidget(practiceBox, 1);
    modesRow->addWidget(teachingBox, 1);

    homeStatusLabel_ = new QLabel(homePage_);  // only shown when something failed to load
    homeStatusLabel_->setVisible(false);
    homeStatusLabel_->setAlignment(Qt::AlignCenter);
    homeStatusLabel_->setWordWrap(true);

    QString loadError;
    auto contentRepo = createPracticeRepository(loadError);
    QString lessonLoadError;
    auto lessonRepo = createLessonRepository(lessonLoadError);

    if (!progressService_) {
        progressService_ = typing::application::ProgressService::forUsers(
            std::make_shared<typing::infrastructure::JsonUserDirectory>());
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
    teachingView_ = new typing::ui::TeachingView(lessonRepo, progressService_, stack_);
    settingsView_ = new typing::ui::SettingsView(progressService_, lessonRepo, stack_);

    stack_->addWidget(homePage_);
    stack_->addWidget(practiceView_);
    stack_->addWidget(teachingView_);
    stack_->addWidget(settingsView_);

    auto *settingsButton = new typing::ui::typewriter::TypewriterButton(QStringLiteral("Accessibility and settings (S)"), homeContent);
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
    connect(settingsButton, &QPushButton::clicked, this, [this]() { openSettings(homePage_); });
    connect(practiceView_, &typing::ui::PracticeView::settingsRequested, this, [this]() { openSettings(practiceView_); });
    connect(practiceView_, &typing::ui::PracticeView::layoutChosen, this, &MainWindow::chooseKeyboardLayout);
    connect(teachingView_, &typing::ui::TeachingView::layoutChosen, this, &MainWindow::chooseKeyboardLayout);
    connect(teachingView_, &typing::ui::TeachingView::settingsRequested, this, [this]() { openSettings(teachingView_); });
    connect(practiceView_, &typing::ui::PracticeView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homePracticeButton"))->setFocus(Qt::OtherFocusReason);
    });
    connect(teachingView_, &typing::ui::TeachingView::backRequested, this, [this]() {
        stack_->setCurrentWidget(homePage_);
        findChild<QPushButton *>(QStringLiteral("homeTeachingButton"))->setFocus(Qt::OtherFocusReason);
    });
    connect(settingsView_, &typing::ui::SettingsView::backRequested, this, &MainWindow::closeSettings);
    connect(settingsView_, &typing::ui::SettingsView::settingsSaved, this, [this]() { applyPreferences(); });
    // While settings are open the app wears the look the form shows, saved or not.
    connect(settingsView_, &typing::ui::SettingsView::lookPreviewed, this,
            [this](const typing::domain::ProfilePreferences &look) { applyPreferences(look); });
    connect(settingsView_, &typing::ui::SettingsView::activeUserChanged, this, [this]() {
        applyPreferences();  // each user has their own settings
        practiceView_->refreshForUser();
        teachingView_->refreshForUser();
    });

    // Home page keys: P, L and S highlight a choice, Enter opens the highlighted one (as on every page). These are plain letters, so
    // they are only enabled while the home page is showing; everywhere else the letters belong to typing.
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

    // Footer: settings on the left, how to move around on the right, under a rule.
    QString navigationText = QStringLiteral("Arrow keys to move • Enter to select");
#ifndef Q_OS_MACOS  // a Mac has Cmd+Q in its application menu; elsewhere the hint says how to quit without a title bar
    navigationText += QStringLiteral(" • %1 to quit").arg(QKeySequence(Qt::CTRL | Qt::Key_Q).toString(QKeySequence::NativeText));
#endif
    auto *navigationHint = new typing::ui::typewriter::TypewriterLabel(navigationText, homePage_);
    navigationHint->setWordWrap(true);  // large text wraps the hint instead of widening the page
    navigationHint->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    auto *footerRow = new QHBoxLayout();
    footerRow->addWidget(settingsButton);
    footerRow->addWidget(navigationHint, 1);

    // Typing animation. When the home appears the name types first, then the subtitle, then both cards together, then the
    // footer. Selecting a card types that card out again. Leaving the home shows everything in full, so nothing is left half typed.
    namespace tw = typing::ui::typewriter;
    auto *homeTyping = new tw::Sequence(this);
    homeTyping->addGroup({titleLabel}, 1, 5);  // the name types one character at a time so it can be watched
    homeTyping->addGroup({subtitleLabel});
    homeTyping->addGroup({practiceTitle, practiceDescription, practiceShortcut, practiceButton, teachingTitle,
                          teachingDescription, teachingShortcut, teachingButton});
    homeTyping->addGroup({settingsButton, navigationHint});
    auto *practiceTyping = new tw::Sequence(this);
    practiceTyping->addGroup({practiceTitle, practiceDescription, practiceShortcut, practiceButton});
    auto *teachingTyping = new tw::Sequence(this);
    teachingTyping->addGroup({teachingTitle, teachingDescription, teachingShortcut, teachingButton});
    auto *settingsTyping = new tw::Sequence(this);
    settingsTyping->addGroup({settingsButton});
    const std::vector<tw::Sequence *> selectionTyping{practiceTyping, teachingTyping, settingsTyping};
    homePage_->installEventFilter(new tw::VisibilityNotifier(
        homePage_,
        [homeTyping, selectionTyping]() {
            for (tw::Sequence *sequence : selectionTyping) {
                sequence->finish();
            }
            homeTyping->start();
        },
        [homeTyping, selectionTyping]() {
            homeTyping->finish();
            for (tw::Sequence *sequence : selectionTyping) {
                sequence->finish();
            }
        }));
    connect(qApp, &QApplication::focusChanged, this,
            [homeTyping, practiceButton, teachingButton, settingsButton, practiceTyping, teachingTyping,
             settingsTyping](QWidget *before, QWidget *now) {
                if (homeTyping->isRunning() || before == now) {
                    return;
                }
                if (now == practiceButton) {
                    practiceTyping->start();
                } else if (now == teachingButton) {
                    teachingTyping->start();
                } else if (now == settingsButton) {
                    settingsTyping->start();
                }
            });

    rootLayout->addStretch(1);
    rootLayout->addWidget(titleLabel);
    rootLayout->addLayout(subtitleRow);
    rootLayout->addLayout(modesRow, 4);
    rootLayout->addWidget(homeStatusLabel_);
    rootLayout->addStretch(1);
    rootLayout->addWidget(makeRule());
    rootLayout->addLayout(footerRow);

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
    // Windows and macOS draw a title bar with a close button. On Linux a tiling compositor (Hyprland, sway, i3) draws
    // none, so a small close button sits in a strip above the pages. A desktop that does draw a title bar shows both.
    auto *central = new QWidget(this);
    auto *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);
    auto *closeStrip = new QHBoxLayout();
    closeStrip->setContentsMargins(12, 8, 12, 0);
    // The same push button as every other page's, so its size, focus ring and colours match them.
    auto *closeButton = new QPushButton(QStringLiteral("\u00D7"), central);
    closeButton->setObjectName(QStringLiteral("windowCloseButton"));
    closeButton->setToolTip(QStringLiteral("Close FlowType (Ctrl+Q)"));
    closeButton->setAccessibleName(QStringLiteral("Close FlowType"));
    closeButton->setAccessibleDescription(QStringLiteral("Closes the window. Same as Ctrl+Q."));
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setFixedWidth(52);
    QFont closeFont = closeButton->font();
    closeFont.setPointSize(closeFont.pointSize() + 4);
    closeButton->setFont(closeFont);
    closeButton->setStyleSheet(typing::ui::theme::focusButtonStyleSheet());
    connect(closeButton, &QPushButton::clicked, this, &QWidget::close);
    closeStrip->addStretch(1);
    closeStrip->addWidget(closeButton);
    centralLayout->addLayout(closeStrip);
    centralLayout->addWidget(stack_, 1);
    setCentralWidget(central);
#else
    setCentralWidget(stack_);
#endif
    applyControlStyles(standardPalette_);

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
        // The close button appears once the app has loaded, not over the loading screen.
        if (auto *closeButton = findChild<QPushButton *>(QStringLiteral("windowCloseButton"))) {
            closeButton->setVisible(false);
        }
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

    // Window controls. The title bar's minimise, maximise and close buttons come from the desktop: Windows, macOS, GNOME
    // and KDE draw them, but a tiling compositor (Hyprland, sway, i3) draws no title bars at all. So quitting and full
    // screen also have keys. A Mac already has Cmd+Q in its application menu, which would clash with a second shortcut.
#ifndef Q_OS_MACOS
    auto *quitShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    quitShortcut->setContext(Qt::WindowShortcut);
    connect(quitShortcut, &QShortcut::activated, this, &QWidget::close);
#endif
    auto *fullScreenShortcut = new QShortcut(QKeySequence(Qt::Key_F11), this);
    fullScreenShortcut->setContext(Qt::WindowShortcut);
    connect(fullScreenShortcut, &QShortcut::activated, this,
            [this]() { isFullScreen() ? showNormal() : showFullScreen(); });
}

void MainWindow::openSettings(QWidget *from) {
    settingsReturnTo_ = from;
    stack_->setCurrentWidget(settingsView_);
    settingsView_->findChild<QPushButton *>(QStringLiteral("settingsBackButton"))->setFocus(Qt::OtherFocusReason);
}

void MainWindow::chooseKeyboardLayout(const QString &layoutId) {
    if (!progressService_ || progressService_->profile().preferences().keyboardLayout == layoutId.toStdString()) {
        return;
    }
    typing::domain::ProfilePreferences preferences = progressService_->profile().preferences();
    preferences.keyboardLayout = layoutId.toStdString();
    const auto saved = progressService_->updatePreferences(preferences);
    settingsView_->reloadSavedPreferences();  // the settings page must show what is now saved
    applyPreferences();
    if (!saved.ok) {  // the layout is in use for this session; say that it was not kept
        homeStatusLabel_->setText(QStringLiteral("Warning: the keyboard layout was not saved: %1")
                                      .arg(QString::fromStdString(saved.errorMessage)));
        homeStatusLabel_->setVisible(true);
    }
}

void MainWindow::closeSettings() {
    QWidget *target = settingsReturnTo_ ? settingsReturnTo_.data() : homePage_;
    settingsReturnTo_.clear();
    stack_->setCurrentWidget(target);
    if (target == practiceView_) {
        practiceView_->focusTypingArea();
    } else if (target == teachingView_) {
        teachingView_->restoreFocus();
    } else {
        findChild<QPushButton *>(QStringLiteral("homeSettingsButton"))->setFocus(Qt::OtherFocusReason);
    }
}

void MainWindow::showHome() {
    if (auto *closeButton = findChild<QPushButton *>(QStringLiteral("windowCloseButton"))) {
        closeButton->setVisible(true);
    }
    stack_->setCurrentWidget(homePage_);
    if (auto *button = findChild<QPushButton *>(QStringLiteral("homePracticeButton"))) {
        button->setFocus(Qt::OtherFocusReason);
    }
}

void MainWindow::closeEvent(QCloseEvent *event) {
    event->accept();
}

void MainWindow::applyControlStyles(const QPalette &palette) {
    // One look for every control on every page: buttons, selection menus, pop-up menus, text boxes, lists, check boxes
    // and scroll bars. Its arrows and ticks are images in the palette's own colours, so it is made again whenever the
    // palette changes.
    stack_->setStyleSheet(typing::ui::theme::controlStyleSheet(palette));
}

void MainWindow::applyPreferences() {
    if (!progressService_) {
        return;
    }
    applyPreferences(progressService_->profile().preferences());
}

void MainWindow::applyPreferences(const typing::domain::ProfilePreferences &preferences) {
    const qreal scale = static_cast<qreal>(preferences.textScalePercent) / 100.0;
    // Fonts the learner added are loaded first, so a saved family is available before it is applied. A family that
    // is no longer installed (its file was moved) falls back to the default.
    for (const std::string &file : preferences.customFontFiles) {
        typing::ui::fonts::registerFile(QString::fromStdString(file));
    }
    QString family = QString::fromStdString(preferences.fontFamily);
    if (!family.isEmpty() && !QFontDatabase::families().contains(family)) {
        family.clear();
    }
    // The keyboard layout: the board and the lessons follow it. A lesson in progress is left (see refreshForLayout), so
    // only a real change does anything; settings are only reachable from the home page, where no lesson is open.
    const typing::application::KeyboardLayout &layout =
        typing::application::KeyboardLayout::byId(preferences.keyboardLayout);
    const bool layoutChanged = &layout != &typing::application::KeyboardLayout::current();
    typing::application::KeyboardLayout::setCurrent(layout);
    if (layoutChanged) {
        teachingView_->refreshForLayout();
        practiceView_->refreshForLayout();
    }
    const auto widgets = findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (!widget->property("baseFontPointSize").isValid()) {
            widget->setProperty("baseFontPointSize", widget->font().pointSizeF());
            widget->setProperty("baseFontFamily", widget->font().family());
        }
    }
    for (QWidget *widget : widgets) {
        QFont font = widget->font();
        font.setPointSizeF(widget->property("baseFontPointSize").toReal() * scale);
        font.setFamily(family.isEmpty() ? widget->property("baseFontFamily").toString() : family);
        widget->setFont(font);
    }
    // Dialogs and drop-down lists are not children of the window, so they follow the application font.
    QFont applicationFont = QApplication::font();
    applicationFont.setFamily(family.isEmpty() ? defaultFontFamily_ : family);
    QApplication::setFont(applicationFont);

    // The look: the scheme, the accents, the corners and the spacing are read by every painted widget and style sheet.
    // With the "system" appearance, Color uses the system palette and Monochrome the same palette in greys, so no
    // system accent colour survives in a monochrome app; the other themes use their own palette for the system's light
    // or dark. A chosen accent then replaces the highlight in every theme.
    namespace theme = typing::ui::theme;
    theme::activeScheme() = theme::schemeFromId(preferences.colorScheme);
    auto &accents = typing::ui::customFingerAccents();
    for (std::size_t i = 0; i < accents.size(); ++i) {
        accents[i] = i < preferences.fingerAccents.size() && !preferences.fingerAccents[i].empty()
                         ? QColor(QString::fromStdString(preferences.fingerAccents[i]))
                         : QColor();
    }
    theme::customAccent() =
        preferences.accentColor.empty() ? QColor() : QColor(QString::fromStdString(preferences.accentColor));
    theme::activeCorners() = preferences.cornerStyle == "square" ? theme::Corners::Square : theme::Corners::Rounded;
    theme::activeDensity() = preferences.density == "compact" ? theme::Density::Compact : theme::Density::Comfortable;
    const bool explicitAppearance = preferences.appearance == "light" || preferences.appearance == "dark";
    const bool ownPalette = theme::themeSpec(theme::activeScheme()) != nullptr;
    const QPalette base = explicitAppearance ? theme::appearancePalette(preferences.appearance == "dark", theme::activeScheme())
                          : ownPalette ? theme::appearancePalette(standardPalette_.color(QPalette::Window).lightness() < 128,
                                                                  theme::activeScheme())
                                       : standardPalette_;
    QPalette palette = theme::activeScheme() == theme::ColorScheme::Monochrome ? theme::grayscale(base) : base;
    if (theme::customAccent().isValid()) {
        theme::setAccent(palette, theme::customAccent());
    }
    QApplication::setPalette(palette);
    setPalette(palette);
    applyControlStyles(palette);
    // Spacing: every layout keeps its design gaps and margins, and Compact shrinks them. A spacing of -1 comes from the
    // style and is left to it.
    for (QLayout *layout : centralWidget()->findChildren<QLayout *>()) {
        if (!layout->property("designSpacing").isValid()) {
            layout->setProperty("designSpacing", layout->spacing());
            layout->setProperty("designMargins", QVariant::fromValue(layout->contentsMargins()));
        }
        if (const int spacing = layout->property("designSpacing").toInt(); spacing >= 0) {
            layout->setSpacing(theme::spaced(spacing));
        }
        const QMargins margins = layout->property("designMargins").value<QMargins>();
        layout->setContentsMargins(theme::spaced(margins.left()), theme::spaced(margins.top()),
                                   theme::spaced(margins.right()), theme::spaced(margins.bottom()));
    }
    // Style sheets resolve palette colours and font-relative sizes when they are applied, so re-apply them, shaped for
    // the corners and spacing.
    for (QWidget *widget : widgets) {
        if (!widget->styleSheet().isEmpty()) {
            widget->setStyleSheet(theme::shaped(widget->styleSheet()));
        }
        widget->update();  // custom-painted widgets pick up new accents even when the palette did not change
    }
    practiceView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled);
    teachingView_->typingWidget()->setAccessibilityPreferences(
        preferences.showCharacterFeedback, preferences.soundEnabled);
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
