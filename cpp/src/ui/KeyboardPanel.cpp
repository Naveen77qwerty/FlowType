#include "ui/KeyboardPanel.h"

#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"
#include "ui/TypewriterText.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace typing::ui {

KeyboardPanel::KeyboardPanel(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("keyboardPanel"));
    keyboard_ = new KeyboardWidget(this);

    layoutName_ = new QLabel(this);
    layoutName_->setObjectName(QStringLiteral("keyboardLayoutName"));
    auto *settingsLink = new typewriter::TypewriterButton(QStringLiteral("⚙ Keyboard settings"), this);
    settingsLink->setObjectName(QStringLiteral("keyboardSettingsLink"));
    settingsLink->setAccessibleName(QStringLiteral("Keyboard settings. Opens settings to change the keyboard layout"));
    settingsLink->setFocusPolicy(Qt::TabFocus);  // reachable from the keyboard, but a click does not steal typing focus

    auto *header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->addWidget(layoutName_, 1);
    header->addWidget(settingsLink);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addLayout(header);
    layout->addWidget(keyboard_);

    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);  // the keyboard's height follows its width, so the panel's does too
    setSizePolicy(policy);

    connect(settingsLink, &QPushButton::clicked, this, &KeyboardPanel::settingsRequested);
    refreshLayout();
}

void KeyboardPanel::refreshLayout() {
    layoutName_->setText(QStringLiteral("Keyboard: %1").arg(QString::fromStdString(application::KeyboardLayout::current().name())));
    keyboard_->update();
}

}  // namespace typing::ui
