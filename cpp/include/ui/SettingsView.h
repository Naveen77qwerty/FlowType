#pragma once

#include "application/ProgressService.h"

#include <QWidget>

#include <memory>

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

signals:
    void backRequested();
    void settingsSaved();

private slots:
    bool saveSettings();

private:
    [[nodiscard]] domain::ProfilePreferences preferencesFromForm() const;
    [[nodiscard]] bool hasUnsavedChanges() const;
    void showSavedPreferences();

    std::shared_ptr<application::ProgressService> progressService_;
    QLabel *saveStatusLabel_ = nullptr;
};

}  // namespace typing::ui
