#include "application/KeyboardLayout.h"
#include "ui/KeyboardPanel.h"
#include "ui/KeyboardWidget.h"

#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>

#include <cassert>
#include <string>
#include <vector>

using typing::application::KeyboardLayout;
using typing::ui::KeyboardPanel;

namespace {

struct LayoutGuard {
    ~LayoutGuard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
};

QAction *entryFor(KeyboardPanel &panel, const char *layoutId) {
    for (QAction *entry : panel.findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"))->actions()) {
        if (entry->data().toString() == QLatin1String(layoutId)) {
            return entry;
        }
    }
    return nullptr;
}

void testPanelNamesTheLayoutAndOffersQuickSettings() {
    LayoutGuard guard;
    KeyboardPanel panel;
    panel.resize(760, panel.heightForWidth(760));
    panel.show();
    auto *name = panel.findChild<QLabel *>(QStringLiteral("keyboardLayoutName"));
    auto *quick = panel.findChild<QPushButton *>(QStringLiteral("keyboardQuickSettings"));
    auto *menu = panel.findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"));
    assert(name != nullptr && quick != nullptr && menu != nullptr && panel.keyboard() != nullptr);
    assert(name->text() == QStringLiteral("Keyboard: United States Standard"));
    assert(!quick->accessibleName().isEmpty());
    assert(quick->focusPolicy() == Qt::TabFocus);  // reachable with Tab, but a click does not pull focus out of the typing area

    // The menu lists exactly the layouts the app offers, with the one in use checked, then the way into all settings.
    std::vector<std::string> listed;
    for (QAction *entry : menu->actions()) {
        if (entry->isCheckable()) {
            listed.push_back(entry->data().toString().toStdString());
            assert(entry->isChecked() == (entry->data().toString() == QStringLiteral("us")));
        }
    }
    std::vector<std::string> offered;
    for (const KeyboardLayout *layout : KeyboardLayout::offered()) {
        offered.push_back(layout->id());
    }
    assert(listed == offered && listed.size() == 24);
    assert(entryFor(panel, "dvorak") == nullptr);  // lessons not ready: not offered

    // Clicking the button opens the menu without leaving the page.
    assert(!menu->isVisible());
    quick->click();
    assert(menu->isVisible());
    menu->hide();

    // Choosing a layout announces the choice (the owner applies it); "All settings..." asks for the settings page.
    QSignalSpy chosen(&panel, &KeyboardPanel::layoutChosen);
    QSignalSpy asked(&panel, &KeyboardPanel::settingsRequested);
    entryFor(panel, "es")->trigger();
    assert(chosen.count() == 1 && chosen.at(0).at(0).toString() == QStringLiteral("es") && asked.count() == 0);
    panel.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    assert(asked.count() == 1 && chosen.count() == 1);

    // The name and the checked entry follow the layout when told it changed.
    KeyboardLayout::setCurrent(KeyboardLayout::byId("es"));
    assert(name->text() == QStringLiteral("Keyboard: United States Standard"));  // not until refreshLayout
    panel.refreshLayout();
    assert(name->text() == QStringLiteral("Keyboard: Español (ISO)"));
    assert(entryFor(panel, "es")->isChecked() && !entryFor(panel, "us")->isChecked());
}

/// The keyboard keeps its shape inside the panel: the panel is the keyboard plus one line, at any width.
void testPanelHeightFollowsWidth() {
    KeyboardPanel panel;
    assert(panel.hasHeightForWidth());
    for (const int width : {450, 760, 1200}) {
        const int keyboard = panel.keyboard()->heightForWidth(width);
        const int total = panel.heightForWidth(width);
        assert(total > keyboard && total < keyboard + 80);
    }
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testPanelNamesTheLayoutAndOffersQuickSettings();
    testPanelHeightFollowsWidth();
    return 0;
}
