#include "ui/KeyboardPanel.h"

#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"
#include "ui/Theme.h"
#include "ui/TypewriterText.h"

#include <QAction>
#include <QActionGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidgetAction>

namespace typing::ui {

KeyboardPanel::KeyboardPanel(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("keyboardPanel"));
    keyboard_ = new KeyboardWidget(this);

    layoutName_ = new QLabel(this);
    layoutName_->setObjectName(QStringLiteral("keyboardLayoutName"));
    auto *quick = new typewriter::TypewriterButton(QStringLiteral("⚙ Quick settings"), this);
    quick->setObjectName(QStringLiteral("keyboardQuickSettings"));
    quick->setAccessibleName(QStringLiteral("Quick settings. Opens a menu to choose the keyboard layout"));
    quick->setFocusPolicy(Qt::TabFocus);  // reachable with Tab, but a click does not pull focus out of the typing area

    // The menu: one checkable entry per layout on offer, then the way into the full settings.
    menu_ = new QMenu(this);
    menu_->setObjectName(QStringLiteral("keyboardQuickMenu"));
    // The menu has rounded corners, so its window must not paint a square backdrop behind them.
    menu_->setWindowFlag(Qt::FramelessWindowHint);
    menu_->setWindowFlag(Qt::NoDropShadowWindowHint);
    menu_->setAttribute(Qt::WA_TranslucentBackground);
    // A heading as a label of its own: a style sheet leaves a menu's built-in section title unpainted.
    auto *heading = new QLabel(QStringLiteral("Keyboard layout"), menu_);
    // The left padding lines the heading up with the entries, whose left padding holds the tick (see menuStyleSheet).
    heading->setStyleSheet(QStringLiteral("font-weight: bold; padding: 6px 16px; padding-left: 32px; background: transparent;"));
    auto *headingAction = new QWidgetAction(menu_);
    headingAction->setDefaultWidget(heading);
    menu_->addAction(headingAction);
    layouts_ = new QActionGroup(this);
    for (const application::KeyboardLayout *layout : application::KeyboardLayout::offered()) {
        const QString id = QString::fromStdString(layout->id());
        QAction *entry = menu_->addAction(QString::fromStdString(layout->name()));
        entry->setCheckable(true);
        entry->setData(id);
        layouts_->addAction(entry);
        connect(entry, &QAction::triggered, this, [this, id]() { emit layoutChosen(id); });
    }
    menu_->addSeparator();
    QAction *all = menu_->addAction(QStringLiteral("All settings…"));
    all->setObjectName(QStringLiteral("keyboardAllSettingsAction"));
    connect(all, &QAction::triggered, this, &KeyboardPanel::settingsRequested);
    connect(quick, &QPushButton::clicked, this, [this, quick]() {
        // Open it under the button, its right edge on the button's, so it stays inside the page.
        menu_->popup(quick->mapToGlobal(QPoint(quick->width() - menu_->sizeHint().width(), quick->height())));
    });

    auto *header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->addWidget(layoutName_, 1);
    header->addWidget(quick);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addLayout(header);
    layout->addWidget(keyboard_, 0, Qt::AlignHCenter);

    // One size on every page: the keyboard is always the same, never stretched to fill its column. The panel around it
    // is as wide as the keyboard, unless its own header needs more (a long layout name at a large text size, or a
    // wider font on another system), in which case the panel grows and the keyboard sits in the middle of it. Pinning
    // the panel to the keyboard's width instead squeezes the header and cuts the layout name off. Whoever places the
    // panel centres it.
    keyboard_->setFixedSize(theme::metrics::keyboardWidth,
                            keyboard_->heightForWidth(theme::metrics::keyboardWidth));
    setMinimumWidth(theme::metrics::keyboardWidth);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    refreshLayout();
}

void KeyboardPanel::refreshLayout() {
    const application::KeyboardLayout &current = application::KeyboardLayout::current();
    layoutName_->setText(QStringLiteral("Keyboard: %1").arg(QString::fromStdString(current.name())));
    for (QAction *entry : layouts_->actions()) {
        entry->setChecked(entry->data().toString().toStdString() == current.id());
    }
    keyboard_->update();
}

}  // namespace typing::ui
