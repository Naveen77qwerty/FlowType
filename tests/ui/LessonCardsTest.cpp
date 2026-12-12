#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"
#include "ui/LessonCards.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QTest>
#include <QTextDocumentFragment>
#include "ui/TypewriterText.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>

#include <cassert>
#include <cmath>

using namespace typing;
using application::Finger;
using application::Hand;
using ui::HandsWidget;
using ui::InstructionCard;
using ui::MascotWidget;
using ui::ResultCard;

namespace {

/// The text a label shows when it has finished typing (these labels hold rich text while they type).
QString shown(const QLabel *label) {
    return label->textFormat() == Qt::RichText ? QTextDocumentFragment::fromHtml(label->text()).toPlainText() : label->text();
}

ui::typewriter::Typewritable *typist(QWidget *widget) { return dynamic_cast<ui::typewriter::Typewritable *>(widget); }

void waitUntilTyped(ui::typewriter::Typewritable *item) {
    QElapsedTimer clock;
    clock.start();
    while (item->typedCount() < item->typedLength() && clock.elapsed() < 4000) {
        QTest::qWait(10);
    }
    assert(item->typedCount() == item->typedLength());
}

void testHandsHighlight() {
    HandsWidget hands;
    hands.resize(480, 160);
    assert(!hands.hasHighlight());
    const QImage plain = hands.grab().toImage();
    hands.setHighlight(Hand::Right, Finger::Index);
    assert(hands.hasHighlight() && hands.highlightedHand() == Hand::Right && hands.highlightedFinger() == Finger::Index);
    assert(hands.accessibleDescription().contains(QStringLiteral("right index")));
    assert(hands.grab().toImage() != plain);  // raised and outlined, not just recoloured
    hands.setHighlight(Hand::Either, Finger::Thumb);  // Space: both thumbs
    assert(hands.accessibleDescription().contains(QStringLiteral("thumb")));
    hands.clearHighlight();
    assert(!hands.hasHighlight());
}

// The home-row letters on the fingers are what the layout in use prints there, not always the US ones.
void testHandsLabelFingersWithTheLayoutInUse() {
    using application::KeyboardLayout;
    struct Guard {
        ~Guard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
    } guard;
    HandsWidget hands;
    hands.resize(480, 160);
    const QImage us = hands.grab().toImage();
    assert(hands.grab().toImage() == us);  // drawing is deterministic
    KeyboardLayout::setCurrent(KeyboardLayout::byId("it"));  // ò on the right pinky's home key
    const QImage italian = hands.grab().toImage();
    assert(italian != us);
    KeyboardLayout::setCurrent(KeyboardLayout::byId("uk"));  // the home row is the same as US
    assert(hands.grab().toImage() == us);
    KeyboardLayout::setCurrent(KeyboardLayout::byId("dvorak"));
    assert(hands.grab().toImage() != us && hands.grab().toImage() != italian);
}

void testInstructionCardModes() {
    InstructionCard card;
    card.resize(700, 420);
    card.show();

    card.showInfo(QStringLiteral("Welcome to your first lesson."), true);
    assert(card.mode() == InstructionCard::Mode::Info);
    assert(shown(card.bodyLabel()) == QStringLiteral("Welcome to your first lesson."));
    assert(card.hands()->isVisible() && !card.hands()->hasHighlight());
    assert(card.findChild<QLabel *>(QStringLiteral("lessonInstructionHeadline"))->isHidden());

    card.showKeyFinding(QStringLiteral("Press J."), QStringLiteral("J"), Hand::Right, Finger::Index,
                        QStringLiteral("right index finger"), false);
    assert(card.mode() == InstructionCard::Mode::KeyFinding);
    assert(card.hands()->isVisible() && card.hands()->highlightedFinger() == Finger::Index);
    auto *headline = card.findChild<QLabel *>(QStringLiteral("lessonInstructionHeadline"));
    auto *lead = card.findChild<QLabel *>(QStringLiteral("lessonInstructionLead"));
    assert(headline->isVisible() && shown(headline) == QStringLiteral("Type the J key"));
    assert(shown(lead) == QStringLiteral("Use your right index finger to:"));
    const QImage before = card.grab().toImage();
    card.setFound(true);
    assert(card.isFound());
    assert(shown(card.findChild<QLabel *>(QStringLiteral("lessonInstructionStatus"))).contains(QStringLiteral("Found it")));
    assert(card.mascot()->mood() == MascotWidget::Mood::Cheering);
    assert(card.grab().toImage() != before);

    card.showKeyFinding(QStringLiteral("Hold Shift."), QStringLiteral("A"), Hand::Left, Finger::Pinky,
                        QStringLiteral("left pinky finger"), true);
    assert(shown(headline).contains(QStringLiteral("Shift")));
    assert(!card.isFound());

    card.showReflection(QStringLiteral("Which keys felt slow?"));
    assert(card.mode() == InstructionCard::Mode::Reflection);
    assert(card.mascot()->mood() == MascotWidget::Mood::Thinking);
    assert(card.hands()->isHidden());
    assert(shown(card.bodyLabel()) == QStringLiteral("Which keys felt slow?"));
}

// Every instruction a lesson screen shows types itself out when the screen appears.
void testInstructionsTypeThemselvesOut() {
    InstructionCard card;
    card.resize(700, 420);
    card.show();

    card.showInfo(QStringLiteral("Welcome to your first lesson. Rest your fingers on the home row."), true);
    auto *body = typist(card.bodyLabel());
    auto *status = typist(card.findChild<QLabel *>(QStringLiteral("lessonInstructionStatus")));
    assert(body != nullptr && status != nullptr);
    assert(body->typedCount() == 0 && status->typedCount() == 0);  // the card starts empty ...
    QTest::qWait(30);
    assert(body->typedCount() > 0 && body->typedCount() < body->typedLength());  // ... and types
    waitUntilTyped(body);
    waitUntilTyped(status);

    card.showKeyFinding(QStringLiteral("Press J with your right index finger."), QStringLiteral("J"), Hand::Right,
                        Finger::Index, QStringLiteral("right index finger"), false);
    auto *headline = typist(card.findChild<QLabel *>(QStringLiteral("lessonInstructionHeadline")));
    auto *lead = typist(card.findChild<QLabel *>(QStringLiteral("lessonInstructionLead")));
    assert(headline != nullptr && lead != nullptr);
    assert(body->typedCount() == 0 && headline->typedCount() == 0 && lead->typedCount() == 0);  // a new screen types again
    waitUntilTyped(body);
    waitUntilTyped(headline);
    waitUntilTyped(lead);

    card.setFound(true);  // "Found it!" is typed out as well
    assert(status->typedCount() == 0);
    waitUntilTyped(status);

    card.showReflection(QStringLiteral("Which keys felt slow?"));
    assert(body->typedCount() == 0);
    waitUntilTyped(body);

    ui::FreeResponsePanel panel;
    panel.resize(600, 400);
    panel.show();
    panel.setPrompt(QStringLiteral("Describe a time you led a team."));
    auto *prompt = typist(panel.promptLabel());
    assert(prompt != nullptr && prompt->typedCount() == 0);
    waitUntilTyped(prompt);
}

void testResultCard() {
    ResultCard card;
    card.resize(600, 420);
    card.show();
    card.setResult(QStringLiteral("Screen complete!"), 3, 41.5, 98.0, 1, QStringLiteral("Excellent!"), true);
    assert(card.stars() == 3 && card.passed());
    assert(card.titleText() == QStringLiteral("Screen complete!"));
    assert(card.findChild<ui::StarsWidget *>()->accessibleName() == QStringLiteral("3 of 3 stars"));
    assert(card.findChildren<QLabel *>().size() >= 4);
    card.setResult(QStringLiteral("Not quite yet"), 0, 10.0, 60.0, 8, QStringLiteral("Try again."), false);
    assert(card.stars() == 0 && !card.passed());
    assert(card.findChild<ui::StarsWidget *>()->accessibleName() == QStringLiteral("0 of 3 stars"));
    assert(!card.grab().isNull());
}

void testFreeResponsePanelProgress() {
    ui::FreeResponsePanel panel;
    panel.resize(600, 400);
    panel.setPrompt(QStringLiteral("Describe a time you led a team."));
    assert(shown(panel.promptLabel()).contains(QStringLiteral("led a team")));
    panel.setProgress(0, 120);
    assert(panel.bar()->value() == 0);
    panel.setProgress(60, 120);
    assert(panel.bar()->value() == 50);
    panel.setProgress(500, 120);
    assert(panel.bar()->value() == 100);  // never overshoots
    assert(panel.edit()->objectName() == QStringLiteral("lessonFreeResponseEdit"));
}

// Falling letters line up with the keys they are typed on.
void testLaneCentersFollowTheKeyboard() {
    // The grave and backslash caps are real keys the falling-letter lanes can line up with.
    assert(ui::KeyboardWidget::laneCenter(U'`') > 0.0 && ui::KeyboardWidget::laneCenter(U'~') > 0.0);
    assert(ui::KeyboardWidget::laneCenter(U'\\') > 0.0 && ui::KeyboardWidget::laneCenter(U'|') > 0.0);
    const double f = ui::KeyboardWidget::laneCenter(U'f');
    const double j = ui::KeyboardWidget::laneCenter(U'j');
    const double a = ui::KeyboardWidget::laneCenter(U'a');
    const double p = ui::KeyboardWidget::laneCenter(U'p');
    assert(a > 0 && f > a && j > f && p > j && p < 1.0);
    assert(ui::KeyboardWidget::laneCenter(U'J') == j);  // a capital falls in its key's lane
    assert(ui::KeyboardWidget::laneCenter(U'?') == ui::KeyboardWidget::laneCenter(U'/'));
    const double space = ui::KeyboardWidget::laneCenter(U' ');
    assert(space > 0.3 && space < 0.7);  // the spacebar is mid-board
    assert(std::abs(space - 0.5) < 1e-9);  // the bottom row has no Menu key, so the spacebar is exactly centred
    assert(ui::KeyboardWidget::laneCenter(U'é') < 0);  // not on the board
    // F and J sit symmetrically about the middle of a real keyboard's home row.
    assert(f < 0.5 && j > 0.5);
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testHandsHighlight();
    testHandsLabelFingersWithTheLayoutInUse();
    testInstructionCardModes();
    testInstructionsTypeThemselvesOut();
    testResultCard();
    testFreeResponsePanelProgress();
    testLaneCentersFollowTheKeyboard();
    return 0;
}
