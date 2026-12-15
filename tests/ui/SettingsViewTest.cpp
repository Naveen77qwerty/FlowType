#include "application/LessonRepository.h"
#include "application/ProgressService.h"
#include "infrastructure/JsonProgressRepository.h"
#include "infrastructure/JsonUserDirectory.h"
#include "ui/SettingsView.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QStandardPaths>
#include <QSignalSpy>
#include <QTimer>
#include <QPushButton>
#include <QTest>
#include <QTemporaryDir>

#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using typing::application::ProgressService;
using typing::domain::ProfilePreferences;
using typing::infrastructure::JsonProgressRepository;
using typing::infrastructure::JsonUserDirectory;
using typing::ui::SettingsView;

namespace {

class TwoLessons final : public typing::application::LessonRepository {
public:
    TwoLessons() : lessons_(2) {
        for (std::size_t i = 0; i < 2; ++i) {
            lessons_[i].id = "lesson-" + std::to_string(i + 1);
            lessons_[i].title = "Title " + std::to_string(i + 1);
            lessons_[i].order = static_cast<int>(i) + 1;
        }
    }
    const std::vector<typing::domain::Lesson> &lessons() const noexcept override { return lessons_; }

private:
    std::vector<typing::domain::Lesson> lessons_;
};

/// Answers the next message box with `which` as soon as it opens.
void answerNextDialog(QMessageBox::StandardButton which) {
    QTimer::singleShot(0, [which]() {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box != nullptr);
        box->button(which)->click();
    });
}


QString itemText(SettingsView &view, int row) {
    return view.findChild<QListWidget *>(QStringLiteral("userList"))->item(row)->text();
}

/// Add and switch users from the settings page; each user's stats are listed and each keeps their own settings.
void testUsers() {
    QTemporaryDir directory;
    assert(directory.isValid());
    auto service = ProgressService::forUsers(std::make_shared<JsonUserDirectory>(directory.path().toStdString()));
    ProfilePreferences big;
    big.textScalePercent = 150;
    assert(service->updatePreferences(big).ok);
    SettingsView view(service, std::make_shared<TwoLessons>());
    view.show();
    QApplication::processEvents();
    auto *list = view.findChild<QListWidget *>(QStringLiteral("userList"));
    auto *nameEdit = view.findChild<QLineEdit *>(QStringLiteral("newUserEdit"));
    auto *addButton = view.findChild<QPushButton *>(QStringLiteral("addUserButton"));
    auto *switchButton = view.findChild<QPushButton *>(QStringLiteral("switchUserButton"));
    auto *userStatus = view.findChild<QLabel *>(QStringLiteral("userStatus"));
    auto *scale = view.findChild<QComboBox *>(QStringLiteral("textScaleCombo"));
    assert(list && nameEdit && addButton && switchButton && userStatus && scale);

    // Nobody has started: the one user is active, with no WPM or accuracy yet.
    assert(list->count() == 1);
    assert(itemText(view, 0) == QStringLiteral("Learner (active)\nWPM — · Accuracy — · Lesson: Not started"));
    assert(!switchButton->isEnabled());

    QSignalSpy changed(&view, &SettingsView::activeUserChanged);
    nameEdit->setText(QStringLiteral("Alex"));
    addButton->click();
    assert(changed.count() == 1);
    assert(list->count() == 2 && service->activeUserIndex() == 1);
    assert(itemText(view, 1).startsWith(QStringLiteral("Alex (active)")));
    assert(nameEdit->text().isEmpty());
    assert(list->currentRow() == 1);
    assert(scale->currentData().toInt() == 100);  // the form shows Alex's own settings, not the first user's 150%

    // Blank and repeated names are refused with a reason, and nobody is added.
    addButton->click();
    assert(list->count() == 2 && !userStatus->text().isEmpty());
    nameEdit->setText(QStringLiteral("alex"));
    addButton->click();
    assert(list->count() == 2 && userStatus->text().contains(QStringLiteral("already exists")));
    assert(changed.count() == 1);

    // Alex practises and finishes a lesson; the list shows it the next time the page opens.
    typing::domain::TestResult run;
    run.wpm = 50.0;
    run.accuracy = 90.0;
    assert(service->recordResult(run).ok);
    assert(service->recordLessonCompletion("lesson-1", 95.0).ok);
    view.hide();
    view.show();
    QApplication::processEvents();
    assert(itemText(view, 1) == QStringLiteral("Alex (active)\nWPM 50.0 · Accuracy 90.0% · Lesson 2: Title 2"));
    assert(itemText(view, 0) == QStringLiteral("Learner\nWPM — · Accuracy — · Lesson: Not started"));

    // Switching back shows the first user's own settings and keeps Alex's progress.
    list->setCurrentRow(0);
    assert(switchButton->isEnabled());
    switchButton->click();
    assert(changed.count() == 2 && service->activeUserIndex() == 0);
    assert(scale->currentData().toInt() == 150);
    assert(itemText(view, 0).startsWith(QStringLiteral("Learner (active)")));
    assert(service->userProfile(1).hasCompletedLesson("lesson-1"));

    // Unsaved edits are not carried over to the other user: Cancel stays put, Discard switches.
    scale->setCurrentIndex(scale->findData(125));
    list->setCurrentRow(1);
    answerNextDialog(QMessageBox::Cancel);
    switchButton->click();
    assert(service->activeUserIndex() == 0 && changed.count() == 2);
    answerNextDialog(QMessageBox::Discard);
    switchButton->click();
    assert(service->activeUserIndex() == 1 && changed.count() == 3);
    assert(service->userProfile(0).preferences().textScalePercent == 150);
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

/// The keyboard layout is a setting: only layouts with ready lessons are offered, and it is saved like the others.
void testKeyboardLayoutSetting() {
    QTemporaryDir directory;
    assert(directory.isValid());
    const std::string path = directory.filePath(QStringLiteral("layout.json")).toStdString();
    auto service = std::make_shared<ProgressService>(std::make_shared<JsonProgressRepository>(path));
    SettingsView view(service);
    view.show();
    QApplication::processEvents();
    auto *combo = view.findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"));
    auto *save = view.findChild<QPushButton *>(QStringLiteral("saveSettingsButton"));
    assert(combo != nullptr && save != nullptr);
    assert(combo->count() == 30 && combo->itemData(0).toString() == QStringLiteral("us"));
    assert(combo->findData(QStringLiteral("es")) >= 0 && combo->findData(QStringLiteral("br-abnt2")) >= 0);
    assert(combo->findData(QStringLiteral("de")) >= 0 && combo->findData(QStringLiteral("cs")) >= 0);
    assert(combo->findData(QStringLiteral("dvorak")) < 0 && combo->findData(QStringLiteral("fr")) < 0);  // lessons not ready
    assert(combo->currentData().toString() == QStringLiteral("us"));

    QSignalSpy saved(&view, &SettingsView::settingsSaved);
    combo->setCurrentIndex(combo->findData(QStringLiteral("es")));
    save->click();
    assert(saved.count() == 1);
    assert(service->profile().preferences().keyboardLayout == "es");
    assert(JsonProgressRepository(path).load().profile.preferences().keyboardLayout == "es");

    // The form starts from the saved layout, and leaving with another one chosen asks to save it.
    SettingsView again(service);
    assert(again.findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"))->currentData().toString() == QStringLiteral("es"));
    auto *againCombo = again.findChild<QComboBox *>(QStringLiteral("keyboardLayoutCombo"));
    againCombo->setCurrentIndex(againCombo->findData(QStringLiteral("uk")));
    QSignalSpy left(&again, &SettingsView::backRequested);
    answerNextDialog(QMessageBox::Cancel);
    again.requestBack();
    assert(left.count() == 0);
    answerNextDialog(QMessageBox::Discard);
    again.requestBack();
    assert(left.count() == 1 && againCombo->currentData().toString() == QStringLiteral("es"));
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testUsers();
    testKeyboardLayoutSetting();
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

    // Back, then the users (Switch is skipped while the active user is selected), then the settings.
    back->setFocus();
    QTest::keyClick(back, Qt::Key_Tab);
    assert(view.findChild<QListWidget *>(QStringLiteral("userList"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(view.findChild<QLineEdit *>(QStringLiteral("newUserEdit"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    assert(view.findChild<QPushButton *>(QStringLiteral("addUserButton"))->hasFocus());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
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
    assert(fontCombo->itemData(0).toString().isEmpty() && fontCombo->currentIndex() == 0);  // the default is first
    QString picked;  // stays empty on a machine that lists no families, which is what the combo then holds too
    if (fontCombo->count() < 2) {
        // The machine lists no font families at all (some headless setups do), so there is none to pick.
        std::fprintf(stderr, "no font families on this machine: the font choice is not checked here\n");
    } else {
        fontCombo->setCurrentIndex(1);
        picked = fontCombo->currentData().toString();
        assert(!picked.isEmpty());
        save->click();
        assert(service->profile().preferences().fontFamily == picked.toStdString());
        assert(JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString())
                   .load().profile.preferences().fontFamily == picked.toStdString());
    }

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

    // Appearance: the button flips between dark and light, saving keeps it, leaving without saving drops it.
    auto *appearance = view.findChild<QPushButton *>(QStringLiteral("appearanceButton"));
    assert(appearance != nullptr);
    assert(service->profile().preferences().appearance == "system");
    const bool systemDark = typing::ui::theme::systemPalette().color(QPalette::Window).lightness() < 128;
    assert(appearance->text().startsWith(systemDark ? QStringLiteral("Dark") : QStringLiteral("Light")));
    appearance->click();
    assert(appearance->text().startsWith(systemDark ? QStringLiteral("Light") : QStringLiteral("Dark")));
    answerNextDialog(QMessageBox::Discard);
    view.requestBack();
    assert(service->profile().preferences().appearance == "system");  // discarded
    assert(appearance->text().startsWith(systemDark ? QStringLiteral("Dark") : QStringLiteral("Light")));
    appearance->click();
    save->click();
    const std::string flipped = systemDark ? "light" : "dark";
    assert(service->profile().preferences().appearance == flipped);
    assert(JsonProgressRepository(directory.filePath(QStringLiteral("profile.json")).toStdString())
               .load().profile.preferences().appearance == flipped);
    appearance->click();
    save->click();
    assert(service->profile().preferences().appearance == (systemDark ? "dark" : "light"));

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
