#pragma once

#include "application/ProgressService.h"

#include <QWidget>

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

    std::shared_ptr<application::ProgressService> progressService_;
    QLabel *saveStatusLabel_ = nullptr;
    std::vector<std::string> customFontFiles_;
};

}  // namespace typing::ui
