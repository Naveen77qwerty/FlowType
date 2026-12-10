#pragma once

#include <QWidget>

class QLabel;
class QProgressBar;
class QTimer;
class QVariantAnimation;

namespace typing::ui {

class KeyboardWidget;

/// Start-up screen: the on-screen keyboard is the logo, and its keys light up one by one to spell FLOWTYPE
/// while a thin bar fills. It only draws; MainWindow decides when to show it and what comes next.
class SplashView final : public QWidget {
    Q_OBJECT

public:
    explicit SplashView(QWidget *parent = nullptr);

    /// Plays the animation for `durationMs`, then emits finished().
    void start(int durationMs);

    /// The letters spelled by the logo, in order.
    [[nodiscard]] static const char32_t *logoLetters() noexcept;

signals:
    void finished();

private:
    void lightNextLetter();

    KeyboardWidget *logo_ = nullptr;
    QProgressBar *bar_ = nullptr;
    QTimer *letterTimer_ = nullptr;
    QTimer *doneTimer_ = nullptr;
    QVariantAnimation *barAnimation_ = nullptr;
    int nextLetter_ = 0;
};

}  // namespace typing::ui
