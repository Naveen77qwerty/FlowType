#include "application/KeyboardLayout.h"
#include "ui/KeyboardWidget.h"
#include "ui/FingerColors.h"
#include "ui/LessonCards.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QElapsedTimer>
#include <QTest>
#include <QTextDocumentFragment>
#include "ui/TypewriterText.h"
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>

#include <cassert>
#include <cmath>
#include <cstdio>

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
    while (item->typedCount() < item->typedLength() && clock.elapsed() < 30000) {
        QTest::qWait(10);
    }
    assert(item->typedCount() == item->typedLength());
}

/// Whether `item` was seen with some of its text typed but not all of it. A machine running several checks at once can
/// run many of the animation's steps between two looks, so this looks as often as it can instead of waiting a set time.
bool sawPartlyTyped(ui::typewriter::Typewritable *item) {
    QElapsedTimer clock;
    clock.start();
    while (item->typedCount() < item->typedLength() && clock.elapsed() < 30000) {
        if (item->typedCount() > 0) {
            return true;
        }
        QTest::qWait(1);
    }
    return false;
}

void testHandsHighlight() {
    HandsWidget hands;
    hands.resize(900, 300);  // big enough that the letters on the fingertips are unmistakable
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

/// Whether this machine can draw the small bold text the fingertips use. A machine with no usable font (some headless
/// setups, and CI images) draws nothing at that size, so two layouts' hands come out as the same picture however
/// different their letters are.
bool canDrawFingertipText() {
    QImage probe(60, 24, QImage::Format_ARGB32);
    probe.fill(Qt::white);
    QPainter painter(&probe);
    QFont small = QApplication::font();
    small.setPixelSize(10);
    small.setBold(true);
    painter.setFont(small);
    painter.setPen(Qt::black);
    painter.drawText(probe.rect(), Qt::AlignCenter, QStringLiteral("\u00D2;"));
    painter.end();
    for (int y = 0; y < probe.height(); ++y) {
        for (int x = 0; x < probe.width(); ++x) {
            if (probe.pixelColor(x, y) != QColor(Qt::white)) {
                return true;
            }
        }
    }
    return false;
}

/// Says why two layouts drew the same hands: whether the layout in use changed at all, what its letters are, and
/// whether any pixel was painted in the colour the letters are drawn in.
void reportWhyTheHandsMatch(const QImage &hands) {
    using application::KeyboardLayout;
    const auto tokens = ui::theme::fromPalette(QApplication::palette());
    const application::KeyInfo *pinky = KeyboardLayout::current().findById("semicolon");
    std::fprintf(stderr, "the layout in use is '%s', whose right pinky prints '%s'\n",
                 KeyboardLayout::current().id().c_str(), pinky != nullptr ? pinky->label.c_str() : "(none)");
    int painted = 0;
    for (int y = 0; y < hands.height(); ++y) {
        for (int x = 0; x < hands.width(); ++x) {
            painted += hands.pixelColor(x, y) == tokens.keyText ? 1 : 0;
        }
    }
    std::fprintf(stderr, "letters are drawn in %s, of which %d pixels were painted; a pinky is filled with %s\n",
                 tokens.keyText.name().toUtf8().constData(), painted,
                 ui::fingerColor(application::Finger::Pinky).name().toUtf8().constData());
}

// The home-row letters on the fingers are what the layout in use prints there, not always the US ones.
void testHandsLabelFingersWithTheLayoutInUse() {
    using application::KeyboardLayout;
    struct Guard {
        ~Guard() { KeyboardLayout::setCurrent(KeyboardLayout::usQwerty()); }
    } guard;
    // The letters themselves come from the layout, whatever this machine can draw.
    const application::KeyInfo *usPinky = KeyboardLayout::usQwerty().findById("semicolon");
    const application::KeyInfo *italianPinky = KeyboardLayout::byId("it").findById("semicolon");
    assert(usPinky != nullptr && italianPinky != nullptr && usPinky->label != italianPinky->label);
    if (!canDrawFingertipText()) {
        std::fprintf(stderr, "this machine draws no small text: the letters on the hands are not compared here\n");
        return;
    }

    HandsWidget hands;
    hands.resize(480, 160);
    // The layout is changed behind the widget's back here, so each picture asks for a fresh paint. Without that, a
    // platform that keeps what it painted last hands back the same picture for every layout.
    const auto drawWith = [&hands](const char *layoutId) {
        KeyboardLayout::setCurrent(KeyboardLayout::byId(layoutId));
        hands.update();
        QApplication::processEvents();
        return hands.grab().toImage();
    };

    const QImage us = drawWith("us");
    assert(drawWith("us") == us);  // drawing is deterministic
    const QImage italian = drawWith("it");  // ò on the right pinky's home key
    // Choosing a layout really does change the one in use: everything painted reads this.
    const application::KeyInfo *pinkyInUse = KeyboardLayout::current().findById("semicolon");
    assert(pinkyInUse != nullptr && pinkyInUse->label == italianPinky->label);
    if (italian == us) {
        reportWhyTheHandsMatch(italian);
        // Both layouts drew the same hands, so the letters on the fingertips are not the layout's. Printing what each
        // layout holds for the home keys tells a layout that did not load from one that did not draw.
        for (const char *id : {"us", "it"}) {
            const KeyboardLayout &layout = KeyboardLayout::byId(id);
            std::fprintf(stderr, "%s (asked for %s, %zu keys) home row:", layout.id().c_str(), id, layout.keys().size());
            for (const char *key : {"a", "s", "d", "f", "j", "k", "l", "semicolon"}) {
                const application::KeyInfo *info = layout.findById(key);
                std::fprintf(stderr, " %s=%s", key, info != nullptr ? info->label.c_str() : "(none)");
            }
            std::fprintf(stderr, "\n");
        }
    }
    assert(italian != us);
    assert(drawWith("uk") == us);  // the home row is the same as US
    const QImage dvorak = drawWith("dvorak");
    assert(dvorak != us && dvorak != italian);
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
    assert(sawPartlyTyped(body));  // ... and types itself out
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
