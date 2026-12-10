#include "domain/ScoreCalculator.h"
#include "ui/LiveTypingWidget.h"
#include "ui/TypingViews.h"

#include <QApplication>
#include <QKeyEvent>
#include <QTest>

#include <cassert>

using typing::domain::CharacterStatus;
using typing::domain::TypingPresentation;
using typing::ui::LiveTypingWidget;
using typing::ui::TypingCanvas;

namespace {

void type(QWidget *target, const QString &text) {
    for (const QChar c : text) {
        QKeyEvent event(QEvent::KeyPress, 0, Qt::NoModifier, QString(c));
        QApplication::sendEvent(target, &event);
    }
}

void testCanvasTracksCursorFromStatuses() {
    TypingCanvas canvas;
    canvas.setMode(TypingPresentation::FallingLetters);
    canvas.setState(QStringLiteral("abc"),
                    {CharacterStatus::Correct, CharacterStatus::Current, CharacterStatus::Pending}, true, false, false);
    assert(canvas.length() == 3);
    assert(canvas.cursorIndex() == 1);
    canvas.setState(QStringLiteral("abc"),
                    {CharacterStatus::Correct, CharacterStatus::Correct, CharacterStatus::Incorrect}, true, false, false);
    assert(canvas.cursorIndex() == 3);  // finished: no Current status left
    canvas.setState(QString(), {}, true, false, false);
    assert(canvas.length() == 0);
}

void testCanvasPaintsEveryModeWithoutCrashing() {
    for (const auto mode : {TypingPresentation::Tiles, TypingPresentation::FallingLetters,
                            TypingPresentation::FallingWords, TypingPresentation::Text}) {
        TypingCanvas canvas;
        canvas.setAnimationsEnabled(false);
        canvas.setMode(mode);
        canvas.resize(500, 260);
        canvas.setState(QStringLiteral("ab c\nd\te"),
                        {CharacterStatus::Correct, CharacterStatus::Incorrect, CharacterStatus::Correct,
                         CharacterStatus::Current, CharacterStatus::Pending, CharacterStatus::Pending,
                         CharacterStatus::Pending, CharacterStatus::Pending},
                        true, false, true);
        assert(!canvas.grab().isNull());
        assert(canvas.minimumSizeHint().height() > 0);
    }
}

void testTilesWrapWhenNarrow() {
    TypingCanvas canvas;
    canvas.setMode(TypingPresentation::Tiles);
    canvas.resize(120, 220);  // fits about one tile per row
    canvas.setState(QStringLiteral("abcdefghijkl"), std::vector<CharacterStatus>(12, CharacterStatus::Pending), true, false, false);
    assert(!canvas.grab().isNull());
}

// The presentation must never change what is typed, judged or scored.
void testScoringIsIdenticalAcrossPresentations() {
    double accuracy[4] = {};
    std::size_t correct[4] = {};
    int i = 0;
    for (const auto mode : {TypingPresentation::Text, TypingPresentation::Tiles,
                            TypingPresentation::FallingLetters, TypingPresentation::FallingWords}) {
        LiveTypingWidget widget;
        widget.setAnimationsEnabled(false);
        widget.setPresentation(mode);
        widget.setPrompt(QStringLiteral("just fur"));
        widget.show();
        widget.setFocus();
        type(&widget, QStringLiteral("just fxr"));
        assert(widget.attempt().has_value() && widget.attempt()->isComplete());
        accuracy[i] = typing::domain::ScoreCalculator::evaluate(*widget.attempt()).accuracy;
        correct[i] = widget.attempt()->correctCharacters();
        assert(widget.presentation() == mode);
        ++i;
    }
    for (int j = 1; j < 4; ++j) {
        assert(accuracy[j] == accuracy[0]);
        assert(correct[j] == correct[0]);
    }
    assert(correct[0] == 7);
}

void testPresentationSwitchShowsTheRightView() {
    LiveTypingWidget widget;
    widget.setPrompt(QStringLiteral("jf"));
    widget.show();
    auto *canvas = widget.findChild<TypingCanvas *>(QStringLiteral("typingCanvas"));
    assert(canvas != nullptr);
    assert(!canvas->isVisible());
    widget.setPresentation(TypingPresentation::Tiles);
    assert(canvas->isVisible());
    widget.setPresentation(TypingPresentation::Text);
    assert(!canvas->isVisible());
    // Enter and Tab still work as typed characters in a non-text presentation.
    widget.setPresentation(TypingPresentation::FallingWords);
    widget.setPrompt(QStringLiteral("a\nb"));
    widget.setFocus();
    type(&widget, QStringLiteral("a"));
    QKeyEvent enter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, QStringLiteral("\r"));
    QApplication::sendEvent(&widget, &enter);
    assert(widget.attempt()->correctCharacters() == 2);
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testCanvasTracksCursorFromStatuses();
    testCanvasPaintsEveryModeWithoutCrashing();
    testTilesWrapWhenNarrow();
    testScoringIsIdenticalAcrossPresentations();
    testPresentationSwitchShowsTheRightView();
    return 0;
}
