#include "ui/LiveTypingWidget.h"
#include "ui/Theme.h"
#include "ui/TypingViews.h"

#include <QFocusEvent>
#include <QApplication>
#include <QFont>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QMouseEvent>
#include <QPalette>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>

#include <string>

namespace typing::ui {

namespace {

bool isNavigationOrControlKey(int key) {
    switch (key) {
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Home:
        case Qt::Key_End:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
        case Qt::Key_Insert:
        case Qt::Key_Delete:
        case Qt::Key_Escape:
            return true;
        default:
            return false;
    }
}

}  // namespace

LiveTypingWidget::LiveTypingWidget(QWidget *parent)
    : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_InputMethodEnabled, true);
    setAccessibleName(QStringLiteral("Typing passage input"));
    setAccessibleDescription(
        QStringLiteral("Type the passage one character at a time. Backspace corrects the previous character."));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    promptDisplay_ = new QTextEdit(this);
    promptDisplay_->setReadOnly(true);
    promptDisplay_->setTextInteractionFlags(Qt::NoTextInteraction);
    promptDisplay_->setFocusPolicy(Qt::NoFocus);
    promptDisplay_->setWordWrapMode(QTextOption::WordWrap);
    promptDisplay_->setMinimumHeight(promptDisplay_->fontMetrics().lineSpacing() * 3 + 32);
    promptDisplay_->setFrameStyle(QFrame::StyledPanel | QFrame::Plain);

    QFont monoFont = promptDisplay_->font();
    monoFont.setPointSize(16);
    monoFont.setStyleHint(QFont::Monospace);
    promptDisplay_->setFont(monoFont);

    statusPanel_ = new QWidget(this);
    statusPanel_->setObjectName(QStringLiteral("typingStatusPanel"));
    auto *statusLayout = new QVBoxLayout(statusPanel_);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(8);
    statusBanner_ = new QLabel(statusPanel_);
    statusBanner_->setAccessibleName(QStringLiteral("Live typing status"));
    statusBanner_->setWordWrap(true);
    statusLegendLabel_ = new QLabel(
        QStringLiteral("Underlined = correct · crossed out = incorrect · "
                       "dashed underline = next · plain = upcoming."), statusPanel_);
    statusLegendLabel_->setObjectName(QStringLiteral("typingStatusLegend"));
    statusLegendLabel_->setAccessibleName(QStringLiteral("Typing status key"));
    statusLegendLabel_->setWordWrap(true);

    canvas_ = new TypingCanvas(this);
    canvas_->setVisible(false);

    layout->addWidget(promptDisplay_, 1);
    layout->addWidget(canvas_, 1);
    statusLayout->addWidget(statusLegendLabel_);
    statusLayout->addWidget(statusBanner_);
    layout->addWidget(statusPanel_);

    idlePauseTimer_ = new QTimer(this);
    idlePauseTimer_->setSingleShot(true);
    idlePauseTimer_->setInterval(6000);
    connect(idlePauseTimer_, &QTimer::timeout, this, &LiveTypingWidget::pauseIfIdle);

    updateStatusBanner();
}

void LiveTypingWidget::setPresentation(domain::TypingPresentation presentation) {
    presentation_ = presentation;
    const bool text = presentation == domain::TypingPresentation::Text;
    canvas_->setMode(presentation);
    statusLegendLabel_->setText(text
        ? QStringLiteral("Underlined = correct · crossed out = incorrect · dashed underline = next · plain = upcoming.")
        : QStringLiteral("Underlined = correct · crossed out with × = incorrect · highlighted = next · plain = upcoming."));
    canvas_->setVisible(!text);
    promptDisplay_->setVisible(text);
    renderPrompt();
}

void LiveTypingWidget::setAnimationsEnabled(bool enabled) {
    canvas_->setAnimationsEnabled(enabled);
}

void LiveTypingWidget::setPrompt(const QString &promptText) {
    idlePauseTimer_->stop();
    inputPaused_ = false;
    idlePaused_ = false;
    lastInputNotice_.clear();
    currentPrompt_ = promptText;
    if (currentPrompt_.isEmpty()) {
        attempt_.reset();
        promptDisplay_->clear();
        updateStatusBanner(QStringLiteral("No prompt loaded."));
        return;
    }

    attempt_.emplace(currentPrompt_.toStdString());
    renderPrompt();
    updateStatusBanner();
    emit attemptUpdated();
}

void LiveTypingWidget::restart() {
    if (currentPrompt_.isEmpty()) {
        return;
    }
    setPrompt(currentPrompt_);
}

void LiveTypingWidget::setPaused(bool paused) {
    if (!attempt_.has_value() || attempt_->isComplete() || inputPaused_ == paused) {
        return;
    }

    if (paused) {
        idlePauseTimer_->stop();
        if (attempt_->state() == domain::AttemptState::InProgress) {
            attempt_->pause();
        }
        idlePaused_ = false;
        inputPaused_ = true;
    } else {
        if (attempt_->state() == domain::AttemptState::Paused) {
            attempt_->resume();
        }
        idlePaused_ = false;
        inputPaused_ = false;
        idlePauseTimer_->start();
    }
    updateStatusBanner();
    emit attemptUpdated();
}

void LiveTypingWidget::finishNow() {
    if (!attempt_.has_value() || attempt_->isComplete()) {
        return;
    }
    idlePauseTimer_->stop();
    inputPaused_ = false;
    idlePaused_ = false;
    if (attempt_->state() == domain::AttemptState::Paused) {
        attempt_->resume();
    }
    if (attempt_->state() == domain::AttemptState::NotStarted) {
        attempt_->start();
    }
    attempt_->finish();
    renderPrompt();
    updateStatusBanner();
    emit attemptUpdated();
    emit attemptCompleted();
}

void LiveTypingWidget::setAccessibilityPreferences(
    bool showCharacterFeedback,
    bool soundEnabled) {
    showCharacterFeedback_ = showCharacterFeedback;
    soundEnabled_ = soundEnabled;
    statusLegendLabel_->setVisible(showCharacterFeedback_);
    renderPrompt();
}

QString LiveTypingWidget::lastNotice() const {
    return statusBanner_->text();
}

char32_t LiveTypingWidget::currentExpected() const noexcept {
    if (!attempt_.has_value() || attempt_->isComplete()) return 0;
    const auto prompt = currentPrompt_.toUcs4();
    const auto position = static_cast<qsizetype>(attempt_->typedLength());
    return position >= 0 && position < prompt.size() ? prompt.at(position) : 0;
}

bool LiveTypingWidget::focusNextPrevChild(bool next) {
    if (next && attempt_.has_value() && !inputPaused_ && currentExpected() == U'\t') {
        return false;  // let keyPressEvent receive the Tab key
    }
    return QWidget::focusNextPrevChild(next);
}

void LiveTypingWidget::keyPressEvent(QKeyEvent *event) {
    if (!attempt_.has_value()) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (inputPaused_) {
        event->accept();
        return;
    }

    // Every character must be its own keystroke: a held key's auto-repeats are not typing.
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }

    if (event->matches(QKeySequence::Paste)) {
        updateStatusBanner(QStringLiteral("Paste is disabled during typing practice."));
        event->accept();
        return;
    }

    // Tab is typed only when the passage expects a Tab; otherwise it moves focus as usual.
    if (event->key() == Qt::Key_Tab && currentExpected() == U'\t' &&
        (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0) {
        applyCommittedText(QStringLiteral("\t"));
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_Backspace) {
        if (attempt_->backspace()) {
            lastInputNotice_ = QStringLiteral("Backspace: the previous character was removed.");
            renderPrompt();
            updateStatusBanner(lastInputNotice_);
            emit attemptUpdated();
        }
        event->accept();
        return;
    }

    const Qt::KeyboardModifiers disallowedMods =
        Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;
    if ((event->modifiers() & disallowedMods) != 0 || isNavigationOrControlKey(event->key())) {
        event->accept();
        return;
    }

    // Enter is typed only when the passage expects a line break; otherwise it is ignored.
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (currentExpected() == U'\n') {
            applyCommittedText(QStringLiteral("\n"));
        }
        event->accept();
        return;
    }

    const QString text = event->text();
    if (text.isEmpty()) {
        QWidget::keyPressEvent(event);
        return;
    }

    applyCommittedText(text);
    event->accept();
}

void LiveTypingWidget::applyCommittedText(const QString &text) {
    const auto ucs4 = text.toUcs4();
    bool changed = false;
    const auto targetCodePoints = currentPrompt_.toUcs4();
    for (char32_t cp : ucs4) {
        if (cp < 0x20U && cp != U'\n' && cp != U'\t') {
            continue;
        }
        const std::size_t position = attempt_->typedLength();
        if (position >= static_cast<std::size_t>(targetCodePoints.size())) {
            break;
        }
        const char32_t expected = targetCodePoints.at(static_cast<qsizetype>(position));
        if (idlePaused_) {
            attempt_->resume();
            idlePaused_ = false;
        }
        if (attempt_->applyInput(cp)) {
            changed = true;
            // Quote characters so punctuation reads clearly ("typed “.”"); name the invisible ones.
            const auto spoken = [](char32_t c) {
                if (c == U' ') return QStringLiteral("Space");
                if (c == U'\n') return QStringLiteral("Enter");
                if (c == U'\t') return QStringLiteral("Tab");
                return QStringLiteral("\u201C%1\u201D").arg(QString::fromUcs4(&c, 1));
            };
            const QString typedCharacter = spoken(cp);
            if (cp == expected) {
                lastInputNotice_ = QStringLiteral("Correct: typed %1.").arg(typedCharacter);
                emit keyJudged(cp, expected, true);
            } else {
                const QString expectedCharacter = spoken(expected);
                lastInputNotice_ = QStringLiteral("Incorrect: typed %1; expected %2.")
                                       .arg(typedCharacter, expectedCharacter);
                emit keyJudged(cp, expected, false);
                if (soundEnabled_) {
                    QApplication::beep();
                }
            }
        }
    }

    if (changed) {
        if (attempt_->state() == domain::AttemptState::InProgress && !inputPaused_) {
            idlePauseTimer_->start();
        } else {
            idlePauseTimer_->stop();
        }
        renderPrompt();
        updateStatusBanner(lastInputNotice_);
        emit attemptUpdated();
        if (attempt_->isComplete()) {
            emit attemptCompleted();
        }
    }
}

void LiveTypingWidget::inputMethodEvent(QInputMethodEvent *event) {
    if (!attempt_.has_value()) {
        QWidget::inputMethodEvent(event);
        return;
    }

    if (inputPaused_) {
        event->accept();
        return;
    }

    const QString committed = event->commitString();
    if (!committed.isEmpty()) {
        applyCommittedText(committed);
    }
    event->accept();
}

QVariant LiveTypingWidget::inputMethodQuery(Qt::InputMethodQuery query) const {
    if (query == Qt::ImEnabled) {
        return true;
    }
    return QWidget::inputMethodQuery(query);
}

void LiveTypingWidget::focusInEvent(QFocusEvent *event) {
    QWidget::focusInEvent(event);
    renderPrompt();
    updateStatusBanner();
}

void LiveTypingWidget::focusOutEvent(QFocusEvent *event) {
    QWidget::focusOutEvent(event);
    renderPrompt();
    updateStatusBanner();
}

void LiveTypingWidget::mousePressEvent(QMouseEvent *event) {
    setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(event);
}

void LiveTypingWidget::renderPrompt() {
    if (!attempt_.has_value()) {
        promptDisplay_->clear();
        canvas_->setState(QString(), {}, showCharacterFeedback_, hasFocus());
        return;
    }
    if (presentation_ != domain::TypingPresentation::Text) {
        canvas_->setState(currentPrompt_, attempt_->statuses(), showCharacterFeedback_, hasFocus());
    }
    const QPalette pal = palette();
    const auto tokens = theme::fromPalette(pal);

    const QColor correctFg = tokens.correct;
    const QColor incorrectFg = tokens.incorrect;
    const QColor incorrectBg = tokens.incorrectBackground;
    const QColor currentFg = pal.color(QPalette::HighlightedText);
    const QColor currentBg = pal.color(QPalette::Highlight);
    const QColor pendingFg = tokens.pending;

    // Keep room for about three lines at the current text size instead of a fixed 160 px.
    promptDisplay_->setMinimumHeight(promptDisplay_->fontMetrics().lineSpacing() * 3 + 32);

    // Enter and Tab are shown as visible symbols; both are one UTF-16 unit, so offsets still line up.
    QString displayText = currentPrompt_;
    displayText.replace(QLatin1Char('\n'), QChar(0x23CE));
    displayText.replace(QLatin1Char('\t'), QChar(0x21E5));
    promptDisplay_->setPlainText(displayText);

    const auto statuses = attempt_->statuses();
    QTextCursor cursor(promptDisplay_->document());
    cursor.beginEditBlock();

    const int docChars = currentPrompt_.size();
    const int statusCount = static_cast<int>(statuses.size());

    // Map code-point index to UTF-16 QString offset so multi-byte / non-BMP chars align.
    int utf16Pos = 0;
    for (int cpIdx = 0; cpIdx < statusCount && utf16Pos < docChars; ++cpIdx) {
        const int cpWidth = currentPrompt_.at(utf16Pos).isHighSurrogate() ? 2 : 1;
        cursor.setPosition(utf16Pos);
        cursor.setPosition(utf16Pos + cpWidth, QTextCursor::KeepAnchor);

        QTextCharFormat fmt;
        if (!showCharacterFeedback_) {
            cursor.setCharFormat(fmt);
            utf16Pos += cpWidth;
            continue;
        }
        switch (statuses[static_cast<std::size_t>(cpIdx)]) {
            case domain::CharacterStatus::Correct:
                fmt.setForeground(correctFg);
                fmt.setFontWeight(QFont::DemiBold);
                fmt.setFontUnderline(true);
                fmt.setUnderlineStyle(QTextCharFormat::SingleUnderline);
                break;
            case domain::CharacterStatus::Incorrect:
                fmt.setForeground(incorrectFg);
                fmt.setBackground(incorrectBg);
                fmt.setFontStrikeOut(true);
                fmt.setFontUnderline(true);
                fmt.setUnderlineStyle(QTextCharFormat::WaveUnderline);
                break;
            case domain::CharacterStatus::Current:
                fmt.setForeground(currentFg);
                fmt.setBackground(currentBg);
                fmt.setFontWeight(QFont::Bold);
                fmt.setFontUnderline(true);
                fmt.setUnderlineStyle(QTextCharFormat::DashUnderline);
                break;
            case domain::CharacterStatus::Pending:
                fmt.setForeground(pendingFg);
                break;
        }
        cursor.setCharFormat(fmt);
        utf16Pos += cpWidth;
    }

    cursor.endEditBlock();

    const QString borderColor = hasFocus()
                                    ? pal.color(QPalette::Highlight).name()
                                    : pal.color(QPalette::Mid).name();
    promptDisplay_->setStyleSheet(theme::shaped(
        QStringLiteral("QTextEdit { border: 2px solid %1; border-radius: 14px; padding: 10px; }")
            .arg(borderColor)));
}

void LiveTypingWidget::updateStatusBanner(const QString &notice) {
    if (!notice.isEmpty()) {
        statusBanner_->setText(notice);
        return;
    }
    if (!attempt_.has_value()) {
        statusBanner_->setText(QStringLiteral("No prompt loaded."));
        return;
    }
    if (inputPaused_) {
        statusBanner_->setText(QStringLiteral("Paused. Press Resume to continue this screen."));
        return;
    }
    if (idlePaused_) {
        statusBanner_->setText(QStringLiteral("Paused after 6 seconds · start typing to continue."));
        return;
    }
    if (attempt_->isComplete()) {
        statusBanner_->setText(
            QStringLiteral("Passage complete! Press Enter to try it again, or Tab to New prompt."));
        return;
    }
    if (!lastInputNotice_.isEmpty()) {
        statusBanner_->setText(lastInputNotice_);
        return;
    }
    if (!hasFocus()) {
        statusBanner_->setText(
            QStringLiteral("Use Tab to reach the passage area, then type. "
                           "Correct and incorrect keys are named here; Backspace corrects."));
        return;
    }
    statusBanner_->setText(
        QStringLiteral("Focused — type directly. Correct and incorrect keys are also named here; "
                       "Backspace corrects."));
}

void LiveTypingWidget::pauseIfIdle() {
    if (!attempt_.has_value() || inputPaused_ || attempt_->isComplete() ||
        attempt_->state() != domain::AttemptState::InProgress) {
        return;
    }
    idlePaused_ = attempt_->pause();
    if (idlePaused_) {
        updateStatusBanner();
        emit attemptUpdated();
    }
}

}  // namespace typing::ui
