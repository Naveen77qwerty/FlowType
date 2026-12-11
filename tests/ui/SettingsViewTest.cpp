#include "application/ProgressService.h"
#include "infrastructure/JsonProgressRepository.h"
#include "ui/SettingsView.h"

#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QMessageBox>
#include <QStandardPaths>
#include <QSignalSpy>
#include <QTimer>
#include <QPushButton>
#include <QTest>
#include <QTemporaryDir>

#include <cassert>
#include <memory>
#include <vector>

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


/// Any installed font file, so the test can add a real one. Empty when the machine has none.
QString findFontFile() {
    for (const QString &dir : QStandardPaths::standardLocations(QStandardPaths::FontsLocation)) {
        QDirIterator files(dir, {QStringLiteral("*.ttf")}, QDir::Files, QDirIterator::Subdirectories);
        if (files.hasNext()) {
            return files.next();
        }
    }
    return {};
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
    initial.showCharacterFeedback = false;
    initial.soundEnabled = true;
    assert(service->updatePreferences(initial).ok);

    SettingsView view(service);
    view.show();
    view.activateWindow();
    QTest::qWaitForWindowActive(&view);
    QApplication::processEvents();
    auto *scale = view.findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    auto *visual = view.findChild<QCheckBox *>(QStringLiteral("visualFeedbackCheck"));
    auto *sound = view.findChild<QCheckBox *>(QStringLiteral("soundFeedbackCheck"));
    auto *save = view.findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    auto *back = view.findChild<QPushButton *>(QStringLiteral("settingsBackButton"));
    assert(scale != nullptr && visual != nullptr && sound != nullptr && save != nullptr);
    assert(back != nullptr);

    back->setFocus();
    QTest::keyClick(back, Qt::Key_Tab);
    assert(scale->hasFocus());

    assert(scale->currentData().toInt() == 125);
    assert(!visual->isChecked());
    assert(sound->isChecked());

    scale->setCurrentIndex(scale->findData(150));
    visual->setChecked(true);
    sound->setChecked(false);
    save->click();

    const auto &saved = service->profile().preferences();
    assert(saved.textScalePercent == 150);
    assert(saved.showCharacterFeedback);
    assert(!saved.soundEnabled);

    auto reloaded = JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString()).load();
    assert(reloaded.profile.preferences().textScalePercent == 150);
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
    visual->setChecked(false);
    answerNextDialog(QMessageBox::Cancel);
    back->click();
    assert(left.count() == 1 && !visual->isChecked());
    answerNextDialog(QMessageBox::Discard);
    back->click();
    assert(left.count() == 2 && visual->isChecked());
    // Save keeps the change.
    sound->setChecked(true);
    answerNextDialog(QMessageBox::Save);
    view.requestBack();
    assert(left.count() == 3 && service->profile().preferences().soundEnabled);

    // Fonts: the default is first, any installed family can be picked and is saved.
    auto *fontCombo = view.findChild<QComboBox *>(QStringLiteral("fontFamilyCombo"));
    auto *addFont = view.findChild<QPushButton *>(QStringLiteral("addFontButton"));
    assert(fontCombo != nullptr && addFont != nullptr);
    assert(fontCombo->count() > 1 && fontCombo->itemData(0).toString().isEmpty() && fontCombo->currentIndex() == 0);
    fontCombo->setCurrentIndex(1);
    const QString picked = fontCombo->currentData().toString();
    assert(!picked.isEmpty());
    save->click();
    assert(service->profile().preferences().fontFamily == picked.toStdString());
    assert(JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString())
               .load().profile.preferences().fontFamily == picked.toStdString());

    // Appearance: monochrome is the default scheme, and each finger shows the accent it currently has.
    auto *schemeCombo = view.findChild<QComboBox *>(QStringLiteral("colorSchemeCombo"));
    auto *resetAccents = view.findChild<QPushButton *>(QStringLiteral("resetAccentsButton"));
    assert(schemeCombo != nullptr && resetAccents != nullptr);
    assert(schemeCombo->currentData().toString() == QStringLiteral("monochrome"));
    std::vector<QPushButton *> accentButtons;
    for (int i = 0; i < 5; ++i) {
        auto *accentButton = view.findChild<QPushButton *>(QStringLiteral("fingerAccentButton%1").arg(i));
        assert(accentButton != nullptr);
        accentButtons.push_back(accentButton);
    }
    assert(accentButtons[0]->text() == QStringLiteral("Pinky: #6a6a6a"));  // the monochrome ramp
    assert(accentButtons[3]->text() == QStringLiteral("Index: #bbbbbb"));

    // Switching scheme shows that scheme's own finger colours, and counts as an unsaved change.
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("color")));
    assert(accentButtons[0]->text() == QStringLiteral("Pinky: #b07aa1"));
    assert(accentButtons[3]->text() == QStringLiteral("Index: #edc948"));
    answerNextDialog(QMessageBox::Discard);
    view.requestBack();
    assert(schemeCombo->currentData().toString() == QStringLiteral("monochrome"));  // discarded
    assert(service->profile().preferences().colorScheme == "monochrome");

    // A chosen accent replaces the scheme's colour for that finger only; Save keeps scheme and accent.
    view.setFingerAccent(typing::application::Finger::Index, QColor("#123456"));
    assert(accentButtons[3]->text() == QStringLiteral("Index: #123456"));
    assert(accentButtons[0]->text() == QStringLiteral("Pinky: #6a6a6a"));
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("color")));
    assert(accentButtons[3]->text() == QStringLiteral("Index: #123456"));  // a chosen accent survives a scheme switch
    save->click();
    assert(service->profile().preferences().colorScheme == "color");
    assert(service->profile().preferences().fingerAccents[3] == "#123456");
    assert(service->profile().preferences().fingerAccents[0].empty());
    const auto savedLook = JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString()).load();
    assert(savedLook.profile.preferences().colorScheme == "color");
    assert(savedLook.profile.preferences().fingerAccents[3] == "#123456");

    // Reset puts every finger back on the scheme's colour (an unsaved change until saved).
    resetAccents->click();
    assert(accentButtons[3]->text() == QStringLiteral("Index: #edc948"));
    save->click();
    assert(service->profile().preferences().fingerAccents[3].empty());
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("monochrome")));
    save->click();
    assert(service->profile().preferences().colorScheme == "monochrome");

    // A file that is not a font is refused and nothing changes.
    assert(!view.addFontFile(directory.filePath(QStringLiteral("missing.ttf"))));
    assert(fontCombo->currentData().toString() == picked);

    // A real font file is added and selected; leaving without saving drops it, saving keeps it.
    const QString fontFile = findFontFile();
    if (fontFile.isEmpty()) {
        qWarning("no installed .ttf file found: skipping the add-a-font checks");
        return 0;
    }
    assert(view.addFontFile(fontFile));
    const QString added = fontCombo->currentData().toString();
    assert(!added.isEmpty());
    answerNextDialog(QMessageBox::Discard);  // the new font is an unsaved change
    view.requestBack();
    assert(service->profile().preferences().customFontFiles.empty());
    assert(fontCombo->currentData().toString() == picked);

    assert(view.addFontFile(fontFile));
    save->click();
    const auto &savedFonts = service->profile().preferences();
    assert(savedFonts.fontFamily == added.toStdString());
    assert(savedFonts.customFontFiles == std::vector<std::string>{fontFile.toStdString()});
    const auto onDisk = JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString()).load();
    assert(onDisk.profile.preferences().customFontFiles == savedFonts.customFontFiles);
}
