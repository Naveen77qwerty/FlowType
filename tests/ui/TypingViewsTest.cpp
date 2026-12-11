#include "domain/ScoreCalculator.h"
#include "ui/LiveTypingWidget.h"
#include "ui/TypingViews.h"

#include <QApplication>
#include <QImage>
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

// The drill strip: a "Start Typing!" tooltip before the first key, then the strip slides so the box to type stays first.
void testDrillStripSlidesAndShowsTheTooltipOnlyAtTheStart() {
    const auto render = [](int cursor, const QString &text) {
        TypingCanvas canvas;
        canvas.setAnimationsEnabled(false);
        canvas.setMode(TypingPresentation::Tiles);
        canvas.resize(700, 330);
        std::vector<CharacterStatus> statuses(static_cast<std::size_t>(text.size()), CharacterStatus::Pending);
        for (int i = 0; i < cursor; ++i) {
            statuses[static_cast<std::size_t>(i)] = CharacterStatus::Correct;
        }
        if (cursor < text.size()) {
            statuses[static_cast<std::size_t>(cursor)] = CharacterStatus::Current;
        }
        canvas.setState(text, statuses, true, false, true);
        return canvas.grab().toImage();
    };
    const QString text = QStringLiteral(" j j j j j j j j j j j j");  // longer than eight boxes: it has to slide
    const QImage start = render(0, text);
    const QImage later = render(5, text);
    assert(!start.isNull() && start != later);
    // The tooltip sits above the first box: that band is not one flat colour at the start, and is once typing has begun.
    const auto bandIsFlat = [](const QImage &image) {
        const QRgb first = image.pixel(30, 100);
        for (int y = 100; y < 148; ++y) {
            for (int x = 30; x < 200; ++x) {
                if (image.pixel(x, y) != first) {
                    return false;
                }
            }
        }
        return true;
    };
    assert(!bandIsFlat(start) && bandIsFlat(later));
    // Several lines, each ending at its Enter, draw without trouble at every cursor position.
    const QString lines = QStringLiteral("ab cd\nef gh\nij kl\n");
    for (int cursor = 0; cursor <= lines.size(); ++cursor) {
        assert(!render(cursor, lines).isNull());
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
    testDrillStripSlidesAndShowsTheTooltipOnlyAtTheStart();
    testTilesWrapWhenNarrow();
    testScoringIsIdenticalAcrossPresentations();
    testPresentationSwitchShowsTheRightView();
    return 0;
}
