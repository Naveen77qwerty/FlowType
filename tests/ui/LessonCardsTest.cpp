#include "ui/KeyboardWidget.h"
#include "ui/LessonCards.h"

#include <QApplication>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>

#include <cassert>

using namespace typing;
using application::Finger;
using application::Hand;
using ui::HandsWidget;
using ui::InstructionCard;
using ui::MascotWidget;
using ui::ResultCard;

namespace {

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

void testInstructionCardModes() {
    InstructionCard card;
    card.resize(700, 420);
    card.show();

    card.showInfo(QStringLiteral("Welcome to your first lesson."), true);
    assert(card.mode() == InstructionCard::Mode::Info);
    assert(card.bodyLabel()->text() == QStringLiteral("Welcome to your first lesson."));
    assert(card.hands()->isVisible() && !card.hands()->hasHighlight());
    assert(card.findChild<QLabel *>(QStringLiteral("lessonInstructionHeadline"))->isHidden());

    card.showKeyFinding(QStringLiteral("Press J."), QStringLiteral("J"), Hand::Right, Finger::Index,
                        QStringLiteral("right index finger"), false);
    assert(card.mode() == InstructionCard::Mode::KeyFinding);
    assert(card.hands()->isVisible() && card.hands()->highlightedFinger() == Finger::Index);
    auto *headline = card.findChild<QLabel *>(QStringLiteral("lessonInstructionHeadline"));
    auto *lead = card.findChild<QLabel *>(QStringLiteral("lessonInstructionLead"));
    assert(headline->isVisible() && headline->text() == QStringLiteral("Type the J key"));
    assert(lead->text() == QStringLiteral("Use your right index finger to:"));
    const QImage before = card.grab().toImage();
    card.setFound(true);
    assert(card.isFound());
    assert(card.findChild<QLabel *>(QStringLiteral("lessonInstructionStatus"))->text().contains(QStringLiteral("Found it")));
    assert(card.mascot()->mood() == MascotWidget::Mood::Cheering);
    assert(card.grab().toImage() != before);

    card.showKeyFinding(QStringLiteral("Hold Shift."), QStringLiteral("A"), Hand::Left, Finger::Pinky,
                        QStringLiteral("left pinky finger"), true);
    assert(headline->text().contains(QStringLiteral("Shift")));
    assert(!card.isFound());

    card.showReflection(QStringLiteral("Which keys felt slow?"));
    assert(card.mode() == InstructionCard::Mode::Reflection);
    assert(card.mascot()->mood() == MascotWidget::Mood::Thinking);
    assert(card.hands()->isHidden());
    assert(card.bodyLabel()->text() == QStringLiteral("Which keys felt slow?"));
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
    assert(panel.promptLabel()->text().contains(QStringLiteral("led a team")));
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
    const double f = ui::KeyboardWidget::laneCenter(U'f');
    const double j = ui::KeyboardWidget::laneCenter(U'j');
    const double a = ui::KeyboardWidget::laneCenter(U'a');
    const double p = ui::KeyboardWidget::laneCenter(U'p');
    assert(a > 0 && f > a && j > f && p > j && p < 1.0);
    assert(ui::KeyboardWidget::laneCenter(U'J') == j);  // a capital falls in its key's lane
    assert(ui::KeyboardWidget::laneCenter(U'?') == ui::KeyboardWidget::laneCenter(U'/'));
    const double space = ui::KeyboardWidget::laneCenter(U' ');
    assert(space > 0.3 && space < 0.7);  // the spacebar is mid-board
    assert(ui::KeyboardWidget::laneCenter(U'é') < 0);  // not on the board
    // F and J sit symmetrically about the middle of a real keyboard's home row.
    assert(f < 0.5 && j > 0.5);
}

}  // namespace

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    testHandsHighlight();
    testInstructionCardModes();
    testResultCard();
    testFreeResponsePanelProgress();
    testLaneCentersFollowTheKeyboard();
    return 0;
}
