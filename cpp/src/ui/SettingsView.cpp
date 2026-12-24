#include "ui/SettingsView.h"
#include "application/UserStats.h"
#include "ui/FingerColors.h"
#include "ui/FontLibrary.h"
#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QIcon>
#include <QPixmap>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>
#include <vector>

namespace typing::ui {

namespace {

/// "WPM 42.1 · Accuracy 96.3% · Lesson 3: D, E, and I". WPM and accuracy are averages over saved practice attempts.
QString userStatsText(const application::UserStats &stats) {
    const QString none = QStringLiteral("—");
    const QString wpm = stats.attempts > 0 ? QString::number(stats.averageWpm, 'f', 1) : none;
    const QString accuracy = stats.attempts > 0 ? QString::number(stats.averageAccuracy, 'f', 1) + QStringLiteral("%") : none;
    QString lesson;
    switch (stats.lessonStanding) {
        case application::LessonStanding::NotStarted:
            lesson = QStringLiteral("Lesson: Not started");
            break;
        case application::LessonStanding::InProgress:
            lesson = QStringLiteral("Lesson %1: %2").arg(stats.lessonOrder).arg(QString::fromStdString(stats.lessonTitle));
            break;
        case application::LessonStanding::Completed:
            lesson = QStringLiteral("Lesson: Completed");
            break;
    }
    return QStringLiteral("WPM %1 · Accuracy %2 · %3").arg(wpm, accuracy, lesson);
}

theme::ColorScheme schemeIn(const QComboBox *themeCombo) {
    return theme::schemeFromId(themeCombo->currentData().toString().toStdString());
}

/// A theme's menu swatch: its light background with its accent beside it.
QIcon themeSwatch(theme::ColorScheme scheme) {
    const QPalette palette = theme::appearancePalette(false, scheme);
    QPixmap swatch(20, 20);
    swatch.fill(palette.color(QPalette::Window));
    QPainter painter(&swatch);
    painter.fillRect(10, 0, 10, 20, palette.color(QPalette::Highlight));
    painter.setPen(palette.color(QPalette::Mid));
    painter.drawRect(0, 0, 19, 19);
    return QIcon(swatch);
}

}  // namespace

SettingsView::SettingsView(
    std::shared_ptr<application::ProgressService> progressService,
    std::shared_ptr<const application::LessonRepository> lessonRepository,
    QWidget *parent)
    : QWidget(parent),
      progressService_(std::move(progressService)),
      lessonRepository_(std::move(lessonRepository)) {
    setObjectName(QStringLiteral("settingsView"));
    auto *layout = theme::makeCenteredColumn(this);
    auto *header = new QHBoxLayout();
    header->setSpacing(theme::metrics::headerSpacing);
    auto *backButton = new typewriter::TypewriterButton(QStringLiteral("Back"), this);
    backButton->setObjectName(QStringLiteral("settingsBackButton"));
    backButton->setAccessibleName(QStringLiteral("Back to modes from settings"));
    auto *heading = new typewriter::TypewriterLabel(QStringLiteral("Accessibility and settings"), this);
    heading->setObjectName(QStringLiteral("settingsHeading"));
    theme::setTextRole(heading, theme::TextRole::Heading);
    heading->setWordWrap(true);  // large text sizes wrap the heading instead of cutting it off
    header->addWidget(backButton, 0, Qt::AlignTop);
    header->addWidget(heading, 1);
    layout->addLayout(header);

    auto *description = new typewriter::TypewriterLabel(
        QStringLiteral("Adjust reading size, the look and typing feedback. Look changes show at once; Save settings "
                       "keeps them. Sound is off unless you enable it."),
        this);
    description->setWordWrap(true);
    layout->addWidget(description);

    // Each user keeps their own progress, stats and settings; the list shows how each one is getting on.
    auto *usersBox = new QGroupBox(QStringLiteral("Users"), this);
    usersBox->setStyleSheet(theme::groupBoxStyleSheet());
    auto *usersLayout = new QVBoxLayout(usersBox);
    auto *userList = new QListWidget(usersBox);
    userList->setObjectName(QStringLiteral("userList"));
    userList->setAccessibleName(QStringLiteral("Users"));
    userList->setAccessibleDescription(
        QStringLiteral("Each user keeps their own progress and settings. Press Enter to switch to the selected user."));
    userList->setMinimumHeight(140);
    userList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *switchUserButton = new typewriter::TypewriterButton(QStringLiteral("Switch to selected user"), usersBox);
    switchUserButton->setObjectName(QStringLiteral("switchUserButton"));
    auto *newUserEdit = new QLineEdit(usersBox);
    newUserEdit->setObjectName(QStringLiteral("newUserEdit"));
    newUserEdit->setPlaceholderText(QStringLiteral("New user name"));
    newUserEdit->setAccessibleName(QStringLiteral("New user name"));
    newUserEdit->setMaxLength(32);
    auto *addUserButton = new typewriter::TypewriterButton(QStringLiteral("Add user"), usersBox);
    addUserButton->setObjectName(QStringLiteral("addUserButton"));
    addUserButton->setAccessibleName(QStringLiteral("Add a user with the name typed in the box"));
    auto *addUserRow = new QHBoxLayout();
    addUserRow->addWidget(newUserEdit, 1);
    addUserRow->addWidget(addUserButton);
    userStatusLabel_ = new QLabel(usersBox);
    userStatusLabel_->setObjectName(QStringLiteral("userStatus"));
    userStatusLabel_->setWordWrap(true);
    usersLayout->addWidget(userList);
    usersLayout->addWidget(switchUserButton);
    usersLayout->addLayout(addUserRow);
    usersLayout->addWidget(userStatusLabel_);
    layout->addWidget(usersBox);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);  // rows differ in height (the Add font button)
    auto *scaleCombo = new QComboBox(this);
    scaleCombo->setObjectName(QStringLiteral("textScaleCombo"));
    // In pixels: the system's own size, then every size offered.
    scaleCombo->addItem(QStringLiteral("Default (%1 px)").arg(qRound(theme::systemTextPx())), 0);
    for (const int px : domain::kTextSizesPx) {
        scaleCombo->addItem(QStringLiteral("%1 px").arg(px), px);
    }
    scaleCombo->setAccessibleName(QStringLiteral("Text size"));

    auto *fontCombo = new QComboBox(this);
    fontCombo->setObjectName(QStringLiteral("fontFamilyCombo"));
    fontCombo->setAccessibleName(QStringLiteral("Font"));
    fontCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    fontCombo->setMinimumContentsLength(12);
    auto *addFontButton = new typewriter::TypewriterButton(QStringLiteral("Add font…"), this);
    addFontButton->setObjectName(QStringLiteral("addFontButton"));
    addFontButton->setAccessibleName(QStringLiteral("Add a font from a file"));
    auto *fontRow = new QHBoxLayout();
    fontRow->addWidget(fontCombo, 1);
    fontRow->addWidget(addFontButton);

    auto *schemeCombo = new QComboBox(this);
    schemeCombo->setObjectName(QStringLiteral("colorSchemeCombo"));
    schemeCombo->setAccessibleName(QStringLiteral("Theme"));
    schemeCombo->setAccessibleDescription(QStringLiteral(
        "Monochrome uses only shades of grey. Teal is the original colour look. Paper, Ocean, Forest and Plum are colour "
        "themes, and High contrast uses black, white and one strong accent. Each has a light and a dark appearance."));
    for (const theme::ThemeInfo &info : theme::themes) {
        schemeCombo->addItem(themeSwatch(info.scheme), QString::fromLatin1(info.name), QString::fromLatin1(info.id));
    }

    // Only layouts whose lessons are ready are offered; the others are drawn correctly but wait for their drills.
    auto *layoutCombo = new QComboBox(this);
    layoutCombo->setObjectName(QStringLiteral("keyboardLayoutCombo"));
    layoutCombo->setAccessibleName(QStringLiteral("Keyboard layout"));
    layoutCombo->setAccessibleDescription(
        QStringLiteral("The layout your system keyboard uses. FlowType draws and teaches it but cannot change your system setting."));
    layoutCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    layoutCombo->setMinimumContentsLength(12);
    for (const application::KeyboardLayout *layout : application::KeyboardLayout::offered()) {
        layoutCombo->addItem(QString::fromStdString(layout->name()), QString::fromStdString(layout->id()));
    }
    auto *layoutNote = new typewriter::TypewriterLabel(
        QStringLiteral("Pick the layout your system keyboard is set to. FlowType cannot change your system setting."), this);
    layoutNote->setWordWrap(true);

    auto *appearanceButton = new typewriter::TypewriterButton(this);
    appearanceButton->setObjectName(QStringLiteral("appearanceButton"));
    connect(appearanceButton, &QPushButton::clicked, this, [this]() {
        appearance_ = appearanceIsDark() ? QStringLiteral("light") : QStringLiteral("dark");
        refreshAppearanceButton();
        refreshAccentColorButton();  // the theme's accent differs between light and dark
        saveStatusLabel_->clear();
        previewLook();
    });

    // The app's accent (buttons, focus, selections, the next key): the button shows it and opens a colour chooser.
    auto *accentColorButton = new typewriter::TypewriterButton(this);
    accentColorButton->setObjectName(QStringLiteral("accentColorButton"));
    connect(accentColorButton, &QPushButton::clicked, this, [this, accentColorButton]() {
        const QColor chosen = QColorDialog::getColor(accentColorButton->property("effectiveColor").value<QColor>(), this,
                                                     QStringLiteral("Accent color"));
        if (chosen.isValid()) {
            setAccentColor(chosen);
        }
    });
    auto *resetAccentColorButton = new typewriter::TypewriterButton(QStringLiteral("Use theme accent"), this);
    resetAccentColorButton->setObjectName(QStringLiteral("resetAccentColorButton"));
    resetAccentColorButton->setAccessibleName(QStringLiteral("Use the theme's own accent color"));
    connect(resetAccentColorButton, &QPushButton::clicked, this, [this]() { setAccentColor(QColor()); });
    auto *accentColorRow = new QHBoxLayout();
    accentColorRow->addWidget(accentColorButton, 1);
    accentColorRow->addWidget(resetAccentColorButton);

    auto *cornersCombo = new QComboBox(this);
    cornersCombo->setObjectName(QStringLiteral("cornerStyleCombo"));
    cornersCombo->setAccessibleName(QStringLiteral("Corners"));
    cornersCombo->setAccessibleDescription(QStringLiteral("The corners of cards, buttons, menus and text boxes."));
    cornersCombo->addItem(QStringLiteral("Rounded"), QStringLiteral("rounded"));
    cornersCombo->addItem(QStringLiteral("Square"), QStringLiteral("square"));

    auto *densityCombo = new QComboBox(this);
    densityCombo->setObjectName(QStringLiteral("densityCombo"));
    densityCombo->setAccessibleName(QStringLiteral("Spacing"));
    densityCombo->setAccessibleDescription(
        QStringLiteral("Comfortable leaves room around everything. Compact fits more on the screen."));
    densityCombo->addItem(QStringLiteral("Comfortable"), QStringLiteral("comfortable"));
    densityCombo->addItem(QStringLiteral("Compact"), QStringLiteral("compact"));

    // One button per finger shows the accent that finger's keys have and opens a colour chooser.
    auto *accentBox = new QGroupBox(QStringLiteral("Keyboard finger accents"), this);
    accentBox->setStyleSheet(theme::groupBoxStyleSheet());
    auto *accentGrid = new QGridLayout(accentBox);
    static const char *const fingerNames[5] = {"Pinky", "Ring", "Middle", "Index", "Thumb"};
    for (int i = 0; i < 5; ++i) {
        auto *accentButton = new typewriter::TypewriterButton(accentBox);
        accentButton->setObjectName(QStringLiteral("fingerAccentButton%1").arg(i));
        accentButton->setProperty("fingerName", QString::fromLatin1(fingerNames[i]));
        accentGrid->addWidget(accentButton, i / 2, i % 2);
        connect(accentButton, &QPushButton::clicked, this, [this, i, accentButton]() {
            const QColor chosen = QColorDialog::getColor(
                accentButton->property("effectiveColor").value<QColor>(), this,
                QStringLiteral("%1 accent color").arg(accentButton->property("fingerName").toString()));
            if (chosen.isValid()) {
                setFingerAccent(static_cast<application::Finger>(i), chosen);
            }
        });
    }
    auto *resetAccentsButton = new typewriter::TypewriterButton(QStringLiteral("Use scheme colors"), accentBox);
    resetAccentsButton->setObjectName(QStringLiteral("resetAccentsButton"));
    resetAccentsButton->setAccessibleName(QStringLiteral("Reset every finger accent to the scheme's colour"));
    accentGrid->addWidget(resetAccentsButton, 2, 1);

    auto *visualCheck = new QCheckBox(QStringLiteral("Highlight each character as I type"), this);
    visualCheck->setObjectName(QStringLiteral("visualFeedbackCheck"));
    visualCheck->setAccessibleDescription(
        QStringLiteral("Adds character-level visual formatting. Text status messages remain available."));
    auto *soundCheck = new QCheckBox(QStringLiteral("Play a sound for an incorrect key"), this);
    soundCheck->setObjectName(QStringLiteral("soundFeedbackCheck"));
    soundCheck->setAccessibleDescription(QStringLiteral("Sound is disabled by default."));
    auto *unlockAllCheck = new QCheckBox(QStringLiteral("Unlock every lesson (for testing)"), this);
    unlockAllCheck->setObjectName(QStringLiteral("unlockAllLessonsCheck"));
    unlockAllCheck->setAccessibleDescription(
        QStringLiteral("Opens every lesson in the course without finishing the ones before it."));

    auto *scaleLabel = new typewriter::TypewriterLabel(QStringLiteral("Text size:"), this);
    auto *fontLabel = new typewriter::TypewriterLabel(QStringLiteral("Font:"), this);
    auto *schemeLabel = new typewriter::TypewriterLabel(QStringLiteral("Theme:"), this);
    auto *layoutLabel = new typewriter::TypewriterLabel(QStringLiteral("Keyboard layout:"), this);
    auto *appearanceLabel = new typewriter::TypewriterLabel(QStringLiteral("Appearance:"), this);
    auto *accentColorLabel = new typewriter::TypewriterLabel(QStringLiteral("Accent color:"), this);
    auto *cornersLabel = new typewriter::TypewriterLabel(QStringLiteral("Corners:"), this);
    auto *densityLabel = new typewriter::TypewriterLabel(QStringLiteral("Spacing:"), this);
    form->addRow(scaleLabel, scaleCombo);
    form->addRow(fontLabel, fontRow);
    form->addRow(layoutLabel, layoutCombo);
    form->addRow(layoutNote);
    form->addRow(schemeLabel, schemeCombo);
    form->addRow(appearanceLabel, appearanceButton);
    form->addRow(accentColorLabel, accentColorRow);
    form->addRow(cornersLabel, cornersCombo);
    form->addRow(densityLabel, densityCombo);
    layout->addLayout(form);
    layout->addWidget(accentBox);
    auto *feedbackForm = new QFormLayout();
    feedbackForm->addRow(visualCheck);
    feedbackForm->addRow(soundCheck);
    feedbackForm->addRow(unlockAllCheck);
    layout->addLayout(feedbackForm);

    saveStatusLabel_ = new QLabel(this);
    saveStatusLabel_->setObjectName(QStringLiteral("settingsSaveStatus"));
    saveStatusLabel_->setWordWrap(true);
    auto *saveButton = new typewriter::TypewriterButton(QStringLiteral("Save settings"), this);
    saveButton->setObjectName(QStringLiteral("saveSettingsButton"));
    saveButton->setAccessibleName(QStringLiteral("Save accessibility and feedback settings"));
    theme::setPrimary(saveButton);
    layout->addWidget(saveStatusLabel_);
    layout->addWidget(saveButton);
    layout->addStretch();

    showSavedPreferences();
    refreshUsers();

    QWidget::setTabOrder(backButton, userList);
    QWidget::setTabOrder(userList, switchUserButton);
    QWidget::setTabOrder(switchUserButton, newUserEdit);
    QWidget::setTabOrder(newUserEdit, addUserButton);
    QWidget::setTabOrder(addUserButton, scaleCombo);
    QWidget::setTabOrder(scaleCombo, fontCombo);
    QWidget::setTabOrder(fontCombo, addFontButton);
    QWidget::setTabOrder(addFontButton, layoutCombo);
    QWidget::setTabOrder(layoutCombo, schemeCombo);
    QWidget::setTabOrder(schemeCombo, appearanceButton);
    QWidget::setTabOrder(appearanceButton, accentColorButton);
    QWidget::setTabOrder(accentColorButton, resetAccentColorButton);
    QWidget::setTabOrder(resetAccentColorButton, cornersCombo);
    QWidget::setTabOrder(cornersCombo, densityCombo);
    QWidget *previous = densityCombo;
    for (int i = 0; i < 5; ++i) {
        auto *accentButton = accentBox->findChild<QPushButton *>(QStringLiteral("fingerAccentButton%1").arg(i));
        QWidget::setTabOrder(previous, accentButton);
        previous = accentButton;
    }
    QWidget::setTabOrder(previous, resetAccentsButton);
    QWidget::setTabOrder(resetAccentsButton, visualCheck);
    QWidget::setTabOrder(visualCheck, soundCheck);
    QWidget::setTabOrder(soundCheck, unlockAllCheck);
    QWidget::setTabOrder(unlockAllCheck, saveButton);

    // Every time the page appears: the header, then the description, then the labels and buttons, then Save.
    std::vector<typewriter::Typewritable *> accentTyping{switchUserButton, addUserButton, addFontButton, resetAccentsButton,
                                                         scaleLabel, fontLabel, layoutLabel, layoutNote, schemeLabel, appearanceLabel, appearanceButton,
                                                         accentColorLabel, accentColorButton, resetAccentColorButton, cornersLabel, densityLabel};
    for (auto *accentButton : accentBox->findChildren<QPushButton *>()) {
        if (auto *typed = dynamic_cast<typewriter::Typewritable *>(accentButton)) {
            accentTyping.push_back(typed);
        }
    }
    typewriter::animateOnShow(this, {{backButton, heading}, {description}, accentTyping, {saveButton}});

    // A changed control makes "Settings saved." stale, so clear it until the next save. A change to the look also shows
    // in the window straight away.
    const auto clearStatus = [this]() { saveStatusLabel_->clear(); };
    const auto lookChanged = [this]() {
        saveStatusLabel_->clear();
        previewLook();
    };
    connect(scaleCombo, &QComboBox::currentIndexChanged, this, lookChanged);
    connect(fontCombo, &QComboBox::currentIndexChanged, this, lookChanged);
    connect(layoutCombo, &QComboBox::currentIndexChanged, this, clearStatus);
    connect(schemeCombo, &QComboBox::currentIndexChanged, this, [this, lookChanged]() {
        refreshAccentButtons();  // each finger shows its colour under the scheme now chosen
        refreshAccentColorButton();
        lookChanged();
    });
    connect(cornersCombo, &QComboBox::currentIndexChanged, this, lookChanged);
    connect(densityCombo, &QComboBox::currentIndexChanged, this, lookChanged);
    connect(resetAccentsButton, &QPushButton::clicked, this, [this, lookChanged]() {
        fingerAccents_.fill(QString());
        refreshAccentButtons();
        lookChanged();
    });
    connect(addFontButton, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Add a font"), QString(), QStringLiteral("Font files (*.ttf *.otf *.ttc)"));
        if (!path.isEmpty()) {
            addFontFile(path);
        }
    });
    connect(userList, &QListWidget::currentRowChanged, this, [this, switchUserButton](int row) {
        switchUserButton->setEnabled(progressService_ && row >= 0 &&
                                     static_cast<std::size_t>(row) != progressService_->activeUserIndex());
    });
    connect(userList, &QListWidget::itemActivated, this, [this, userList](QListWidgetItem *item) {
        switchToUser(static_cast<std::size_t>(userList->row(item)));
    });
    connect(switchUserButton, &QPushButton::clicked, this, [this, userList]() {
        if (userList->currentRow() >= 0) {
            switchToUser(static_cast<std::size_t>(userList->currentRow()));
        }
    });
    connect(addUserButton, &QPushButton::clicked, this, &SettingsView::addUser);
    connect(newUserEdit, &QLineEdit::returnPressed, this, &SettingsView::addUser);
    connect(visualCheck, &QCheckBox::toggled, this, clearStatus);
    connect(soundCheck, &QCheckBox::toggled, this, clearStatus);
    connect(unlockAllCheck, &QCheckBox::toggled, this, clearStatus);
    connect(backButton, &QPushButton::clicked, this, &SettingsView::requestBack);
    connect(saveButton, &QPushButton::clicked, this, &SettingsView::saveSettings);
}

bool SettingsView::resolveUnsavedChanges() {
    if (!hasUnsavedChanges()) {
        return true;
    }
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Save your changes?"),
        QStringLiteral("You changed some settings but haven't saved them."),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Cancel) {
        return false;
    }
    if (answer == QMessageBox::Save) {
        return saveSettings();  // on failure the status line says why; stay so nothing is lost
    }
    showSavedPreferences();  // the form must show what the app is actually using
    previewLook();  // and the window drops the look it was previewing
    return true;
}

void SettingsView::reloadSavedPreferences() {
    showSavedPreferences();
    saveStatusLabel_->clear();
}

void SettingsView::requestBack() {
    if (!resolveUnsavedChanges()) {
        return;
    }
    saveStatusLabel_->clear();
    emit backRequested();
}

void SettingsView::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    refreshUsers();  // practice or lessons since the page was last open change the numbers
}

void SettingsView::refreshUsers() {
    auto *list = findChild<QListWidget *>(QStringLiteral("userList"));
    list->clear();
    if (!progressService_) {
        return;
    }
    static const std::vector<domain::Lesson> noLessons;
    const std::vector<domain::Lesson> &lessons = lessonRepository_ ? lessonRepository_->lessons() : noLessons;
    const std::size_t active = progressService_->activeUserIndex();
    for (std::size_t i = 0; i < progressService_->userCount(); ++i) {
        const domain::UserProfile &profile = progressService_->userProfile(i);
        QString text = QString::fromStdString(profile.displayName());
        if (i == active) {
            text += QStringLiteral(" (active)");
        }
        text += QLatin1Char('\n') + userStatsText(application::summarizeUser(profile, lessons));
        list->addItem(text);
    }
    list->setCurrentRow(static_cast<int>(active));
    findChild<QPushButton *>(QStringLiteral("switchUserButton"))->setEnabled(false);
}

void SettingsView::switchToUser(std::size_t index) {
    if (!progressService_ || index == progressService_->activeUserIndex() || !resolveUnsavedChanges()) {
        return;
    }
    const application::ProgressSaveResult result = progressService_->switchUser(index);
    showSavedPreferences();  // the form shows the new user's settings
    refreshUsers();
    userStatusLabel_->setText(
        result.ok ? QStringLiteral("Now using %1.").arg(QString::fromStdString(progressService_->profile().displayName()))
                  : QStringLiteral("Switched, but the choice could not be saved: %1").arg(QString::fromStdString(result.errorMessage)));
    saveStatusLabel_->clear();
    emit activeUserChanged();
}

void SettingsView::addUser() {
    auto *nameEdit = findChild<QLineEdit *>(QStringLiteral("newUserEdit"));
    if (!progressService_) {
        return;
    }
    if (!nameEdit->text().trimmed().isEmpty() && !resolveUnsavedChanges()) {
        return;
    }
    const std::size_t before = progressService_->userCount();
    const application::ProgressSaveResult result = progressService_->addUser(nameEdit->text().toStdString());
    if (progressService_->userCount() == before) {
        userStatusLabel_->setText(QString::fromStdString(result.errorMessage));  // nobody was added
        return;
    }
    nameEdit->clear();
    showSavedPreferences();
    refreshUsers();
    userStatusLabel_->setText(
        result.ok ? QStringLiteral("Added %1. Now using them.").arg(QString::fromStdString(progressService_->profile().displayName()))
                  : QStringLiteral("Added, but the user list could not be saved: %1").arg(QString::fromStdString(result.errorMessage)));
    saveStatusLabel_->clear();
    emit activeUserChanged();
}

bool SettingsView::appearanceIsDark() const {
    if (appearance_ == QLatin1String("system")) {
        return theme::systemPalette().color(QPalette::Window).lightness() < 128;
    }
    return appearance_ == QLatin1String("dark");
}

void SettingsView::refreshAppearanceButton() {
    auto *button = findChild<QPushButton *>(QStringLiteral("appearanceButton"));
    const bool dark = appearanceIsDark();
    button->setText(dark ? QStringLiteral("Dark mode: switch to light") : QStringLiteral("Light mode: switch to dark"));
    button->setAccessibleName(QStringLiteral("Appearance, currently %1 mode. Activate to switch to %2 mode")
                                  .arg(dark ? QStringLiteral("dark") : QStringLiteral("light"),
                                       dark ? QStringLiteral("light") : QStringLiteral("dark")));
}

void SettingsView::setFingerAccent(application::Finger finger, const QColor &color) {
    fingerAccents_[static_cast<std::size_t>(finger)] = color.isValid() ? color.name() : QString();
    refreshAccentButtons();
    saveStatusLabel_->clear();
    previewLook();
}

void SettingsView::setAccentColor(const QColor &color) {
    accentColor_ = color.isValid() ? color.name() : QString();
    refreshAccentColorButton();
    saveStatusLabel_->clear();
    previewLook();
}

void SettingsView::refreshAccentColorButton() {
    auto *button = findChild<QPushButton *>(QStringLiteral("accentColorButton"));
    const QColor shown = accentColor_.isEmpty()
                             ? theme::lookPalette(appearance_, schemeIn(findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))))
                                   .color(QPalette::Highlight)
                             : QColor(accentColor_);
    QPixmap swatch(20, 20);
    swatch.fill(shown);
    button->setIcon(QIcon(swatch));
    button->setProperty("effectiveColor", shown);
    button->setText(accentColor_.isEmpty() ? QStringLiteral("Theme accent: %1").arg(shown.name())
                                           : QStringLiteral("Custom: %1").arg(shown.name()));
    button->setAccessibleName(QStringLiteral("Accent color, %1%2. Activate to choose another")
                                  .arg(shown.name(), accentColor_.isEmpty() ? QStringLiteral(" (theme default)") : QString()));
}

void SettingsView::refreshAccentButtons() {
    const theme::ColorScheme scheme = schemeIn(findChild<QComboBox *>(QStringLiteral("colorSchemeCombo")));
    for (int i = 0; i < 5; ++i) {
        auto *button = findChild<QPushButton *>(QStringLiteral("fingerAccentButton%1").arg(i));
        const auto finger = static_cast<application::Finger>(i);
        const QString custom = fingerAccents_[static_cast<std::size_t>(i)];
        const QColor shown = custom.isEmpty() ? defaultFingerColor(scheme, finger) : QColor(custom);
        const QString name = button->property("fingerName").toString();
        QPixmap swatch(20, 20);
        swatch.fill(shown);
        button->setIcon(QIcon(swatch));
        button->setProperty("effectiveColor", shown);
        button->setText(QStringLiteral("%1: %2").arg(name, shown.name()));
        button->setAccessibleName(QStringLiteral("%1 finger accent color, %2%3")
                                      .arg(name, shown.name(), custom.isEmpty() ? QStringLiteral(" (scheme default)") : QString()));
    }
}

bool SettingsView::addFontFile(const QString &path) {
    const QStringList families = fonts::registerFile(path);
    if (families.isEmpty()) {
        saveStatusLabel_->setText(QStringLiteral("That file could not be used as a font."));
        return false;
    }
    const std::string stored = path.toStdString();
    if (std::find(customFontFiles_.begin(), customFontFiles_.end(), stored) == customFontFiles_.end()) {
        customFontFiles_.push_back(stored);
    }
    fillFontCombo(families.first());
    saveStatusLabel_->setText(QStringLiteral("Added %1. Save settings to keep it.").arg(families.first()));
    return true;
}

void SettingsView::fillFontCombo(const QString &selectedFamily) {
    auto *fontCombo = findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"));
    fontCombo->clear();
    fontCombo->addItem(QStringLiteral("System default"), QString());
    for (const QString &family : fonts::availableFamilies()) {
        fontCombo->addItem(family, family);
    }
    const int index = fontCombo->findData(selectedFamily);
    fontCombo->setCurrentIndex(index >= 0 ? index : 0);
}

domain::ProfilePreferences SettingsView::preferencesFromForm() const {
    domain::ProfilePreferences preferences =
        progressService_ ? progressService_->profile().preferences() : domain::ProfilePreferences{};
    preferences.textSizePx = findChild<QComboBox *>(QStringLiteral("textScaleCombo"))->currentData().toInt();
    preferences.fontFamily =
        findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"))->currentData().toString().toStdString();
    preferences.customFontFiles = customFontFiles_;
    preferences.keyboardLayout =
        findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"))->currentData().toString().toStdString();
    preferences.colorScheme =
        findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))->currentData().toString().toStdString();
    preferences.appearance = appearance_.toStdString();
    preferences.accentColor = accentColor_.toStdString();
    preferences.cornerStyle =
        findChild<QComboBox *>(QStringLiteral("cornerStyleCombo"))->currentData().toString().toStdString();
    preferences.density = findChild<QComboBox *>(QStringLiteral("densityCombo"))->currentData().toString().toStdString();
    preferences.fingerAccents.assign(fingerAccents_.size(), std::string());
    for (std::size_t i = 0; i < fingerAccents_.size(); ++i) {
        preferences.fingerAccents[i] = fingerAccents_[i].toStdString();
    }
    preferences.showCharacterFeedback =
        findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"))->isChecked();
    preferences.soundEnabled = findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"))->isChecked();
    preferences.unlockAllLessons = findChild<QCheckBox *>(QStringLiteral("unlockAllLessonsCheck"))->isChecked();
    return preferences;
}

bool SettingsView::hasUnsavedChanges() const {
    if (!progressService_) {
        return false;
    }
    const domain::ProfilePreferences saved = progressService_->profile().preferences();
    const domain::ProfilePreferences form = preferencesFromForm();
    return form.textSizePx != saved.textSizePx || form.fontFamily != saved.fontFamily ||
           form.customFontFiles != saved.customFontFiles || form.keyboardLayout != saved.keyboardLayout ||
           form.colorScheme != saved.colorScheme || form.appearance != saved.appearance ||
           form.accentColor != saved.accentColor || form.cornerStyle != saved.cornerStyle ||
           form.density != saved.density || form.fingerAccents != saved.fingerAccents ||
           form.showCharacterFeedback != saved.showCharacterFeedback || form.soundEnabled != saved.soundEnabled ||
           form.unlockAllLessons != saved.unlockAllLessons;
}

domain::ProfilePreferences SettingsView::lookFromForm() const {
    domain::ProfilePreferences look =
        progressService_ ? progressService_->profile().preferences() : domain::ProfilePreferences{};
    const domain::ProfilePreferences form = preferencesFromForm();
    look.textSizePx = form.textSizePx;
    look.fontFamily = form.fontFamily;
    look.customFontFiles = form.customFontFiles;
    look.colorScheme = form.colorScheme;
    look.appearance = form.appearance;
    look.accentColor = form.accentColor;
    look.fingerAccents = form.fingerAccents;
    look.cornerStyle = form.cornerStyle;
    look.density = form.density;
    return look;
}

void SettingsView::previewLook() {
    if (!fillingForm_) {
        emit lookPreviewed(lookFromForm());
    }
}

void SettingsView::showSavedPreferences() {
    fillingForm_ = true;  // the controls change one by one; nothing is previewed until they all show the saved look
    const domain::ProfilePreferences preferences = progressService_
        ? progressService_->profile().preferences()
        : domain::ProfilePreferences{};
    auto *scaleCombo = findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    const int index = scaleCombo->findData(preferences.textSizePx);
    scaleCombo->setCurrentIndex(index >= 0 ? index : 0);
    customFontFiles_ = preferences.customFontFiles;
    for (const std::string &file : customFontFiles_) {
        fonts::registerFile(QString::fromStdString(file));  // so a saved font is in the list even before the window applies it
    }
    fillFontCombo(QString::fromStdString(preferences.fontFamily));
    auto *layoutCombo = findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"));
    const int layoutIndex = layoutCombo->findData(QString::fromStdString(preferences.keyboardLayout));
    layoutCombo->setCurrentIndex(layoutIndex >= 0 ? layoutIndex : 0);
    auto *schemeCombo = findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"));
    const int schemeIndex = schemeCombo->findData(QString::fromStdString(preferences.colorScheme));
    schemeCombo->setCurrentIndex(schemeIndex >= 0 ? schemeIndex : 0);
    appearance_ = QString::fromStdString(preferences.appearance);
    refreshAppearanceButton();
    accentColor_ = QString::fromStdString(preferences.accentColor);
    refreshAccentColorButton();
    auto *cornersCombo = findChild<QComboBox *>(QStringLiteral("cornerStyleCombo"));
    const int cornersIndex = cornersCombo->findData(QString::fromStdString(preferences.cornerStyle));
    cornersCombo->setCurrentIndex(cornersIndex >= 0 ? cornersIndex : 0);
    auto *densityCombo = findChild<QComboBox *>(QStringLiteral("densityCombo"));
    const int densityIndex = densityCombo->findData(QString::fromStdString(preferences.density));
    densityCombo->setCurrentIndex(densityIndex >= 0 ? densityIndex : 0);
    for (std::size_t i = 0; i < fingerAccents_.size(); ++i) {
        fingerAccents_[i] = i < preferences.fingerAccents.size() ? QString::fromStdString(preferences.fingerAccents[i]) : QString();
    }
    refreshAccentButtons();
    findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"))->setChecked(preferences.showCharacterFeedback);
    findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"))->setChecked(preferences.soundEnabled);
    findChild<QCheckBox *>(QStringLiteral("unlockAllLessonsCheck"))->setChecked(preferences.unlockAllLessons);
    fillingForm_ = false;
}

bool SettingsView::saveSettings() {
    if (!progressService_) {
        saveStatusLabel_->setText(QStringLiteral("Settings could not be saved."));
        return false;
    }

    const application::ProgressSaveResult result = progressService_->updatePreferences(preferencesFromForm());
    if (!result.ok) {
        saveStatusLabel_->setText(QStringLiteral("Settings were not saved: %1")
                                      .arg(QString::fromStdString(result.errorMessage)));
        return false;
    }
    saveStatusLabel_->setText(QStringLiteral("Settings saved."));
    emit settingsSaved();
    return true;
}

}  // namespace typing::ui
