// Draws every custom-painted widget in each of its states and measures the colour in the pixels. Under the monochrome
// scheme nothing may be coloured; under the Color scheme the same widgets must be (which proves the check can see colour).
#include "application/KeyboardLayout.h"
#include "domain/CharacterStatus.h"
#include "ui/FingerColors.h"
#include "ui/KeyboardWidget.h"
#include "ui/LessonCards.h"
#include "ui/LiveTypingWidget.h"
#include "ui/Theme.h"
#include "ui/TypingViews.h"

#include <QApplication>
#include <QImage>
#include <QKeyEvent>
#include <QPalette>

#include <cassert>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

using namespace typing;
using application::Finger;
using application::Hand;
namespace theme = typing::ui::theme;

namespace {

/// Pixels whose channels differ by more than anti-aliasing could explain.
int colouredPixels(const QImage &image) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() > 0 && std::max({c.red(), c.green(), c.blue()}) - std::min({c.red(), c.green(), c.blue()}) > 24) {
                ++count;
            }
        }
    }
    return count;
}

struct Case {
    std::string name;
    std::function<QImage()> render;
};

std::vector<Case> cases() {
    std::vector<Case> all;
    using domain::CharacterStatus;
    using domain::TypingPresentation;

    for (auto mode : {TypingPresentation::Tiles, TypingPresentation::FallingLetters, TypingPresentation::FallingWords,
                      TypingPresentation::Text}) {
        all.push_back({"typing canvas mode " + std::to_string(static_cast<int>(mode)), [mode]() {
            ui::TypingCanvas canvas;
            canvas.setAnimationsEnabled(false);
            canvas.setMode(mode);
            canvas.resize(560, 260);
            canvas.setState(QStringLiteral("jf jf kd"),
                            {CharacterStatus::Correct, CharacterStatus::Incorrect, CharacterStatus::Correct,
                             CharacterStatus::Current, CharacterStatus::Pending, CharacterStatus::Pending,
                             CharacterStatus::Pending, CharacterStatus::Pending},
                            true, true);
            return canvas.grab().toImage();
        }});
    }
    all.push_back({"live typing widget with an error", []() {
        ui::LiveTypingWidget widget;
        widget.setPrompt(QStringLiteral("cat dog"));
        widget.resize(640, 360);
        widget.show();
        for (const char *typed : {"c", "x", "t"}) {
            QKeyEvent event(QEvent::KeyPress, 0, Qt::NoModifier, QString::fromLatin1(typed));
            QApplication::sendEvent(&widget, &event);
        }
        return widget.grab().toImage();
    }});
    all.push_back({"on-screen keyboard", []() {
        ui::KeyboardWidget keyboard;
        keyboard.resize(760, 260);
        keyboard.setLessonKeys({"j", "f", "k", "d", "space"});
        keyboard.setTarget(U'j');
        keyboard.flashWrong(U'x');
        return keyboard.grab().toImage();
    }});
    all.push_back({"on-screen keyboard, key pressed", []() {
        ui::KeyboardWidget keyboard;
        keyboard.resize(760, 260);
        keyboard.setTarget(U'f');
        keyboard.flashPressed(U'j');
        return keyboard.grab().toImage();
    }});
    for (auto finger : {Finger::Pinky, Finger::Ring, Finger::Middle, Finger::Index, Finger::Thumb}) {
        all.push_back({"hands, finger " + std::to_string(static_cast<int>(finger)), [finger]() {
            ui::HandsWidget hands;
            hands.resize(480, 170);
            hands.setHighlight(Hand::Left, finger);
            return hands.grab().toImage();
        }});
    }
    for (auto mood : {ui::MascotWidget::Mood::Happy, ui::MascotWidget::Mood::Thinking, ui::MascotWidget::Mood::Cheering}) {
        all.push_back({"mascot mood " + std::to_string(static_cast<int>(mood)), [mood]() {
            ui::MascotWidget mascot;
            mascot.setMood(mood);
            mascot.resize(mascot.sizeHint());
            return mascot.grab().toImage();
        }});
    }
    for (int stars = 0; stars <= 3; ++stars) {
        all.push_back({"stars " + std::to_string(stars), [stars]() {
            ui::StarsWidget widget;
            widget.setStars(stars);
            widget.resize(widget.sizeHint());
            return widget.grab().toImage();
        }});
    }
    for (bool passed : {true, false}) {
        all.push_back({passed ? "result card, passed" : "result card, not passed", [passed]() {
            ui::ResultCard card;
            card.resize(640, 360);
            card.setResult(QStringLiteral("Lesson result"), passed ? 3 : 0, 42.0, passed ? 98.0 : 71.0, passed ? 1 : 9,
                           QStringLiteral("A message."), passed);
            card.show();
            return card.grab().toImage();
        }});
    }
    all.push_back({"instruction card", []() {
        ui::InstructionCard card;
        card.resize(720, 440);
        card.show();
        card.showKeyFinding(QStringLiteral("Press J."), QStringLiteral("J"), Hand::Right, Finger::Index,
                            QStringLiteral("right index finger"), false);
        const QImage searching = card.grab().toImage();
        card.setFound(true);
        const QImage found = card.grab().toImage();
        // Both states are checked: the result is the first coloured one, else the second.
        return colouredPixels(searching) > 0 ? searching : found;
    }});
    all.push_back({"instruction card, info with hands", []() {
        ui::InstructionCard card;
        card.resize(720, 440);
        card.show();
        card.showInfo(QStringLiteral("Welcome."), true);
        return card.grab().toImage();
    }});
    return all;
}

int run(theme::ColorScheme scheme, bool expectColour) {
    theme::activeScheme() = scheme;
    // The app converts the system palette to greys in monochrome; do the same here.
    static const QPalette system = QApplication::palette();
    QApplication::setPalette(scheme == theme::ColorScheme::Monochrome ? theme::grayscale(system) : system);

    int coloured = 0;
    for (const Case &c : cases()) {
        const int pixels = colouredPixels(c.render());
        if (!expectColour && pixels > 0) {
            std::fprintf(stderr, "%s: %d coloured pixels under the monochrome scheme\n", c.name.c_str(), pixels);
        }
        coloured += pixels;
    }
    return coloured;
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    assert(run(theme::ColorScheme::Monochrome, false) == 0);
    // Sanity: the same widgets are visibly coloured in the Color scheme, so a zero above means something.
    assert(run(theme::ColorScheme::Color, true) > 1000);
    return 0;
}
