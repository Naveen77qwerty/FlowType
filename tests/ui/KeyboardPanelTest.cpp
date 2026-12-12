#include "application/KeyboardLayout.h"
#include "ui/KeyboardPanel.h"
#include "ui/KeyboardWidget.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>

#include <cassert>

using typing::application::KeyboardLayout;
using typing::ui::KeyboardPanel;

namespace {

struct LayoutGuard {
    ~LayoutGuard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
};

void testPanelNamesTheLayoutAndLinksToSettings() {
    LayoutGuard guard;
    KeyboardPanel panel;
    panel.resize(760, panel.heightForWidth(760));
    panel.show();
    auto *name = panel.findChild<QLabel *>(QStringLiteral("keyboardLayoutName"));
    auto *link = panel.findChild<QPushButton *>(QStringLiteral("keyboardSettingsLink"));
    assert(name != nullptr && link != nullptr && panel.keyboard() != nullptr);
    assert(name->text() == QStringLiteral("Keyboard: United States Standard"));
    assert(!link->accessibleName().isEmpty());
    assert(link->focusPolicy() == Qt::TabFocus);  // reachable with Tab, but a click does not pull focus out of the typing area

    QSignalSpy asked(&panel, &KeyboardPanel::settingsRequested);
    link->click();
    assert(asked.count() == 1);

    // The name follows the layout when told it changed.
    KeyboardLayout::setCurrent(KeyboardLayout::byId("es"));
    assert(name->text() == QStringLiteral("Keyboard: United States Standard"));  // not until refreshLayout
    panel.refreshLayout();
    assert(name->text() == QStringLiteral("Keyboard: Español (ISO)"));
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
    testPanelNamesTheLayoutAndLinksToSettings();
    testPanelHeightFollowsWidth();
    return 0;
}
