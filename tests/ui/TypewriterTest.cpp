#include "ui/TypewriterText.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QPushButton>
#include <QTest>
#include <QTextDocumentFragment>

#include <cassert>
#include <vector>

using namespace typing::ui::typewriter;

namespace {

/// Number of pixels that differ from the pixel at `origin` (a point of plain background).
int ink(const QImage &image, QPoint origin = QPoint(0, 0)) {
    const QRgb background = image.pixel(origin);
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            count += image.pixel(x, y) != background ? 1 : 0;
        }
    }
    return count;
}

void testLabelTypesWithoutMovingAnything() {
    TypewriterLabel label(QStringLiteral("Type this out"));
    label.setWordWrap(true);
    label.resize(220, 60);
    label.show();
    const QSize fullHint = label.sizeHint();
    const int fullHeight = label.heightForWidth(220);

    label.setTypedCount(0);
    assert(label.typedCount() == 0 && label.typedLength() == 13);
    assert(ink(label.grab().toImage()) == 0);  // nothing is drawn yet

    int previousInk = 0;
    for (int count = 1; count <= 13; ++count) {
        label.setTypedCount(count);
        const int now = ink(label.grab().toImage());
        assert(now >= previousInk);  // every character adds to what is drawn
        previousInk = now;
        // The label keeps the size of its whole text, so nothing around it shifts while it types.
        assert(label.sizeHint() == fullHint && label.heightForWidth(220) == fullHeight);
        // A screen reader still gets the whole text.
        assert(QTextDocumentFragment::fromHtml(label.text()).toPlainText() == QStringLiteral("Type this out"));
    }
    assert(previousInk > 0);
    assert(label.typedCount() == 13);
}

void testButtonTypesInsideAnUnchangedButton() {
    TypewriterButton button(QStringLiteral("Start practice"));
    QPushButton blank((QString()));
    for (QPushButton *b : {static_cast<QPushButton *>(&button), &blank}) {
        b->setFixedSize(220, 44);
        b->show();
    }
    const QSize fullHint = button.sizeHint();

    button.setTypedCount(0);
    assert(button.grab().toImage() == blank.grab().toImage());  // the button is there, its text is not

    button.setTypedCount(5);
    const QPoint insideButton(12, 22);  // button face, left of the centred text
    const int partial = ink(button.grab().toImage(), insideButton);
    button.setTypedCount(button.typedLength());
    const int complete = ink(button.grab().toImage(), insideButton);
    assert(partial > ink(blank.grab().toImage(), insideButton) && complete > partial);
    assert(button.sizeHint() == fullHint && button.text() == QStringLiteral("Start practice"));
}

struct Recorder final : Typewritable {
    explicit Recorder(int length) : length_(length) {}
    [[nodiscard]] int typedLength() const override { return length_; }
    [[nodiscard]] int typedCount() const override { return count_; }
    void setTypedCount(int count) override { count_ = count < 0 ? 0 : (count > length_ ? length_ : count); }
    int length_;
    int count_ = -1;
};

void testSequenceRunsGroupsInOrder() {
    Recorder title(8), subtitle(40), cardA(30), cardB(12);
    Sequence sequence(nullptr, 2, 1);
    sequence.addGroup({&title});
    sequence.addGroup({&subtitle});
    sequence.addGroup({&cardA, &cardB});

    sequence.start();
    assert(sequence.isRunning());
    assert(title.count_ == 0 && subtitle.count_ == 0 && cardA.count_ == 0 && cardB.count_ == 0);

    // A later group stays empty until the one before it has been typed in full.
    while (sequence.isRunning()) {
        QTest::qWait(1);
        if (title.count_ < title.length_) {
            assert(subtitle.count_ == 0 && cardA.count_ == 0);
        }
        if (subtitle.count_ < subtitle.length_) {
            assert(cardA.count_ == 0 && cardB.count_ == 0);
        }
    }
    assert(title.count_ == 8 && subtitle.count_ == 40 && cardA.count_ == 30 && cardB.count_ == 12);

    // finish() shows everything at once, and a restart begins from empty again.
    sequence.start();
    assert(subtitle.count_ == 0);
    sequence.finish();
    assert(!sequence.isRunning() && title.count_ == 8 && subtitle.count_ == 40 && cardA.count_ == 30);
}

void testLabelTypesANewTextOutOnDemand() {
    TypewriterLabel label(QStringLiteral("old"));
    label.setWordWrap(true);
    label.resize(300, 80);
    label.show();
    const QString first = QStringLiteral("First instruction: find the key and press it with the right finger.");
    label.typeOut(first);
    assert(label.fullText() == first && label.typedCount() == 0);  // it starts empty, then types
    QTest::qWait(30);
    assert(label.typedCount() > 0 && label.typedCount() < label.typedLength());
    QElapsedTimer clock;
    clock.start();
    while (label.typedCount() < label.typedLength() && clock.elapsed() < 3000) {
        QTest::qWait(10);
    }
    assert(label.typedCount() == label.typedLength());  // done within a second or so, however long the text
    // A new text starts again from nothing; settle() shows it at once; the text is always readable in full.
    label.typeOut(QStringLiteral("Second."));
    assert(label.typedCount() == 0 && label.fullText() == QStringLiteral("Second."));
    assert(QTextDocumentFragment::fromHtml(label.text()).toPlainText() == QStringLiteral("Second."));
    label.settle();
    assert(label.typedCount() == label.typedLength());
    // A long text still finishes within about a second.
    label.typeOut(QString(600, QLatin1Char('x')));
    clock.restart();
    while (label.typedCount() < label.typedLength() && clock.elapsed() < 3000) {
        QTest::qWait(10);
    }
    assert(label.typedCount() == label.typedLength() && clock.elapsed() < 1800);
}

void testAGroupCanTypeSlowly() {
    Recorder name(9);
    Sequence sequence(nullptr, 3, 1);
    sequence.addGroup({&name}, 1, 10);  // one character every 10 ticks
    sequence.start();
    QTest::qWait(25);
    assert(sequence.isRunning() && name.count_ < name.length_);  // a fast group would be done within a few ticks
    int previous = name.count_;
    while (sequence.isRunning()) {
        QTest::qWait(1);
        assert(name.count_ - previous <= 1);  // never more than one character at a time
        previous = name.count_;
    }
    assert(name.count_ == 9);
}

void testAnimateOnShowTypesWhenAPageAppearsAndSettlesWhenItLeaves() {
    QWidget host;
    auto *title = new TypewriterLabel(QStringLiteral("Settings"), &host);  // owned by the page, like in the app
    auto *back = new TypewriterButton(QStringLiteral("Back"), &host);
    animateOnShow(&host, {{title}, {back}});
    host.show();
    assert(title->typedCount() < title->typedLength());  // showing the page starts the typing
    host.hide();
    assert(title->typedCount() == title->typedLength() && back->typedCount() == back->typedLength());  // leaving settles it
    host.show();
    assert(title->typedCount() < title->typedLength());  // and the next visit types again
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testLabelTypesWithoutMovingAnything();
    testButtonTypesInsideAnUnchangedButton();
    testSequenceRunsGroupsInOrder();
    testLabelTypesANewTextOutOnDemand();
    testAGroupCanTypeSlowly();
    testAnimateOnShowTypesWhenAPageAppearsAndSettlesWhenItLeaves();
    return 0;
}
