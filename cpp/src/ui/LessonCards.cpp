#include "ui/LessonCards.h"

#include "ui/FingerColors.h"
#include "ui/Theme.h"

#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QVBoxLayout>

#include <algorithm>

namespace typing::ui {
namespace {

QFont scaled(const QWidget *widget, qreal factor, bool bold) {
    QFont font = widget->font();
    font.setPointSizeF(std::max(8.0, font.pointSizeF() * factor));
    font.setBold(bold);
    return font;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------
// MascotWidget

MascotWidget::MascotWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonMascot"));
    setAccessibleName(QStringLiteral("FlowType_ helper, a friendly laptop"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void MascotWidget::setMood(Mood mood) {
    mood_ = mood;
    update();
}

QSize MascotWidget::sizeHint() const {
    const int h = static_cast<int>(fontMetrics().height() * 4.0);
    return {static_cast<int>(h * 1.2), h};
}
QSize MascotWidget::minimumSizeHint() const { return sizeHint(); }

void MascotWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto tokens = theme::fromPalette(palette());
    const double s = std::min(width() / 120.0, height() / 100.0);
    p.translate((width() - 120 * s) / 2.0, (height() - 100 * s) / 2.0);
    p.scale(s, s);

    // Lid and screen.
    p.setPen(QPen(tokens.target, 4));
    p.setBrush(tokens.card);
    p.drawRoundedRect(QRectF(12, 4, 96, 68), 9, 9);
    p.setPen(Qt::NoPen);
    p.setBrush(palette().color(QPalette::Window).darker(tokens.dark ? 130 : 108));
    p.drawRoundedRect(QRectF(20, 12, 80, 52), 5, 5);

    // Face.
    p.setPen(QPen(tokens.target, 4, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(tokens.target);
    switch (mood_) {
        case Mood::Happy:
            p.drawRoundedRect(QRectF(39, 26, 9, 14), 4, 4);
            p.drawRoundedRect(QRectF(72, 26, 9, 14), 4, 4);
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(44, 34, 32, 18), 200 * 16, 140 * 16);
            break;
        case Mood::Thinking:
            p.drawRoundedRect(QRectF(39, 22, 9, 12), 4, 4);
            p.drawRoundedRect(QRectF(72, 22, 9, 12), 4, 4);
            p.setBrush(Qt::NoBrush);
            p.drawLine(QPointF(50, 48), QPointF(70, 46));
            break;
        case Mood::Cheering:
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(37, 28, 14, 14), 20 * 16, 140 * 16);
            p.drawArc(QRectF(69, 28, 14, 14), 20 * 16, 140 * 16);
            p.setBrush(tokens.target);
            p.drawChord(QRectF(46, 38, 28, 18), 180 * 16, 180 * 16);
            break;
    }

    // Base with a little notch, like a laptop seen from the front.
    p.setPen(QPen(palette().color(QPalette::Mid), 2));
    p.setBrush(tokens.keyCap);
    p.drawRoundedRect(QRectF(2, 74, 116, 12), 6, 6);
    p.setPen(Qt::NoPen);
    p.setBrush(palette().color(QPalette::Mid));
    p.drawRoundedRect(QRectF(48, 74, 24, 4), 2, 2);
}

// ---------------------------------------------------------------------------------------------------------------
// HandsWidget

HandsWidget::HandsWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonHands"));
    setAccessibleName(QStringLiteral("Hands on the home row"));
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void HandsWidget::setHighlight(application::Hand hand, application::Finger finger) {
    highlighted_ = true;
    hand_ = hand;
    finger_ = finger;
    const QString which = hand == application::Hand::Either
                              ? QStringLiteral("either")
                              : (hand == application::Hand::Left ? QStringLiteral("left") : QStringLiteral("right"));
    setAccessibleDescription(QStringLiteral("Use your %1 %2").arg(which, QString::fromLatin1(fingerWord(finger))));
    update();
}

void HandsWidget::clearHighlight() {
    highlighted_ = false;
    setAccessibleDescription(QString());
    update();
}

QSize HandsWidget::sizeHint() const {
    const int h = static_cast<int>(fontMetrics().height() * 7.5);
    return {h * 3, h};
}
QSize HandsWidget::minimumSizeHint() const {
    const int h = static_cast<int>(fontMetrics().height() * 5.5);
    return {h * 3, h};
}

void HandsWidget::paintEvent(QPaintEvent *) {
    using application::Finger;
    using application::Hand;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto tokens = theme::fromPalette(palette());

    // Four fingers and a thumb per hand, laid out in a 100 x 100 box per hand, mirrored for the right hand.
    // `home` is the id of the home-row position the finger rests on; the tip shows what the layout in use prints there.
    struct Digit { Finger finger; double x, w, length; const char *home; };
    const Digit left[] = {{Finger::Pinky, 4, 15, 40, "a"}, {Finger::Ring, 21, 16, 55, "s"},
                          {Finger::Middle, 39, 16, 62, "d"}, {Finger::Index, 57, 16, 55, "f"}};
    const Digit right[] = {{Finger::Index, 27, 16, 55, "j"}, {Finger::Middle, 45, 16, 62, "k"},
                           {Finger::Ring, 63, 16, 55, "l"}, {Finger::Pinky, 81, 15, 40, "semicolon"}};
    const application::KeyboardLayout &layout = application::KeyboardLayout::current();

    // Two hands plus the gap between them (half a hand) must fit the width, or the left hand is cut off.
    const double handWidth = std::min(width() / 2.5 - 4, height() * 1.25);
    const double scale = std::min(handWidth / 100.0, (height() - 6) / 118.0);
    const double top = (height() - 118 * scale) / 2.0;

    const auto drawHand = [&](bool isLeft, double originX) {
        const Hand hand = isLeft ? Hand::Left : Hand::Right;
        const Digit *digits = isLeft ? left : right;
        // Palm.
        p.setPen(QPen(palette().color(QPalette::Mid), 1.5));
        p.setBrush(tokens.card);
        p.drawRoundedRect(QRectF(originX + 4 * scale, top + 66 * scale, 92 * scale, 46 * scale), 14 * scale, 14 * scale);

        for (int i = 0; i < 4; ++i) {
            const Digit &d = digits[i];
            const bool lit = highlighted_ && finger_ == d.finger && (hand_ == hand || hand_ == Hand::Either);
            const bool dim = highlighted_ && !lit;
            const double lift = lit ? 10 : 0;
            const double fx = originX + d.x * scale;
            const double fy = top + (66 - d.length - lift) * scale;
            const QRectF rect(fx, fy, d.w * scale, (d.length + 8 + lift) * scale);
            QColor fill = fingerColor(d.finger);
            fill.setAlpha(dim ? 70 : (lit ? 255 : 170));
            p.setPen(QPen(lit ? tokens.target.lighter(150) : palette().color(QPalette::Mid), lit ? 3.0 : 1.2));
            p.setBrush(fill);
            p.drawRoundedRect(rect, 7 * scale, 7 * scale);
            // Home-row letter on the tip, plus a pointer above the chosen finger.
            p.setPen(lit ? (tokens.dark ? Qt::black : Qt::white) : tokens.keyText);
            QFont f = font();
            f.setPixelSize(std::max(8, static_cast<int>(10 * scale)));
            f.setBold(true);
            p.setFont(f);
            const application::KeyInfo *homeKey = layout.findById(d.home);
            p.drawText(QRectF(rect.left(), rect.top() + 3 * scale, rect.width(), 14 * scale), Qt::AlignCenter,
                       homeKey ? QString::fromStdString(homeKey->label) : QString());
            if (lit) {
                QPolygonF arrow;
                const double cx = rect.center().x();
                arrow << QPointF(cx - 5 * scale, fy - 3 * scale) << QPointF(cx + 5 * scale, fy - 3 * scale)
                      << QPointF(cx, fy + 3 * scale);
                p.setPen(Qt::NoPen);
                p.setBrush(tokens.target);
                p.drawPolygon(arrow.translated(0, -7 * scale));
            }
        }

        // Thumb, tucked beside the palm towards the middle of the keyboard.
        const bool thumbLit = highlighted_ && finger_ == Finger::Thumb;
        const bool thumbDim = highlighted_ && !thumbLit;
        QColor fill = fingerColor(Finger::Thumb);
        fill.setAlpha(thumbDim ? 70 : (thumbLit ? 255 : 170));
        p.setPen(QPen(thumbLit ? tokens.target.lighter(150) : palette().color(QPalette::Mid), thumbLit ? 3.0 : 1.2));
        p.setBrush(fill);
        const double tx = isLeft ? originX + 74 * scale : originX + 6 * scale;
        p.drawRoundedRect(QRectF(tx, top + (96 - (thumbLit ? 6 : 0)) * scale, 24 * scale, 18 * scale), 8 * scale, 8 * scale);
    };

    const double gap = handWidth * 0.5;  // the hands sit close together, like on a keyboard
    const double leftX = (width() - (2 * handWidth + gap)) / 2.0;
    drawHand(true, leftX);
    drawHand(false, leftX + handWidth + gap);
}

// ---------------------------------------------------------------------------------------------------------------
// BigKeyCap: the target key, drawn large.

class BigKeyCap final : public QWidget {
public:
    explicit BigKeyCap(QWidget *parent = nullptr) : QWidget(parent) {
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    }
    void setKey(const QString &label, application::Finger finger, bool found, bool needsShift) {
        label_ = label;
        finger_ = finger;
        found_ = found;
        shift_ = needsShift;
        setAccessibleName(QStringLiteral("Key %1").arg(label));
        updateGeometry();
        update();
    }
    [[nodiscard]] QSize sizeHint() const override {
        const int base = fontMetrics().height() * 4;
        return {label_.size() > 1 ? static_cast<int>(base * 1.9) : base, base};
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto tokens = theme::fromPalette(palette());
        const QRectF cap = QRectF(rect()).adjusted(6, 4, -6, -10);
        // The cap's side, giving it a raised look.
        p.setPen(Qt::NoPen);
        p.setBrush(palette().color(QPalette::Mid));
        p.drawRoundedRect(cap.translated(0, 6), 14, 14);
        QColor face = fingerColor(finger_);
        face = QColor((face.red() + tokens.keyCap.red()) / 2, (face.green() + tokens.keyCap.green()) / 2,
                      (face.blue() + tokens.keyCap.blue()) / 2);
        p.setPen(QPen(found_ ? tokens.correct : tokens.target, 4));
        p.setBrush(face);
        p.drawRoundedRect(cap, 14, 14);
        p.setPen(tokens.keyText);
        QFont f = font();
        f.setPixelSize(std::max(12, static_cast<int>(cap.height() * (label_.size() > 1 ? 0.30 : 0.55))));
        f.setBold(true);
        p.setFont(f);
        p.drawText(cap, Qt::AlignCenter, label_);
        if (found_) {
            p.setPen(QPen(tokens.correct, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const QPointF c(cap.right() - cap.width() * 0.16, cap.top() + cap.height() * 0.2);
            const double u = cap.height() * 0.09;
            p.drawPolyline(QPolygonF{c + QPointF(-u, 0), c + QPointF(-u * 0.2, u * 0.9), c + QPointF(u * 1.2, -u * 0.9)});
        }
    }

private:
    QString label_;
    application::Finger finger_ = application::Finger::Index;
    bool found_ = false;
    bool shift_ = false;
};

// ---------------------------------------------------------------------------------------------------------------
// InstructionCard

InstructionCard::InstructionCard(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonInstructionCard"));

    mascot_ = new MascotWidget(this);
    lead_ = new typewriter::TypewriterLabel(QString(), this);
    lead_->setObjectName(QStringLiteral("lessonInstructionLead"));
    lead_->setWordWrap(true);
    headline_ = new typewriter::TypewriterLabel(QString(), this);
    headline_->setObjectName(QStringLiteral("lessonInstructionHeadline"));
    headline_->setWordWrap(true);
    body_ = new typewriter::TypewriterLabel(QString(), this);
    body_->setObjectName(QStringLiteral("lessonInstructionPanel"));
    body_->setWordWrap(true);
    status_ = new typewriter::TypewriterLabel(QString(), this);
    status_->setObjectName(QStringLiteral("lessonInstructionStatus"));
    status_->setWordWrap(true);

    // The speech bubble holds the sentence from the lesson.
    bubble_ = new QFrame(this);
    bubble_->setObjectName(QStringLiteral("lessonInstructionBubble"));
    bubble_->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QFrame#lessonInstructionBubble"), 14));
    auto *bubbleLayout = new QVBoxLayout(bubble_);
    bubbleLayout->setContentsMargins(0, 0, 0, 0);
    bubbleLayout->addWidget(body_);
    body_->setStyleSheet(QStringLiteral("border: none; background: transparent; padding: 0;"));

    capHost_ = new QWidget(this);
    auto *capLayout = new QVBoxLayout(capHost_);
    capLayout->setContentsMargins(0, 0, 0, 0);
    cap_ = new BigKeyCap(capHost_);
    capLayout->addWidget(cap_, 0, Qt::AlignHCenter);
    hands_ = new HandsWidget(this);

    auto *top = new QHBoxLayout();
    top->setSpacing(theme::metrics::spacing * 2);
    top->addWidget(mascot_, 0, Qt::AlignVCenter);
    auto *words = new QVBoxLayout();
    words->setSpacing(theme::metrics::spacing / 2);
    words->addStretch(1);
    words->addWidget(lead_);
    words->addWidget(headline_);
    words->addStretch(1);
    top->addLayout(words, 1);
    top_ = top;
    wordsLayout_ = words;

    auto *bottom = new QHBoxLayout();
    bottom->setSpacing(theme::metrics::spacing * 2);
    bottom->addWidget(capHost_, 0, Qt::AlignVCenter);
    bottom->addWidget(hands_, 1);

    layout_ = new QVBoxLayout(this);
    layout_->setSpacing(theme::metrics::spacing);
    // Top-aligned (no stretch above): with or without the keyboard below, the card stays in the same place.
    layout_->addLayout(top);
    layout_->addLayout(bottom);
    layout_->addWidget(status_);
    layout_->addStretch(1);

    lead_->setFont(scaled(this, 1.1, false));
    headline_->setFont(scaled(this, 1.7, true));
    body_->setFont(scaled(this, 1.05, false));
}

void InstructionCard::placeBubble(bool besideMascot) {
    // Info and reflection screens read like the mascot is talking; key-finding keeps the sentence under the heading.
    top_->removeWidget(bubble_);
    layout_->removeWidget(bubble_);
    if (besideMascot) {
        top_->insertWidget(1, bubble_, 1);
        top_->setStretchFactor(wordsLayout_, 0);
    } else {
        layout_->insertWidget(2, bubble_);  // after the leading stretch and the top row
        top_->setStretchFactor(wordsLayout_, 1);
    }
}

void InstructionCard::showInfo(const QString &text, bool showHands) {
    mode_ = Mode::Info;
    found_ = false;
    placeBubble(true);
    mascot_->setMood(MascotWidget::Mood::Happy);
    lead_->setVisible(false);
    headline_->setVisible(false);
    capHost_->setVisible(false);
    hands_->setVisible(showHands);
    hands_->clearHighlight();
    status_->typeOut(QStringLiteral("Read this, then press Continue."));
    body_->typeOut(text);
}

void InstructionCard::showKeyFinding(const QString &text, const QString &keyLabel, application::Hand hand,
                                     application::Finger finger, const QString &fingerPhrase, bool needsShift,
                                     const QString &capLabel) {
    mode_ = Mode::KeyFinding;
    found_ = false;
    placeBubble(false);
    keyLabel_ = capLabel.isEmpty() ? keyLabel : capLabel;
    needsShift_ = needsShift;
    mascot_->setMood(MascotWidget::Mood::Happy);
    lead_->typeOut(QStringLiteral("Use your %1 to:").arg(fingerPhrase));
    lead_->setVisible(true);
    headline_->typeOut(needsShift ? QStringLiteral("Hold Shift and type the %1 key").arg(keyLabel)
                                  : QStringLiteral("Type the %1 key").arg(keyLabel));
    headline_->setVisible(true);
    capHost_->setVisible(true);
    cap_->setKey(keyLabel_, finger, false, needsShift);
    hands_->setVisible(true);
    hands_->setHighlight(hand, finger);
    status_->typeOut(QStringLiteral("Press the key on your keyboard to continue."));
    body_->typeOut(text);
}

void InstructionCard::showReflection(const QString &text) {
    mode_ = Mode::Reflection;
    found_ = false;
    placeBubble(true);
    mascot_->setMood(MascotWidget::Mood::Thinking);
    lead_->setVisible(false);
    headline_->setVisible(false);
    capHost_->setVisible(false);
    hands_->setVisible(false);
    status_->typeOut(QStringLiteral("There is no score here. Press Continue when you are ready."));
    body_->typeOut(text);
}

void InstructionCard::setFound(bool found) {
    found_ = found;
    if (mode_ != Mode::KeyFinding) {
        return;
    }
    cap_->setKey(keyLabel_, hands_->highlightedFinger(), found, needsShift_);
    mascot_->setMood(found ? MascotWidget::Mood::Cheering : MascotWidget::Mood::Happy);
    status_->typeOut(found ? QStringLiteral("✓ Found it! Press Continue.")
                           : QStringLiteral("Press the key on your keyboard to continue."));
}

// ---------------------------------------------------------------------------------------------------------------
// StarsWidget and ResultCard

StarsWidget::StarsWidget(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonStars"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setStars(0);
}

void StarsWidget::setStars(int stars) {
    stars_ = std::clamp(stars, 0, 3);
    setAccessibleName(QStringLiteral("%1 of 3 stars").arg(stars_));
    update();
}

QSize StarsWidget::sizeHint() const {
    const int h = fontMetrics().height() * 3;
    return {h * 3 + 16, h};
}

void StarsWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const auto tokens = theme::fromPalette(palette());
    const double r = height() * 0.46;
    const double step = (width() - 2 * r) / 2.0;
    for (int i = 0; i < 3; ++i) {
        const QPointF c(r + i * step, height() / 2.0);
        p.setPen(QPen(tokens.target, 2.5));
        p.setBrush(i < stars_ ? QBrush(tokens.target) : Qt::NoBrush);
        p.drawPolygon(starShape(c, r));
    }
}

ResultCard::ResultCard(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonResultCard"));
    mascot_ = new MascotWidget(this);
    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("lessonResultTitle"));
    title_->setAlignment(Qt::AlignCenter);
    theme::setTextRole(title_, theme::TextRole::Heading);
    stars_ = new StarsWidget(this);
    message_ = new QLabel(this);
    message_->setObjectName(QStringLiteral("lessonResultMessage"));
    message_->setAlignment(Qt::AlignCenter);
    message_->setWordWrap(true);

    const auto makeStat = [this](const QString &caption, QLabel *&value, QBoxLayout *row) {
        auto *card = new QFrame(this);
        card->setObjectName(QStringLiteral("lessonResultStat"));
        card->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QFrame#lessonResultStat"), 10, theme::metrics::smallRadius));
        auto *l = new QVBoxLayout(card);
        l->setContentsMargins(0, 0, 0, 0);
        auto *cap = new QLabel(caption, card);
        cap->setAlignment(Qt::AlignCenter);
        cap->setStyleSheet(QStringLiteral("border: none; padding: 0; background: transparent;"));
        value = new QLabel(card);
        value->setAlignment(Qt::AlignCenter);
        value->setStyleSheet(QStringLiteral("border: none; padding: 0; background: transparent;"));
        theme::setTextRole(value, theme::TextRole::Heading);
        l->addWidget(cap);
        l->addWidget(value);
        row->addWidget(card, 1);
    };
    auto *stats = new QHBoxLayout();
    stats->setSpacing(theme::metrics::spacing);
    makeStat(QStringLiteral("Speed"), wpm_, stats);
    makeStat(QStringLiteral("Accuracy"), accuracy_, stats);
    makeStat(QStringLiteral("Errors"), errors_, stats);

    auto *layout = new QVBoxLayout(this);
    layout->setSpacing(theme::metrics::spacing * 2);
    layout->addStretch(1);
    layout->addWidget(mascot_, 0, Qt::AlignHCenter);
    layout->addWidget(title_);
    layout->addWidget(stars_, 0, Qt::AlignHCenter);
    layout->addLayout(stats);
    layout->addWidget(message_);
    layout->addStretch(1);
}

void ResultCard::setResult(const QString &title, int stars, double wpm, double accuracy, int errors,
                           const QString &message, bool passed) {
    passed_ = passed;
    title_->setText(title);
    stars_->setStars(stars);
    wpm_->setText(QStringLiteral("%1 WPM").arg(QString::number(wpm, 'f', 1)));
    accuracy_->setText(QStringLiteral("%1%").arg(QString::number(accuracy, 'f', 1)));
    errors_->setText(QString::number(errors));
    message_->setText(message);
    mascot_->setMood(passed ? (stars >= 3 ? MascotWidget::Mood::Cheering : MascotWidget::Mood::Happy)
                            : MascotWidget::Mood::Thinking);
}

QString ResultCard::titleText() const { return title_->text(); }
int ResultCard::stars() const noexcept { return stars_->stars(); }

// ---------------------------------------------------------------------------------------------------------------
// FreeResponsePanel

FreeResponsePanel::FreeResponsePanel(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("lessonFreeResponsePanel"));
    prompt_ = new typewriter::TypewriterLabel(QString(), this);
    prompt_->setObjectName(QStringLiteral("lessonFreeResponsePrompt"));
    prompt_->setWordWrap(true);
    prompt_->setStyleSheet(theme::cardStyleSheet(QStringLiteral("QLabel#lessonFreeResponsePrompt"), 16));
    prompt_->setFont(scaled(this, 1.2, true));
    prompt_->setAccessibleName(QStringLiteral("Writing prompt"));

    edit_ = new QPlainTextEdit(this);
    edit_->setObjectName(QStringLiteral("lessonFreeResponseEdit"));
    edit_->setAccessibleName(QStringLiteral("Your written answer"));
    edit_->setPlaceholderText(QStringLiteral("Write your answer here."));
    edit_->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { border: 2px solid palette(mid); border-radius: 14px; padding: 10px; }"
        "QPlainTextEdit:focus { border-color: palette(highlight); }"));
    edit_->setFont(scaled(this, 1.1, false));

    bar_ = new QProgressBar(this);
    bar_->setObjectName(QStringLiteral("lessonFreeResponseBar"));
    bar_->setTextVisible(false);
    bar_->setFixedHeight(6);
    bar_->setRange(0, 100);
    bar_->setStyleSheet(theme::progressLineStyleSheet());
    bar_->setAccessibleName(QStringLiteral("Words written toward the minimum"));

    count_ = new QLabel(this);
    count_->setObjectName(QStringLiteral("lessonFreeResponseCount"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(theme::metrics::spacing);
    layout->addWidget(prompt_);
    layout->addWidget(edit_, 1);
    layout->addWidget(bar_);
    layout->addWidget(count_);
}

void FreeResponsePanel::setPrompt(const QString &prompt) { prompt_->typeOut(prompt); }

void FreeResponsePanel::setProgress(int words, int minimumWords) {
    bar_->setValue(minimumWords > 0 ? std::min(100, words * 100 / minimumWords) : 100);
}

}  // namespace typing::ui
