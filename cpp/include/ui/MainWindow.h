#pragma once

#include <QMainWindow>
#include <QPalette>
#include <QPointer>
#include <QString>

#include <memory>

class QCloseEvent;
class QLabel;
class QStackedWidget;

namespace typing::application {
class ProgressService;
}

namespace typing::domain {
struct ProfilePreferences;
}

namespace typing::ui {
class PracticeView;
class TeachingView;
class SettingsView;
class SplashView;
}

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(
        QWidget *parent = nullptr,
        std::shared_ptr<typing::application::ProgressService> progressService = {},
        int splashMilliseconds = 1500);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    /// Applies the active user's saved settings.
    void applyPreferences();
    /// Applies `preferences` to the whole app: the saved ones, or the look settings is showing before it is saved.
    void applyPreferences(const typing::domain::ProfilePreferences &preferences);
    void applyControlStyles(const QPalette &palette);
    void showHome();
    void navigateBack();
    /// Shows the settings page. Back from it returns to `from`, the page that opened it.
    void openSettings(QWidget *from);
    /// Applies a layout picked in the keyboard's quick settings: saved with the other settings, in force at once.
    void chooseKeyboardLayout(const QString &layoutId);
    void closeSettings();

    QStackedWidget *stack_ = nullptr;
    QWidget *homePage_ = nullptr;
    typing::ui::PracticeView *practiceView_ = nullptr;
    typing::ui::TeachingView *teachingView_ = nullptr;
    typing::ui::SettingsView *settingsView_ = nullptr;
    QPointer<QWidget> settingsReturnTo_;
    std::shared_ptr<typing::application::ProgressService> progressService_;
    QString defaultFontFamily_;
    QPalette standardPalette_;  // the system palette, before any look was applied
    QLabel *homeStatusLabel_ = nullptr;
    typing::ui::SplashView *splashView_ = nullptr;
};
