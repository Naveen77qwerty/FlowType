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

    widget.setAccessibilityPreferences(false, false);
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

void testEnterAndTabAreTypedOnlyWhenExpected() {
    LiveTypingWidget widget;
    widget.setPrompt(QStringLiteral("a\nb\tc"));
    widget.show();
    widget.setFocus();

    // Enter and Tab are ignored while a letter is expected.
    sendKey(&widget, Qt::Key_Return, QStringLiteral("\r"));
    assert(widget.attempt()->typedLength() == 0);

    sendKey(&widget, Qt::Key_A, QStringLiteral("a"));
    assert(widget.currentExpected() == U'\n');
    sendKey(&widget, Qt::Key_Return, QStringLiteral("\r"));
    assert(widget.attempt()->typedLength() == 2);
    assert(widget.attempt()->correctCharacters() == 2);

    sendKey(&widget, Qt::Key_B, QStringLiteral("b"));
    assert(widget.currentExpected() == U'\t');
    sendKey(&widget, Qt::Key_Tab, QStringLiteral("\t"));
    assert(widget.attempt()->typedLength() == 4);
    assert(widget.attempt()->incorrectCharacters() == 0);

    // The passage shows visible symbols for Enter and Tab but scores the real characters.
    auto *rendered = widget.findChild<QTextEdit *>();
    assert(rendered->toPlainText() == QString::fromUtf8("a\u23CEb\u21E5c"));
    assert(widget.attempt()->promptUtf8() == "a\nb\tc");
}

void testFinishNowScoresPartialAttempt() {
    LiveTypingWidget widget;
    widget.setPrompt(QStringLiteral("cat dog"));
    int completed = 0;
    QObject::connect(&widget, &LiveTypingWidget::attemptCompleted, &widget, [&completed]() { ++completed; });
    sendKey(&widget, Qt::Key_C, QStringLiteral("c"));
    widget.finishNow();
    assert(widget.attempt()->isComplete());
    assert(completed == 1);
    widget.finishNow();  // no second completion
    assert(completed == 1);
}

void testHeldKeysAreNotRepeated() {
    LiveTypingWidget widget;
    widget.setPrompt(QStringLiteral("aaaa b"));
    const auto press = [&widget](Qt::Key key, const QString &text, bool autoRepeat) {
        QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text, autoRepeat);
        QApplication::sendEvent(&widget, &event);
    };
    press(Qt::Key_A, QStringLiteral("a"), false);
    assert(widget.attempt()->typedLength() == 1);
    // Holding the key down makes the system send repeats; none of them counts as typing.
    for (int i = 0; i < 5; ++i) {
        press(Qt::Key_A, QStringLiteral("a"), true);
    }
    assert(widget.attempt()->typedLength() == 1);
    // Releasing and pressing again is a new keystroke.
    press(Qt::Key_A, QStringLiteral("a"), false);
    assert(widget.attempt()->typedLength() == 2);
    // A held Backspace deletes one character, not a run of them.
    press(Qt::Key_Backspace, QString(), false);
    press(Qt::Key_Backspace, QString(), true);
    assert(widget.attempt()->typedLength() == 1);
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testEnterAndTabAreTypedOnlyWhenExpected();
    testFinishNowScoresPartialAttempt();
    testHeldKeysAreNotRepeated();
    testLiveTypingBackspaceNavigationPasteAndIme();
    return 0;
}
