#pragma once

#include <QWidget>

class QLabel;

namespace typing::ui {

class KeyboardWidget;

/// The on-screen keyboard with a line above it that names the layout in use and links to the keyboard settings.
/// Practice and Lessons both show this panel, so the link is there wherever the keyboard is.
class KeyboardPanel final : public QWidget {
    Q_OBJECT

public:
    explicit KeyboardPanel(QWidget *parent = nullptr);

    [[nodiscard]] KeyboardWidget *keyboard() const noexcept { return keyboard_; }

    /// Shows the name of the layout now in use. Call it when the layout changes.
    void refreshLayout();

signals:
    /// The learner asked to change the keyboard layout.
    void settingsRequested();

private:
    KeyboardWidget *keyboard_ = nullptr;
    QLabel *layoutName_ = nullptr;
};

}  // namespace typing::ui
