#include "ui/KeyboardWidget.h"

#include <QApplication>
#include <QImage>

#include <cassert>

using typing::ui::KeyboardWidget;

namespace {

// The owning view decides visibility; the keyboard must never hide or show itself on resize.
void testResizeNeverChangesVisibility() {
    KeyboardWidget keyboard;
    keyboard.show();
    for (const int height : {400, 120, 60, 500}) {
        keyboard.resize(640, height);
        assert(keyboard.isVisible());
    }
    keyboard.hide();
    keyboard.resize(640, 500);
    assert(!keyboard.isVisible());
}

void testTargetAndFlashRender() {
    KeyboardWidget keyboard;
    keyboard.resize(640, 170);
    keyboard.setLessonKeys({"j", "f", "space", "tab", "enter"});
    for (const char32_t target : {U'j', U' ', U'\t', U'\n', U'J', U'!', U'?'}) {
        keyboard.setTarget(target);
        assert(!keyboard.grab().isNull());
    }
    keyboard.flashWrong(U'x');
    keyboard.flashPressed(U'j');
    keyboard.setHighContrast(true);
    keyboard.setGuideVisible(false);
    assert(!keyboard.grab().isNull());
}

void testTargetKeyIsDrawnDifferently() {
    KeyboardWidget keyboard;
    keyboard.resize(640, 170);
    keyboard.setTarget(0);
    const QImage plain = keyboard.grab().toImage();
    keyboard.setTarget(U'j');
    const QImage targeted = keyboard.grab().toImage();
    assert(plain != targeted);
}

void testSmallestSizeIsReadable() {
    KeyboardWidget keyboard;
    assert(keyboard.minimumSizeHint().height() >= 100 || keyboard.minimumHeight() >= 100);
    assert(keyboard.sizeHint().width() > 0 && keyboard.sizeHint().height() > 0);
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testResizeNeverChangesVisibility();
    testTargetAndFlashRender();
    testTargetKeyIsDrawnDifferently();
    testSmallestSizeIsReadable();
    return 0;
}
