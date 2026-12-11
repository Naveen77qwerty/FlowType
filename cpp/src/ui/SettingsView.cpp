#include "ui/SettingsView.h"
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
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>
#include <vector>

namespace typing::ui {

SettingsView::SettingsView(
    std::shared_ptr<application::ProgressService> progressService,
    QWidget *parent)
    : QWidget(parent),
      progressService_(std::move(progressService)) {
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
        QStringLiteral("Adjust reading size and typing feedback. Sound is off unless you enable it."),
        this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);  // rows differ in height (the Add font button)
    auto *scaleCombo = new QComboBox(this);
    scaleCombo->setObjectName(QStringLiteral("textScaleCombo"));
    scaleCombo->addItem(QStringLiteral("100%"), 100);
    scaleCombo->addItem(QStringLiteral("125%"), 125);
    scaleCombo->addItem(QStringLiteral("150%"), 150);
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
    schemeCombo->setAccessibleName(QStringLiteral("Color scheme"));
    schemeCombo->setAccessibleDescription(
        QStringLiteral("Monochrome uses only shades of grey. Color adds the teal accent and coloured keyboard fingers."));
    schemeCombo->addItem(QStringLiteral("Monochrome"), QStringLiteral("monochrome"));
    schemeCombo->addItem(QStringLiteral("Color"), QStringLiteral("color"));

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

    // Draw the box from palette colours so it stays visible. Checked is a filled box, so the state does not rely on colour.
    const QString checkStyle = QStringLiteral(
        "QCheckBox { spacing: 0.5em; }"
        "QCheckBox::indicator { width: 1em; height: 1em; border: 2px solid palette(window-text);"
        " border-radius: 3px; background: palette(base); }"
        "QCheckBox::indicator:checked { background: palette(highlight); }"
        "QCheckBox:focus { outline: 2px solid palette(highlight); }");
    for (QCheckBox *check : {visualCheck, soundCheck}) {
        check->setStyleSheet(checkStyle);
    }

    auto *scaleLabel = new typewriter::TypewriterLabel(QStringLiteral("Text size:"), this);
    auto *fontLabel = new typewriter::TypewriterLabel(QStringLiteral("Font:"), this);
    auto *schemeLabel = new typewriter::TypewriterLabel(QStringLiteral("Color scheme:"), this);
    form->addRow(scaleLabel, scaleCombo);
    form->addRow(fontLabel, fontRow);
    form->addRow(schemeLabel, schemeCombo);
    layout->addLayout(form);
    layout->addWidget(accentBox);
    auto *feedbackForm = new QFormLayout();
    feedbackForm->addRow(visualCheck);
    feedbackForm->addRow(soundCheck);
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

    QWidget::setTabOrder(backButton, scaleCombo);
    QWidget::setTabOrder(scaleCombo, fontCombo);
    QWidget::setTabOrder(fontCombo, addFontButton);
    QWidget::setTabOrder(addFontButton, schemeCombo);
    QWidget *previous = schemeCombo;
    for (int i = 0; i < 5; ++i) {
        auto *accentButton = accentBox->findChild<QPushButton *>(QStringLiteral("fingerAccentButton%1").arg(i));
        QWidget::setTabOrder(previous, accentButton);
        previous = accentButton;
    }
    QWidget::setTabOrder(previous, resetAccentsButton);
    QWidget::setTabOrder(resetAccentsButton, visualCheck);
    QWidget::setTabOrder(visualCheck, soundCheck);
    QWidget::setTabOrder(soundCheck, saveButton);

    // Every time the page appears: the header, then the description, then the labels and buttons, then Save.
    std::vector<typewriter::Typewritable *> accentTyping{addFontButton, resetAccentsButton, scaleLabel, fontLabel, schemeLabel};
    for (auto *accentButton : accentBox->findChildren<QPushButton *>()) {
        if (auto *typed = dynamic_cast<typewriter::Typewritable *>(accentButton)) {
            accentTyping.push_back(typed);
        }
    }
    typewriter::animateOnShow(this, {{backButton, heading}, {description}, accentTyping, {saveButton}});

    // A changed control makes "Settings saved." stale, so clear it until the next save.
    const auto clearStatus = [this]() { saveStatusLabel_->clear(); };
    connect(scaleCombo, &QComboBox::currentIndexChanged, this, clearStatus);
    connect(fontCombo, &QComboBox::currentIndexChanged, this, clearStatus);
    connect(schemeCombo, &QComboBox::currentIndexChanged, this, [this, clearStatus]() {
        refreshAccentButtons();  // each finger shows its colour under the scheme now chosen
        clearStatus();
    });
    connect(resetAccentsButton, &QPushButton::clicked, this, [this]() {
        fingerAccents_.fill(QString());
        refreshAccentButtons();
        saveStatusLabel_->clear();
    });
    connect(addFontButton, &QPushButton::clicked, this, [this]() {
        const QString path = QFileDialog::getOpenFileName(
            this, QStringLiteral("Add a font"), QString(), QStringLiteral("Font files (*.ttf *.otf *.ttc)"));
        if (!path.isEmpty()) {
            addFontFile(path);
        }
    });
    connect(visualCheck, &QCheckBox::toggled, this, clearStatus);
    connect(soundCheck, &QCheckBox::toggled, this, clearStatus);
    connect(backButton, &QPushButton::clicked, this, &SettingsView::requestBack);
    connect(saveButton, &QPushButton::clicked, this, &SettingsView::saveSettings);
}

void SettingsView::requestBack() {
    if (hasUnsavedChanges()) {
        const auto answer = QMessageBox::question(
            this, QStringLiteral("Save your changes?"),
            QStringLiteral("You changed some settings but haven't saved them."),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (answer == QMessageBox::Cancel) {
            return;
        }
        if (answer == QMessageBox::Save) {
            if (!saveSettings()) {
                return;  // the status line says why; stay so nothing is lost
            }
        } else {
            showSavedPreferences();  // the form must show what the app is actually using
        }
    }
    saveStatusLabel_->clear();
    emit backRequested();
}

void SettingsView::setFingerAccent(application::Finger finger, const QColor &color) {
    fingerAccents_[static_cast<std::size_t>(finger)] = color.isValid() ? color.name() : QString();
    refreshAccentButtons();
    saveStatusLabel_->clear();
}

void SettingsView::refreshAccentButtons() {
    const auto scheme = findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))->currentData().toString() ==
                                QLatin1String("color")
                            ? theme::ColorScheme::Color
                            : theme::ColorScheme::Monochrome;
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
    preferences.textScalePercent =
        findChild<QComboBox *>(QStringLiteral("textScaleCombo"))->currentData().toInt();
    preferences.fontFamily =
        findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"))->currentData().toString().toStdString();
    preferences.customFontFiles = customFontFiles_;
    preferences.colorScheme =
        findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"))->currentData().toString().toStdString();
    preferences.fingerAccents.assign(fingerAccents_.size(), std::string());
    for (std::size_t i = 0; i < fingerAccents_.size(); ++i) {
        preferences.fingerAccents[i] = fingerAccents_[i].toStdString();
    }
    preferences.showCharacterFeedback =
        findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"))->isChecked();
    preferences.soundEnabled = findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"))->isChecked();
    return preferences;
}

bool SettingsView::hasUnsavedChanges() const {
    if (!progressService_) {
        return false;
    }
    const domain::ProfilePreferences saved = progressService_->profile().preferences();
    const domain::ProfilePreferences form = preferencesFromForm();
    return form.textScalePercent != saved.textScalePercent || form.fontFamily != saved.fontFamily ||
           form.customFontFiles != saved.customFontFiles || form.colorScheme != saved.colorScheme ||
           form.fingerAccents != saved.fingerAccents ||
           form.showCharacterFeedback != saved.showCharacterFeedback || form.soundEnabled != saved.soundEnabled;
}

void SettingsView::showSavedPreferences() {
    const domain::ProfilePreferences preferences = progressService_
        ? progressService_->profile().preferences()
        : domain::ProfilePreferences{};
    auto *scaleCombo = findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    const int index = scaleCombo->findData(preferences.textScalePercent);
    scaleCombo->setCurrentIndex(index >= 0 ? index : 0);
    customFontFiles_ = preferences.customFontFiles;
    for (const std::string &file : customFontFiles_) {
        fonts::registerFile(QString::fromStdString(file));  // so a saved font is in the list even before the window applies it
    }
    fillFontCombo(QString::fromStdString(preferences.fontFamily));
    auto *schemeCombo = findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"));
    const int schemeIndex = schemeCombo->findData(QString::fromStdString(preferences.colorScheme));
    schemeCombo->setCurrentIndex(schemeIndex >= 0 ? schemeIndex : 0);
    for (std::size_t i = 0; i < fingerAccents_.size(); ++i) {
        fingerAccents_[i] = i < preferences.fingerAccents.size() ? QString::fromStdString(preferences.fingerAccents[i]) : QString();
    }
    refreshAccentButtons();
    findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"))->setChecked(preferences.showCharacterFeedback);
    findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"))->setChecked(preferences.soundEnabled);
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
