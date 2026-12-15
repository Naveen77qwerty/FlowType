#include "application/KeyboardLayout.h"
#include "ui/KeyboardPanel.h"
#include "ui/KeyboardWidget.h"
#include "ui/Theme.h"

#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QVBoxLayout>

#include <cassert>
#include <cstdio>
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
    panel.resize(panel.sizeHint());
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
    assert(listed == offered && listed.size() == 30);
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

/// The keyboard is one size wherever it is shown: it is not stretched to fill a wide column or squeezed into a narrow one.
void testKeyboardIsTheSameSizeInAnyContainer() {
    namespace metrics = typing::ui::theme::metrics;
    QSize seen;
    for (const int containerWidth : {900, 1200, 1800}) {
        QWidget host;
        auto *layout = new QVBoxLayout(&host);
        auto *panel = new KeyboardPanel(&host);
        layout->addWidget(panel, 0, Qt::AlignHCenter);
        host.resize(containerWidth, 700);
        host.show();
        QApplication::processEvents();
        const QSize size = panel->keyboard()->size();
        assert(size.width() == metrics::keyboardWidth);
        assert(size.height() == panel->keyboard()->heightForWidth(metrics::keyboardWidth));
        // The panel holds the keyboard and never stretches with its container, whatever room it is given.
        assert(panel->width() >= metrics::keyboardWidth && panel->width() < containerWidth);
        assert(seen.isEmpty() || seen == size);
        seen = size;
    }
}

/// At a large text size the layout name and the quick-settings button need more room than the keyboard itself. The
/// panel makes room for them rather than squeezing the name, which would cut it off; the keyboard keeps its one size.
void testThePanelMakesRoomForItsHeaderAtALargeTextSize() {
    namespace metrics = typing::ui::theme::metrics;
    QWidget host;
    auto *layout = new QVBoxLayout(&host);
    auto *panel = new KeyboardPanel(&host);
    layout->addWidget(panel, 0, Qt::AlignHCenter);

    QFont large = QApplication::font();
    large.setPointSizeF(large.pointSizeF() * 2.0);  // as the largest text size does, and a wider font does elsewhere
    for (QWidget *widget : host.findChildren<QWidget *>()) {
        widget->setFont(large);
    }
    host.resize(1800, 900);
    host.show();
    QApplication::processEvents();

    auto *name = panel->findChild<QLabel *>(QStringLiteral("keyboardLayoutName"));
    assert(name != nullptr);
    if (name->width() < name->sizeHint().width()) {
        std::fprintf(stderr, "the layout name is cut off: %dpx of the %dpx it needs, in a panel %dpx wide\n",
                     name->width(), name->sizeHint().width(), panel->width());
    }
    assert(name->width() >= name->sizeHint().width());
    assert(panel->keyboard()->width() == metrics::keyboardWidth);  // and the keyboard keeps its one size
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testPanelNamesTheLayoutAndOffersQuickSettings();
    testKeyboardIsTheSameSizeInAnyContainer();
    testThePanelMakesRoomForItsHeaderAtALargeTextSize();
    return 0;
}
