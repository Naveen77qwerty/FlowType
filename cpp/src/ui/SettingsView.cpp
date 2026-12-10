#include "ui/SettingsView.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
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
    rootLayout_ = new QVBoxLayout(this);
    rootLayout_->setContentsMargins(theme::metrics::pageMarginX, theme::metrics::pageMarginY,
                                    theme::metrics::pageMarginX, theme::metrics::pageMarginY);
    rootLayout_->setSpacing(theme::metrics::spacing);
    auto *layout = rootLayout_;
    auto *header = new QHBoxLayout();
    auto *backButton = new QPushButton(QStringLiteral("Back"), this);
    backButton->setObjectName(QStringLiteral("settingsBackButton"));
    backButton->setAccessibleName(QStringLiteral("Back to modes from settings"));
    auto *heading = new QLabel(QStringLiteral("Accessibility and preferences"), this);
    heading->setObjectName(QStringLiteral("settingsHeading"));
    theme::setTextRole(heading, theme::TextRole::Heading);
    header->addWidget(backButton);
    header->addWidget(heading);
    header->addStretch();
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
    layout->addWidget(saveStatusLabel_);
    layout->addWidget(saveButton);
    layout->addStretch();

    const domain::ProfilePreferences preferences = progressService_
        ? progressService_->profile().preferences()
        : domain::ProfilePreferences{};
    const int index = scaleCombo->findData(preferences.textScalePercent);
    scaleCombo->setCurrentIndex(index >= 0 ? index : 0);
    contrastCheck->setChecked(preferences.highContrast);
    visualCheck->setChecked(preferences.showCharacterFeedback);
    soundCheck->setChecked(preferences.soundEnabled);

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
    connect(backButton, &QPushButton::clicked, this, &SettingsView::backRequested);
    connect(saveButton, &QPushButton::clicked, this, &SettingsView::saveSettings);
}

void SettingsView::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    const int margin = theme::centeredMargin(width());
    rootLayout_->setContentsMargins(margin, theme::metrics::pageMarginY, margin, theme::metrics::pageMarginY);
}

void SettingsView::saveSettings() {
    if (!progressService_) {
        saveStatusLabel_->setText(QStringLiteral("Settings could not be saved."));
        return;
    }

    auto *scaleCombo = findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    auto *contrastCheck = findChild<QCheckBox *>(QStringLiteral("highContrastCheck"));
    auto *visualCheck = findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *soundCheck = findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    domain::ProfilePreferences preferences = progressService_->profile().preferences();
    preferences.textScalePercent = scaleCombo->currentData().toInt();
    preferences.highContrast = contrastCheck->isChecked();
    preferences.showCharacterFeedback = visualCheck->isChecked();
    preferences.soundEnabled = soundCheck->isChecked();

    const application::ProgressSaveResult result =
        progressService_->updatePreferences(std::move(preferences));
    if (!result.ok) {
        saveStatusLabel_->setText(QStringLiteral("Settings were not saved: %1")
                                      .arg(QString::fromStdString(result.errorMessage)));
        return;
    }
    saveStatusLabel_->setText(QStringLiteral("Settings saved."));
    emit settingsSaved();
}

}  // namespace typing::ui
