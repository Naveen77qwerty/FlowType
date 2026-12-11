#include "ui/SettingsView.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

#include <utility>

namespace typing::ui {

SettingsView::SettingsView(
    std::shared_ptr<application::ProgressService> progressService,
    QWidget *parent)
    : QWidget(parent),
      progressService_(std::move(progressService)) {
    setObjectName(QStringLiteral("settingsView"));
    auto *layout = theme::makeCenteredColumn(this);
    auto *header = new QHBoxLayout();
    auto *backButton = new QPushButton(QStringLiteral("Back"), this);
    backButton->setObjectName(QStringLiteral("settingsBackButton"));
    backButton->setAccessibleName(QStringLiteral("Back to modes from settings"));
    auto *heading = new QLabel(QStringLiteral("Accessibility and settings"), this);
    heading->setObjectName(QStringLiteral("settingsHeading"));
    theme::setTextRole(heading, theme::TextRole::Heading);
    heading->setWordWrap(true);  // large text sizes wrap the heading instead of cutting it off
    header->addWidget(backButton, 0, Qt::AlignTop);
    header->addWidget(heading, 1);
    layout->addLayout(header);

    auto *description = new QLabel(
        QStringLiteral("Adjust reading size and typing feedback. Sound is off unless you enable it."),
        this);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *form = new QFormLayout();
    auto *scaleCombo = new QComboBox(this);
    scaleCombo->setObjectName(QStringLiteral("textScaleCombo"));
    scaleCombo->addItem(QStringLiteral("100%"), 100);
    scaleCombo->addItem(QStringLiteral("125%"), 125);
    scaleCombo->addItem(QStringLiteral("150%"), 150);
    scaleCombo->setAccessibleName(QStringLiteral("Text size"));

    auto *contrastCheck = new QCheckBox(QStringLiteral("Use high contrast"), this);
    contrastCheck->setObjectName(QStringLiteral("highContrastCheck"));
    contrastCheck->setAccessibleDescription(
        QStringLiteral("Uses a high contrast palette and keeps typing states distinct without color alone."));
    auto *visualCheck = new QCheckBox(QStringLiteral("Highlight each character as I type"), this);
    visualCheck->setObjectName(QStringLiteral("visualFeedbackCheck"));
    visualCheck->setAccessibleDescription(
        QStringLiteral("Adds character-level visual formatting. Text status messages remain available."));
    auto *soundCheck = new QCheckBox(QStringLiteral("Play a sound for an incorrect key"), this);
    soundCheck->setObjectName(QStringLiteral("soundFeedbackCheck"));
    soundCheck->setAccessibleDescription(QStringLiteral("Sound is disabled by default."));

    // Draw the box from palette colours so it stays visible in high contrast, where the default
    // indicator nearly disappears. Checked is a filled box, so the state does not rely on colour.
    const QString checkStyle = QStringLiteral(
        "QCheckBox { spacing: 0.5em; }"
        "QCheckBox::indicator { width: 1em; height: 1em; border: 2px solid palette(window-text);"
        " border-radius: 3px; background: palette(base); }"
        "QCheckBox::indicator:checked { background: palette(highlight); }"
        "QCheckBox:focus { outline: 2px solid palette(highlight); }");
    for (QCheckBox *check : {contrastCheck, visualCheck, soundCheck}) {
        check->setStyleSheet(checkStyle);
    }

    form->addRow(QStringLiteral("Text size:"), scaleCombo);
    form->addRow(contrastCheck);
    form->addRow(visualCheck);
    form->addRow(soundCheck);
    layout->addLayout(form);

    saveStatusLabel_ = new QLabel(this);
    saveStatusLabel_->setObjectName(QStringLiteral("settingsSaveStatus"));
    saveStatusLabel_->setWordWrap(true);
    auto *saveButton = new QPushButton(QStringLiteral("Save settings"), this);
    saveButton->setObjectName(QStringLiteral("saveSettingsButton"));
    saveButton->setAccessibleName(QStringLiteral("Save accessibility and feedback settings"));
    theme::setPrimary(saveButton);
    layout->addWidget(saveStatusLabel_);
    layout->addWidget(saveButton);
    layout->addStretch();

    showSavedPreferences();

    QWidget::setTabOrder(backButton, scaleCombo);
    QWidget::setTabOrder(scaleCombo, contrastCheck);
    QWidget::setTabOrder(contrastCheck, visualCheck);
    QWidget::setTabOrder(visualCheck, soundCheck);
    QWidget::setTabOrder(soundCheck, saveButton);

    // A changed control makes "Settings saved." stale, so clear it until the next save.
    const auto clearStatus = [this]() { saveStatusLabel_->clear(); };
    connect(scaleCombo, &QComboBox::currentIndexChanged, this, clearStatus);
    connect(contrastCheck, &QCheckBox::toggled, this, clearStatus);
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

domain::ProfilePreferences SettingsView::preferencesFromForm() const {
    domain::ProfilePreferences preferences =
        progressService_ ? progressService_->profile().preferences() : domain::ProfilePreferences{};
    preferences.textScalePercent =
        findChild<QComboBox *>(QStringLiteral("textScaleCombo"))->currentData().toInt();
    preferences.highContrast = findChild<QCheckBox *>(QStringLiteral("highContrastCheck"))->isChecked();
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
    return form.textScalePercent != saved.textScalePercent || form.highContrast != saved.highContrast ||
           form.showCharacterFeedback != saved.showCharacterFeedback || form.soundEnabled != saved.soundEnabled;
}

void SettingsView::showSavedPreferences() {
    const domain::ProfilePreferences preferences = progressService_
        ? progressService_->profile().preferences()
        : domain::ProfilePreferences{};
    auto *scaleCombo = findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    const int index = scaleCombo->findData(preferences.textScalePercent);
    scaleCombo->setCurrentIndex(index >= 0 ? index : 0);
    findChild<QCheckBox *>(QStringLiteral("highContrastCheck"))->setChecked(preferences.highContrast);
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
