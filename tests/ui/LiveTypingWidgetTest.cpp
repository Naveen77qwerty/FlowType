#include "ui/LiveTypingWidget.h"

#include <QApplication>
#include <QLabel>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QTextEdit>
#include <QTest>

#include <cassert>

using typing::domain::CharacterStatus;
using typing::ui::LiveTypingWidget;

namespace {

void sendKey(QWidget *target, Qt::Key key, const QString &text = {}, Qt::KeyboardModifiers mods = Qt::NoModifier) {
    QKeyEvent event(QEvent::KeyPress, key, mods, text);
    QApplication::sendEvent(target, &event);
}

void testLiveTypingBackspaceNavigationPasteAndIme() {
    LiveTypingWidget widget;
    widget.setPrompt(QStringLiteral("cat"));
    widget.show();
    widget.setFocus();

    int completedCount = 0;
    QObject::connect(&widget, &LiveTypingWidget::attemptCompleted, &widget, [&completedCount]() {
        ++completedCount;
    });

    assert(widget.attempt().has_value());
    assert(widget.attempt()->typedLength() == 0);

    // 1. Immediate character feedback without waiting for Enter.
    sendKey(&widget, Qt::Key_C, QStringLiteral("c"));
    assert(widget.attempt()->typedUtf8() == "c");
    assert(widget.attempt()->correctCharacters() == 1);
    assert(widget.attempt()->statuses()[0] == CharacterStatus::Correct);
    assert(widget.attempt()->statuses()[1] == CharacterStatus::Current);

    // 2. Wrong character updates immediately.
    sendKey(&widget, Qt::Key_X, QStringLiteral("x"));
    assert(widget.attempt()->typedUtf8() == "cx");
    assert(widget.attempt()->incorrectCharacters() == 1);
    assert(widget.attempt()->errorEvents() == 1);
    assert(widget.attempt()->statuses()[1] == CharacterStatus::Incorrect);
    assert(widget.lastNotice().contains(QStringLiteral("Incorrect"), Qt::CaseInsensitive));
    assert(widget.lastNotice().contains(QStringLiteral("expected"), Qt::CaseInsensitive));
    auto *renderedPrompt = widget.findChild<QTextEdit *>();
    assert(renderedPrompt != nullptr);
    QTextCursor wrongCharacter(renderedPrompt->document());
    wrongCharacter.setPosition(1);
    wrongCharacter.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    assert(wrongCharacter.charFormat().fontStrikeOut());

    widget.setAccessibilityPreferences(false, false, true);
    assert(!widget.findChild<QLabel *>(QStringLiteral("typingStatusLegend"))->isVisible());
    assert(widget.lastNotice().contains(QStringLiteral("Incorrect"), Qt::CaseInsensitive));

    // 3. Navigation keys and Enter do not corrupt the attempt.
    sendKey(&widget, Qt::Key_Left);
    sendKey(&widget, Qt::Key_Home);
    sendKey(&widget, Qt::Key_Return, QStringLiteral("\r"));
    sendKey(&widget, Qt::Key_Escape);
    assert(widget.attempt()->typedUtf8() == "cx");

    // 4. Paste is blocked and does not corrupt the attempt.
    sendKey(&widget, Qt::Key_V, QStringLiteral("v"), Qt::ControlModifier);
    assert(widget.attempt()->typedUtf8() == "cx");
    assert(widget.lastNotice().contains(QStringLiteral("Paste"), Qt::CaseInsensitive));

    // 5. Backspace corrects while retaining errorEvents.
    sendKey(&widget, Qt::Key_Backspace);
    assert(widget.attempt()->typedUtf8() == "c");
    assert(widget.attempt()->incorrectCharacters() == 0);
    assert(widget.attempt()->errorEvents() == 1);

    // 6. IME preedit does not mutate attempt; IME commit does.
    QInputMethodEvent preeditOnly(QStringLiteral("a"), {});
    QApplication::sendEvent(&widget, &preeditOnly);
    assert(widget.attempt()->typedUtf8() == "c");

    QInputMethodEvent commitA;
    commitA.setCommitString(QStringLiteral("a"));
    QApplication::sendEvent(&widget, &commitA);
    assert(widget.attempt()->typedUtf8() == "ca");
    assert(!widget.attempt()->isComplete());

    // 7. Final character completes the attempt and emits attemptCompleted once.
    sendKey(&widget, Qt::Key_T, QStringLiteral("t"));
    assert(widget.attempt()->isComplete());
    assert(widget.attempt()->correctCharacters() == 3);
    assert(completedCount == 1);
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testLiveTypingBackspaceNavigationPasteAndIme();
    return 0;
}
