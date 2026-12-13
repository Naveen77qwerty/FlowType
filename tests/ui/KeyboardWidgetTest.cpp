#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"

#include <QApplication>
#include <QImage>

#include <cassert>

using typing::application::KeyboardLayout;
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

/// Puts the US layout back whatever a test does, so a failing assert in one test cannot leak a layout into the next.
struct LayoutGuard {
    ~LayoutGuard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
};

// Every layout draws, at the same size, and a target or flash on its own keys changes the picture.
void testEveryLayoutDrawsAtTheSameSize() {
    LayoutGuard guard;
    const QSize size(760, KeyboardWidget().heightForWidth(760));
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        KeyboardLayout::setCurrent(*layout);
        KeyboardWidget keyboard;
        keyboard.resize(size);
        const QImage plain = keyboard.grab().toImage();
        assert(plain.size() == size);
        keyboard.setTarget(layout->keys()[20].base);  // some key that every layout has
        assert(keyboard.grab().toImage() != plain);
    }
}

// Falling letters line up with the keys of the layout in use: a glyph falls in the lane of the position that types it.
void testLaneCentersFollowTheLayout() {
    LayoutGuard guard;
    const double usY = KeyboardWidget::laneCenter(U'y');
    const double usF = KeyboardWidget::laneCenter(U'f');
    const double usSemicolon = KeyboardWidget::laneCenter(U';');
    KeyboardLayout::setCurrent(KeyboardLayout::byId("de"));
    assert(KeyboardWidget::laneCenter(U'z') == usY);  // QWERTZ: Z sits where US has Y, and Y where US has Z
    assert(KeyboardWidget::laneCenter(U'y') != usY);
    KeyboardLayout::setCurrent(KeyboardLayout::byId("dvorak"));
    assert(KeyboardWidget::laneCenter(U'f') != usF);
    assert(KeyboardWidget::laneCenter(U'u') == usF);  // Dvorak U is on the F position
    assert(KeyboardWidget::laneCenter(U'ñ') < 0);     // not on this board
    KeyboardLayout::setCurrent(KeyboardLayout::byId("es"));
    assert(KeyboardWidget::laneCenter(U'ñ') == usSemicolon);  // Ñ takes the right-pinky home slot
    // Every lane stays on the board, on every layout.
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        KeyboardLayout::setCurrent(*layout);
        for (const auto &key : layout->keys()) {
            const double lane = KeyboardWidget::laneCenter(key.base);
            assert(lane > 0.0 && lane < 1.0);
        }
    }
}

}  // namespace

/// Every letter key of every layout is labelled with the capital of its letter, whatever script or accent: Qt's own
/// upper-casing is the reference. (ß, which Qt upper-cases to SS, and the Turkish i and ı, which have their own capitals,
/// are checked by hand.)
void testLetterKeysAreLabelledWithCapitals() {
    for (const KeyboardLayout *layout : KeyboardLayout::all()) {
        for (const auto &key : layout->keys()) {
            const QChar base(static_cast<char16_t>(key.base));
            if (key.base > 0xFFFF || !base.isLetter() || key.base == 0xDF) {
                continue;
            }
            const char32_t upper = QChar::toUpper(key.base);
            const QString expected = key.base == U'i' && layout->id().rfind("tr", 0) == 0
                                         ? QString(QChar(0x130))
                                         : (key.base == 0x131 ? QStringLiteral("I") : QString::fromUcs4(&upper, 1));
            if (QString::fromStdString(key.label) != expected) {
                qWarning("%s: key %s is labelled %s, expected %s", layout->id().c_str(), key.id.c_str(), key.label.c_str(),
                         expected.toUtf8().constData());
            }
            assert(QString::fromStdString(key.label) == expected);
        }
    }
    assert(KeyboardLayout::byId("cs").findById("semicolon")->label == "Ů");
    assert(KeyboardLayout::byId("de").findById("minus")->label == "ß");
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testResizeNeverChangesVisibility();
    testTargetAndFlashRender();
    testTargetKeyIsDrawnDifferently();
    testSmallestSizeIsReadable();
    testEveryLayoutDrawsAtTheSameSize();
    testLaneCentersFollowTheLayout();
    testLetterKeysAreLabelledWithCapitals();
    return 0;
}
