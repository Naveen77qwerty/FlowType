#pragma once

#include <QWidget>

class QLabel;
class QProgressBar;
class QTimer;
class QVariantAnimation;

namespace typing::ui {

namespace typewriter {
class Sequence;
class TypewriterLabel;
}  // namespace typewriter

class SplashLogoWidget;

/// Start-up screen: the name types itself out and a compact keyboard logo clicks a key at a time while the loading bar fills.
/// It only draws; MainWindow decides when to show it and what comes next.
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
    void lightNextKey();

    SplashLogoWidget *logo_ = nullptr;
    typewriter::TypewriterLabel *title_ = nullptr;
    typewriter::Sequence *nameSequence_ = nullptr;
    QProgressBar *bar_ = nullptr;
    QTimer *letterTimer_ = nullptr;
    QTimer *doneTimer_ = nullptr;
    QVariantAnimation *barAnimation_ = nullptr;
    int nextKey_ = 0;
    int lastKey_ = -1;
};

}  // namespace typing::ui
