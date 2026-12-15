#pragma once

// Typing animation for labels and buttons. Header-only, so any target can use it.
//
// A widget always keeps its whole text: its size, its word wrapping and what a screen reader reads never change. Only
// how much of the text is drawn changes, so nothing around it shifts while it types itself out.

#include <QAbstractButton>
#include <QEvent>
#include <QFontMetrics>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

namespace typing::ui::typewriter {

/// Something that can show the first `count` characters of its text.
class Typewritable {
public:
    virtual ~Typewritable() = default;
    /// Characters in the whole text.
    [[nodiscard]] virtual int typedLength() const = 0;
    /// Characters currently shown.
    [[nodiscard]] virtual int typedCount() const = 0;
    /// Shows the first `count` characters (clamped to 0..typedLength()). The full length shows the text normally.
    virtual void setTypedCount(int count) = 0;
};

class TypewriterLabel : public QLabel, public Typewritable {
public:
    explicit TypewriterLabel(const QString &text, QWidget *parent = nullptr) : QLabel(parent) {
        setTextFormat(Qt::RichText);
        setFullText(text);
    }

    /// Replaces the text and shows all of it.
    void setFullText(const QString &text) {
        stopTyping();
        full_ = text;
        render(full_.size());
    }
    [[nodiscard]] const QString &fullText() const noexcept { return full_; }

    /// Replaces the text and types it out from nothing, at a pace that finishes in about a second however long it is.
    /// For text that changes while the page is showing (the instruction of each lesson screen).
    void typeOut(const QString &text) {
        full_ = text;
        render(0);
        const int length = static_cast<int>(full_.size());
        if (length == 0) {
            stopTyping();
            return;
        }
        step_ = std::max(3, (length + 59) / 60);
        if (timer_ == nullptr) {
            timer_ = new QTimer(this);
            timer_->setInterval(16);
            QObject::connect(timer_, &QTimer::timeout, this, [this]() {
                render(count_ + step_);
                if (count_ >= typedLength()) {
                    stopTyping();
                }
            });
        }
        timer_->start();
    }

    /// Shows the whole text now.
    void settle() {
        stopTyping();
        render(typedLength());
    }

    [[nodiscard]] int typedLength() const override { return static_cast<int>(full_.size()); }
    [[nodiscard]] int typedCount() const override { return count_; }
    void setTypedCount(int count) override {
        stopTyping();
        render(count);
    }

    // The size always comes from the whole text. The partly typed text is laid out in pieces (the untyped part is its own
    // span), and a font with kerning or a different Qt version can measure those pieces a pixel or two apart from the
    // whole, which would shift what is around the label as it types. So size is asked of a hidden label that holds
    // the whole text, which is the label's own size once it has finished typing.
    [[nodiscard]] QSize sizeHint() const override { return measure().sizeHint(); }
    [[nodiscard]] QSize minimumSizeHint() const override { return measure().minimumSizeHint(); }
    [[nodiscard]] bool hasHeightForWidth() const override { return measure().hasHeightForWidth(); }
    [[nodiscard]] int heightForWidth(int width) const override { return measure().heightForWidth(width); }

private:
    QLabel &measure() const {
        if (measure_ == nullptr) {
            measure_ = new QLabel(const_cast<TypewriterLabel *>(this));
            measure_->hide();
        }
        // The font is copied over every time, never left to a child's inheritance: a font set on this label later (a
        // heading, a title, a larger text size in the settings) would not reach it, and the label would then be given
        // the width of the smaller font and paint its text clipped.
        if (measure_->font() != font()) {
            measure_->setFont(font());
        }
        measure_->setTextFormat(Qt::RichText);
        measure_->setWordWrap(wordWrap());
        measure_->setMargin(margin());
        measure_->setIndent(indent());
        measure_->setAlignment(alignment());
        if (measure_->text() != fullHtml()) {
            measure_->setText(fullHtml());
        }
        return *measure_;
    }

    [[nodiscard]] QString fullHtml() const { return full_.toHtmlEscaped(); }

    void stopTyping() {
        if (timer_ != nullptr) {
            timer_->stop();
        }
    }

    void render(int count) {
        count_ = std::clamp(count, 0, typedLength());
        // The part not typed yet stays in the text but is drawn fully transparent, so the layout is that of the whole text.
        QString html = full_.left(count_).toHtmlEscaped();
        if (count_ < full_.size()) {
            html += QStringLiteral("<span style=\"color: rgba(0, 0, 0, 0);\">%1</span>").arg(full_.mid(count_).toHtmlEscaped());
        }
        setText(html);
    }

    QString full_;
    int count_ = 0;
    int step_ = 3;
    QTimer *timer_ = nullptr;
    mutable QLabel *measure_ = nullptr;
};

class TypewriterButton : public QPushButton, public Typewritable {
public:
    using QPushButton::QPushButton;

    [[nodiscard]] int typedLength() const override { return static_cast<int>(text().size()); }
    [[nodiscard]] int typedCount() const override { return count_ < 0 ? typedLength() : count_; }
    void setTypedCount(int count) override {
        count_ = count >= typedLength() ? -1 : std::max(0, count);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        if (count_ < 0) {
            QPushButton::paintEvent(event);
            return;
        }
        // Draw the button itself, then its label clipped to the part already typed. The text is centred, so the
        // clip edge follows the start of the centred text plus the width of what has been typed.
        QStylePainter painter(this);
        QStyleOptionButton option;
        initStyleOption(&option);
        QStyleOptionButton bevel = option;
        bevel.text.clear();
        bevel.icon = QIcon();
        painter.drawControl(QStyle::CE_PushButtonBevel, bevel);
        if (count_ == 0) {
            return;  // nothing typed yet: just the button
        }

        const QRect contents = style()->subElementRect(QStyle::SE_PushButtonContents, &option, this);
        const QFontMetrics metrics(font());
        const int start = contents.center().x() - metrics.horizontalAdvance(option.text) / 2;
        painter.setClipRect(QRect(0, 0, start + metrics.horizontalAdvance(option.text.left(count_)), height()));
        painter.drawControl(QStyle::CE_PushButtonLabel, option);
    }

private:
    int count_ = -1;  // -1: shown normally
};

/// Types groups of widgets one after another; the widgets of one group type together.
class Sequence : public QObject {
public:
    explicit Sequence(QObject *parent = nullptr, int charactersPerTick = 3, int intervalMs = 16)
        : QObject(parent), charactersPerTick_(charactersPerTick), timer_(new QTimer(this)) {
        timer_->setInterval(intervalMs);
        connect(timer_, &QTimer::timeout, this, [this]() { tick(); });
    }

    /// `charactersPerStep` and `ticksPerStep` set this group's speed: it moves on by that many characters once every
    /// that many ticks. Zero characters means the sequence's own pace. A slow group is for a name worth watching.
    void addGroup(std::vector<Typewritable *> group, int charactersPerStep = 0, int ticksPerStep = 1) {
        group.erase(std::remove(group.begin(), group.end(), nullptr), group.end());  // typed() gives null for plain widgets
        groups_.push_back({std::move(group), charactersPerStep, std::max(1, ticksPerStep)});
    }
    void setInterval(int intervalMs) { timer_->setInterval(std::max(1, intervalMs)); }

    /// Empties every widget and types them out again from the first group.
    void start() {
        for (const auto &group : groups_) {
            for (Typewritable *item : group.items) {
                item->setTypedCount(0);
            }
        }
        group_ = 0;
        count_ = 0;
        ticksInStep_ = 0;
        if (groups_.empty()) {
            return;
        }
        timer_->start();
    }

    /// Stops and shows every widget in full.
    void finish() {
        timer_->stop();
        for (const auto &group : groups_) {
            for (Typewritable *item : group.items) {
                item->setTypedCount(item->typedLength());
            }
        }
    }

    [[nodiscard]] bool isRunning() const { return timer_->isActive(); }

private:
    void tick() {
        if (group_ >= groups_.size()) {
            timer_->stop();
            return;
        }
        const Group &current = groups_[group_];
        if (++ticksInStep_ < current.ticksPerStep) {
            return;
        }
        ticksInStep_ = 0;
        count_ += current.charactersPerStep > 0 ? current.charactersPerStep : charactersPerTick_;
        int longest = 0;
        for (Typewritable *item : current.items) {
            item->setTypedCount(count_);
            longest = std::max(longest, item->typedLength());
        }
        if (count_ >= longest) {
            ++group_;
            count_ = 0;
            if (group_ >= groups_.size()) {
                timer_->stop();
            }
        }
    }

    struct Group {
        std::vector<Typewritable *> items;
        int charactersPerStep;
        int ticksPerStep;
    };
    std::vector<Group> groups_;
    std::size_t group_ = 0;
    int count_ = 0;
    int ticksInStep_ = 0;
    int charactersPerTick_;
    QTimer *timer_;
};

/// Calls back when a widget is shown or hidden (an event filter, so the widget needs no subclass).
class VisibilityNotifier : public QObject {
public:
    VisibilityNotifier(QObject *parent, std::function<void()> onShow, std::function<void()> onHide)
        : QObject(parent), onShow_(std::move(onShow)), onHide_(std::move(onHide)) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::Show && onShow_) {
            onShow_();
        } else if (event->type() == QEvent::Hide && onHide_) {
            onHide_();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void()> onShow_;
    std::function<void()> onHide_;
};

/// The widget as something that types, or null when it does not (so callers holding a plain QPushButton* can ask).
inline Typewritable *typed(QWidget *widget) { return dynamic_cast<Typewritable *>(widget); }

/// Makes a page type itself out every time it appears: the groups type one after another, and everything is settled
/// again when the page goes away, so nothing is left half typed behind it. Returns the sequence.
inline Sequence *animateOnShow(QWidget *page, std::vector<std::vector<Typewritable *>> groups) {
    auto *sequence = new Sequence(page);
    for (auto &group : groups) {
        sequence->addGroup(std::move(group));
    }
    page->installEventFilter(new VisibilityNotifier(
        page, [sequence]() { sequence->start(); }, [sequence]() { sequence->finish(); }));
    return sequence;
}

}  // namespace typing::ui::typewriter
