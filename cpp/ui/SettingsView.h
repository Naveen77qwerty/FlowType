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

signals:
    void backRequested();
    void settingsSaved();

private slots:
    void saveSettings();

private:
    std::shared_ptr<application::ProgressService> progressService_;
    QLabel *saveStatusLabel_ = nullptr;
};

}  // namespace typing::ui
