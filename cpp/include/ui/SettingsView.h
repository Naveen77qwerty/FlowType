#pragma once

#include "application/KeyboardLayout.h"
#include "application/LessonRepository.h"
#include "application/ProgressService.h"

#include <QColor>
#include <QString>
#include <QWidget>

#include <array>
#include <memory>
#include <string>
#include <vector>

class QLabel;
class QShowEvent;

namespace typing::ui {

class SettingsView final : public QWidget {
    Q_OBJECT

public:
    explicit SettingsView(
        std::shared_ptr<application::ProgressService> progressService,
        std::shared_ptr<const application::LessonRepository> lessonRepository = nullptr,
        QWidget *parent = nullptr);

    /// Shows the saved settings again, for when something else (the keyboard's quick settings) changed them.
    void reloadSavedPreferences();

    /// Leaves settings. Unsaved changes are saved, discarded or kept (Cancel) as the user chooses.
    void requestBack();

    /// Adds a font file to the app and selects its first family. Returns false (and says why on the page) when the
    /// file is not a usable font. The font is kept for next time once settings are saved.
    bool addFontFile(const QString &path);

    /// Chooses the keyboard accent for one finger. An invalid colour goes back to the colour the scheme gives it.
    /// Like every setting it is kept once settings are saved.
    void setFingerAccent(application::Finger finger, const QColor &color);

    /// Chooses the app's accent colour. An invalid colour goes back to the theme's own accent. Like every setting it is
    /// kept once settings are saved.
    void setAccentColor(const QColor &color);

signals:
    void backRequested();
    void settingsSaved();
    /// Another user is now the active one (switched to, or just added).
    void activeUserChanged();
    /// The look the form now shows (theme, appearance, accents, corners, spacing, text size and font) on top of the
    /// saved settings, for the window to wear before it is saved. After a discard it is the saved look again.
    void lookPreviewed(const typing::domain::ProfilePreferences &preferences);

protected:
    void showEvent(QShowEvent *event) override;

private slots:
    bool saveSettings();

private:
    /// True when it is fine to carry on: nothing was unsaved, or the user saved or discarded it. False on Cancel or a failed save.
    [[nodiscard]] bool resolveUnsavedChanges();
    void refreshUsers();
    void switchToUser(std::size_t index);
    void addUser();
    [[nodiscard]] domain::ProfilePreferences preferencesFromForm() const;
    [[nodiscard]] bool hasUnsavedChanges() const;
    void showSavedPreferences();
    void fillFontCombo(const QString &selectedFamily);
    void refreshAccentButtons();
    /// Whether the form's appearance is dark, resolving "system" against the desktop's own palette.
    [[nodiscard]] bool appearanceIsDark() const;
    void refreshAppearanceButton();
    void refreshAccentColorButton();
    /// The saved settings with the form's look in place of theirs.
    [[nodiscard]] domain::ProfilePreferences lookFromForm() const;
    /// Shows the form's look in the window (lookPreviewed), unless the form is being filled from the saved settings.
    void previewLook();

    std::shared_ptr<application::ProgressService> progressService_;
    std::shared_ptr<const application::LessonRepository> lessonRepository_;
    QLabel *saveStatusLabel_ = nullptr;
    QLabel *userStatusLabel_ = nullptr;
    std::vector<std::string> customFontFiles_;
    QString appearance_ = QStringLiteral("system");  // "system", "light" or "dark"
    std::array<QString, 5> fingerAccents_;  // "#rrggbb" per finger (pinky..thumb), empty: the scheme's colour
    QString accentColor_;  // "#rrggbb", empty: the theme's accent
    bool fillingForm_ = false;  // true while showSavedPreferences() sets the controls
};

}  // namespace typing::ui
