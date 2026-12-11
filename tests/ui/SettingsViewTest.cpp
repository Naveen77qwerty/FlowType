#include "application/ProgressService.h"
#include "infrastructure/JsonProgressRepository.h"
#include "ui/SettingsView.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QMessageBox>
#include <QSignalSpy>
#include <QTimer>
#include <QPushButton>
#include <QTest>
#include <QTemporaryDir>

#include <cassert>
#include <memory>

using typing::application::ProgressService;
using typing::domain::ProfilePreferences;
using typing::infrastructure::JsonProgressRepository;
using typing::ui::SettingsView;

namespace {

/// Answers the next message box with `which` as soon as it opens.
void answerNextDialog(QMessageBox::StandardButton which) {
    QTimer::singleShot(0, [which]() {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box != nullptr);
        box->button(which)->click();
    });
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QTemporaryDir directory;
    assert(directory.isValid());
    auto service = std::make_shared<ProgressService>(
        std::make_shared<JsonProgressRepository>(
            directory.filePath(QStringLiteral("profile.json")).toStdString()));

    ProfilePreferences initial;
    initial.textScalePercent = 125;
    initial.highContrast = true;
    initial.showCharacterFeedback = false;
    initial.soundEnabled = true;
    assert(service->updatePreferences(initial).ok);

    SettingsView view(service);
    view.show();
    view.activateWindow();
    QTest::qWaitForWindowActive(&view);
    QApplication::processEvents();
    auto *scale = view.findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    auto *contrast = view.findChild<QCheckBox *>(QStringLiteral("highContrastCheck"));
    auto *visual = view.findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *sound = view.findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    auto *save = view.findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    auto *back = view.findChild<QPushButton *>(QStringLiteral("settingsBackButton"));
    assert(scale != nullptr && contrast != nullptr && visual != nullptr && sound != nullptr && save != nullptr);
    assert(back != nullptr);

    back->setFocus();
    QTest::keyClick(back, Qt::Key_Tab);
    assert(scale->hasFocus());

    assert(scale->currentData().toInt() == 125);
    assert(contrast->isChecked());
    assert(!visual->isChecked());
    assert(sound->isChecked());

    scale->setCurrentIndex(scale->findData(150));
    contrast->setChecked(false);
    visual->setChecked(true);
    sound->setChecked(false);
    save->click();

    const auto &saved = service->profile().preferences();
    assert(saved.textScalePercent == 150);
    assert(!saved.highContrast);
    assert(saved.showCharacterFeedback);
    assert(!saved.soundEnabled);

    auto reloaded = JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString()).load();
    assert(reloaded.profile.preferences().textScalePercent == 150);
    assert(!reloaded.profile.preferences().highContrast);
    assert(reloaded.profile.preferences().showCharacterFeedback);
    assert(!reloaded.profile.preferences().soundEnabled);

    auto defaults = std::make_shared<ProgressService>(
        std::make_shared<JsonProgressRepository>(
            directory.filePath(QStringLiteral("fresh-profile.json")).toStdString()));
    SettingsView defaultView(defaults);
    auto *defaultSound = defaultView.findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    assert(defaultSound != nullptr && !defaultSound->isChecked());

    // Leaving with unsaved changes asks first. Cancel stays; Discard leaves and shows the saved values again.
    QSignalSpy left(&view, &SettingsView::backRequested);
    view.requestBack();
    assert(left.count() == 1);  // nothing changed since the save: no question
    contrast->setChecked(true);
    answerNextDialog(QMessageBox::Cancel);
    back->click();
    assert(left.count() == 1 && contrast->isChecked());
    answerNextDialog(QMessageBox::Discard);
    back->click();
    assert(left.count() == 2 && !contrast->isChecked());
    assert(!service->profile().preferences().highContrast);
    // Save keeps the change.
    sound->setChecked(true);
    answerNextDialog(QMessageBox::Save);
    view.requestBack();
    assert(left.count() == 3 && service->profile().preferences().soundEnabled);
}
