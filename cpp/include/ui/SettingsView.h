#pragma once

#include "application/ProgressService.h"

#include <QWidget>

#include <memory>

class QLabel;
class QResizeEvent;
class QVBoxLayout;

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

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void saveSettings();

private:
    std::shared_ptr<application::ProgressService> progressService_;
    QVBoxLayout *rootLayout_ = nullptr;
    QLabel *saveStatusLabel_ = nullptr;
};

}  // namespace typing::ui
