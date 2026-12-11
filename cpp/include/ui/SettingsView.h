#pragma once

#include "application/KeyboardLayout.h"
#include "application/ProgressService.h"

#include <QColor>
#include <QString>
#include <QWidget>

#include <array>
#include <memory>
#include <string>
#include <vector>

class QLabel;

namespace typing::ui {

class SettingsView final : public QWidget {
    Q_OBJECT

public:
    explicit SettingsView(
        std::shared_ptr<application::ProgressService> progressService,
        QWidget *parent = nullptr);

    /// Leaves settings. Unsaved changes are saved, discarded or kept (Cancel) as the user chooses.
    void requestBack();

    /// Adds a font file to the app and selects its first family. Returns false (and says why on the page) when the
    /// file is not a usable font. The font is kept for next time once settings are saved.
    bool addFontFile(const QString &path);

    /// Chooses the keyboard accent for one finger. An invalid colour goes back to the colour the scheme gives it.
    /// Like every setting it is kept once settings are saved.
    void setFingerAccent(application::Finger finger, const QColor &color);

signals:
    void backRequested();
    void settingsSaved();

private slots:
    bool saveSettings();

private:
    [[nodiscard]] domain::ProfilePreferences preferencesFromForm() const;
    [[nodiscard]] bool hasUnsavedChanges() const;
    void showSavedPreferences();
    void fillFontCombo(const QString &selectedFamily);
    void refreshAccentButtons();

    std::shared_ptr<application::ProgressService> progressService_;
    QLabel *saveStatusLabel_ = nullptr;
    std::vector<std::string> customFontFiles_;
    std::array<QString, 5> fingerAccents_;  // "#rrggbb" per finger (pinky..thumb), empty: the scheme's colour
};

}  // namespace typing::ui
