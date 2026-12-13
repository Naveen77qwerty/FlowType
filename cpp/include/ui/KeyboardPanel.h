#pragma once

#include <QWidget>

class QActionGroup;
class QLabel;
class QMenu;

namespace typing::ui {

class KeyboardWidget;

/// The on-screen keyboard with a line above it that names the layout in use and holds its quick settings: a menu to
/// pick another layout without leaving the page, and a way into the full settings. Practice and Lessons both show
/// this panel, so the quick settings are there wherever the keyboard is.
class KeyboardPanel final : public QWidget {
    Q_OBJECT

public:
    explicit KeyboardPanel(QWidget *parent = nullptr);

    [[nodiscard]] KeyboardWidget *keyboard() const noexcept { return keyboard_; }

    /// Shows the layout now in use (its name, and the checked entry of the menu). Call it when the layout changes.
    void refreshLayout();

signals:
    /// The learner picked a layout from the quick settings. Nothing has changed yet: the owner decides.
    void layoutChosen(const QString &layoutId);
    /// The learner chose "All settings...".
    void settingsRequested();

private:
    KeyboardWidget *keyboard_ = nullptr;
    QLabel *layoutName_ = nullptr;
    QMenu *menu_ = nullptr;
    QActionGroup *layouts_ = nullptr;
};

}  // namespace typing::ui
