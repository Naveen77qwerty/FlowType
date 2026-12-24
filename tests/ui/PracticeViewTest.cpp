#include "application/PracticeContentPool.h"
#include "application/LessonRepository.h"
#include "application/ProgressService.h"
#include "ui/LiveTypingWidget.h"
#include "ui/PracticeView.h"

#include <QApplication>
#include <QComboBox>
#include <QGroupBox>
#include <QKeyEvent>
#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalSpy>
#include <QTextDocumentFragment>
#include <QTimer>

#include <algorithm>
#include <cassert>
#include <memory>
#include <set>
#include <utility>
#include <vector>

using typing::application::PracticeContentPool;
using typing::application::LessonRepository;
using typing::application::ProgressService;
using typing::domain::PracticeDifficulty;
using typing::domain::Lesson;
using typing::domain::PracticePrompt;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::ui::PracticeView;

namespace {

class MemoryLessonRepository final : public LessonRepository {
public:
    explicit MemoryLessonRepository(std::vector<Lesson> lessons) : lessons_(std::move(lessons)) {}
    const std::vector<Lesson>& lessons() const noexcept override { return lessons_; }

private:
    std::vector<Lesson> lessons_;
};

void sendKey(QWidget *target, Qt::Key key, const QString &text = {}) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
    QApplication::sendEvent(target, &event);
}

void typeWholePassage(PracticeView &view) {
    const QString text = QString::fromStdString(view.typingWidget()->attempt()->promptUtf8());
    for (QChar character : text) {
        QKeyEvent event(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, QString(character));
        QApplication::sendEvent(view.typingWidget(), &event);
    }
}

void answerNextDialog(QMessageBox::StandardButton which) {
    QTimer::singleShot(0, [which]() {
        auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        assert(box != nullptr);
        box->button(which)->click();
    });
}

QString metaText(PracticeView &view) {
    return view.findChild<QLabel *>(QStringLiteral("practicePromptMeta"))->text();
}

void testMetricsCompletionRetryAndNewPrompt() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{
            {"p1", "everyday", PracticeDifficulty::Easy, "ab"},
            {"p2", "everyday", PracticeDifficulty::Easy, "cd"},
        },
        1ULL);

    PracticeView view(pool);
    view.show();
    view.setSource(PracticeView::Source::Classic);

    auto *typing = view.typingWidget();
    assert(typing != nullptr);
    assert(typing->attempt().has_value());
    const std::string firstPrompt = typing->attempt()->promptUtf8();
    assert(firstPrompt == "ab" || firstPrompt == "cd");

    // Initial state.
    assert(!view.isSummaryVisible());
    assert(view.wpmText() == QStringLiteral("0.0 WPM"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.timeText() == QStringLiteral("0.0s"));

    // Type one correct char and one wrong char -> live metrics update immediately.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    assert(view.accuracyText() == QStringLiteral("100.0%"));
    assert(view.errorsText() == QStringLiteral("0"));
    assert(!view.isSummaryVisible());

    sendKey(typing, Qt::Key_Z, QStringLiteral("z"));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.errorsText() == QStringLiteral("1"));
    assert(view.accuracyText() == QStringLiteral("50.0%"));
    assert(view.summaryText().contains(QStringLiteral("50.0% accuracy")));
    assert(view.summaryText().contains(QStringLiteral("1 of 2 characters right")));
    assert(view.summaryText().contains(QStringLiteral("1 slip, 0 fixed")));

    // Retry resets state cleanly and hides summary while keeping the same prompt.
    view.restartPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(!typing->attempt()->isComplete());
    assert(typing->attempt()->promptUtf8() == firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(typing->attempt()->errorEvents() == 0);
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
    assert(view.timeText() == QStringLiteral("0.0s"));

    // Type perfectly and complete.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    sendKey(typing, Qt::Key_B, QString::fromStdString(firstPrompt.substr(1, 1)));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.accuracyText() == QStringLiteral("100.0%"));
    assert(view.errorsText() == QStringLiteral("0"));

    // Load new prompt switches prompt and resets state cleanly.
    view.loadNextPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(typing->attempt()->promptUtf8() != firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(view.errorsText() == QStringLiteral("0"));
    assert(view.accuracyText() == QStringLiteral("0.0%"));
}

// Practice opens on fresh sentences: every passage is new, a topic and a level can be chosen, and the line under the
// choices says what the passage is.
void testFreshSentencesAreNewEveryTime() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "ab"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    assert(view.source() == PracticeView::Source::Sentences);
    auto *topics = view.findChild<QComboBox *>(QStringLiteral("practiceCategoryCombo"));
    assert(topics != nullptr && topics->findData(QStringLiteral("food")) >= 0 && topics->findData(QStringLiteral("sport")) >= 0);
    std::set<std::string> passages;
    for (int i = 0; i < 25; ++i) {
        const std::string passage = view.typingWidget()->attempt()->promptUtf8();
        assert(passage.size() >= 60);
        assert(passages.insert(passage).second);
        view.loadNextPrompt();
    }
    topics->setCurrentIndex(topics->findData(QStringLiteral("food")));
    assert(metaText(view).contains(QStringLiteral("Food")));
    auto *levels = view.findChild<QComboBox *>(QStringLiteral("practiceDifficultyCombo"));
    levels->setCurrentIndex(levels->findData(static_cast<int>(PracticeDifficulty::Hard)));
    assert(metaText(view).contains(QStringLiteral("Hard")));
    assert(!view.isAdaptiveDrillVisible());  // the "Why this drill" card is only for weak-spot drills

    // Classic passages offer the repository's own topics.
    levels->setCurrentIndex(levels->findData(-1));
    view.setSource(PracticeView::Source::Classic);
    assert(topics->findData(QStringLiteral("food")) < 0 && topics->findData(QStringLiteral("everyday")) >= 0);
    assert(view.typingWidget()->attempt()->promptUtf8() == "ab");
}

// Leaving a half-typed passage for another source asks first; cancelling keeps the passage and the source.
void testSwitchingSourceMidPassageAsksFirst() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "ab"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    const std::string passage = view.typingWidget()->attempt()->promptUtf8();
    sendKey(view.typingWidget(), Qt::Key_unknown, QString(QChar(passage.front())));
    answerNextDialog(QMessageBox::Cancel);
    view.setSource(PracticeView::Source::Classic);
    assert(view.source() == PracticeView::Source::Sentences);
    assert(view.findChild<QComboBox *>(QStringLiteral("practiceSourceCombo"))->currentData().toInt() ==
           static_cast<int>(PracticeView::Source::Sentences));
    assert(view.typingWidget()->attempt()->promptUtf8() == passage);
}

// Before the skill model knows enough, "My weak spots" falls back to the curated prompt covering the keys missed most,
// says so, and saves the result as a drill.
void testWeakSpotsFallsBackToCuratedPromptsAndSaves() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{
            {"focused", "everyday", PracticeDifficulty::Easy, "a safe path"},
            {"regular", "everyday", PracticeDifficulty::Easy, "calm day"},
        },
        23ULL);
    auto progress = std::make_shared<ProgressService>(nullptr);
    TestResult prior;
    prior.mode = SessionMode::Practice;
    prior.keyErrors.push_back({"a", 8, 4, 0, 1});
    assert(progress->recordResult(std::move(prior)).ok);
    assert(progress->recordLessonCompletion("home", 90.0).ok);

    Lesson home;
    home.id = "home";
    home.targetKeys = {"s"};
    auto lessons = std::make_shared<MemoryLessonRepository>(std::vector<Lesson>{home});
    PracticeView view(content, progress, lessons);
    view.show();
    view.setSource(PracticeView::Source::WeakSpots);
    assert(view.isAdaptiveDrillVisible());
    assert(view.adaptiveDrillText().contains(QStringLiteral("Focus on a")));
    assert(view.adaptiveDrillText().contains(QStringLiteral("learned keys: s")));
    assert(view.typingWidget()->attempt()->promptUtf8() == "a safe path");

    typeWholePassage(view);
    assert(view.typingWidget()->attempt()->isComplete());
    assert(progress->profile().history().back().contextId == "adaptive:focused");
    assert(!progress->profile().history().back().keyErrors.empty());
    assert(progress->profile().skills().sessions() == 1);  // the attempt also taught the skill model
    assert(!view.findChild<QPushButton *>(QStringLiteral("summaryWeakSpotsButton"))->isVisible());

    view.findChild<QPushButton *>(QStringLiteral("summaryNewPromptButton"))->click();  // the next drill
    assert(view.typingWidget()->attempt()->promptUtf8() == "calm day");
}

// Once the skill model has enough evidence, the drill is written around the learner's weakness: the card says what
// was found and how to work on it, and the results compare each focus target with how it stood before.
void testWeakSpotsDrillIsWrittenAndExplained() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"regular", "everyday", PracticeDifficulty::Easy, "calm day"}}, 31ULL);
    auto progress = std::make_shared<ProgressService>(nullptr);
    typing::domain::AttemptObservations seen;
    seen.keys = {{"a", 40, 1, 0, 0.0, 0}, {"s", 40, 1, 0, 0.0, 0}, {"d", 40, 1, 0, 0.0, 0}, {"e", 40, 1, 0, 0.0, 0},
                 {"t", 40, 1, 0, 0.0, 0}, {"k", 40, 12, 0, 0.0, 0}, {"space", 40, 0, 0, 0.0, 0}};
    for (int i = 0; i < 3; ++i) {
        assert(progress->recordObservations(seen).ok);
    }
    PracticeView view(content, progress, std::make_shared<MemoryLessonRepository>(std::vector<Lesson>{}));
    view.show();
    view.setSource(PracticeView::Source::WeakSpots);
    const QString card = view.adaptiveDrillText();
    assert(card.contains(QStringLiteral("missed")) && card.contains(QStringLiteral("%")));
    assert(card.contains(QStringLiteral("right middle finger")));  // the tip for k
    const std::string passage = view.typingWidget()->attempt()->promptUtf8();
    assert(passage != "calm day" && passage.size() > 60);
    assert(std::count(passage.begin(), passage.end(), 'k') >= 6);
    assert(metaText(view).contains(QStringLiteral("Drill")));

    // When it is done, each focus target says how it went where it sits: the chip gives before and now, the card
    // the counts. The results column keeps to the run itself.
    typeWholePassage(view);
    auto *box = view.findChild<QGroupBox *>(QStringLiteral("adaptiveDrillBox"));
    auto *kChip = box->findChildren<QPushButton *>(QStringLiteral("adaptiveFocusChip")).front();
    assert(box->title() == QStringLiteral("How the drill went"));
    assert(kChip->text().startsWith(QStringLiteral("k \u00B7 ")) && kChip->text().endsWith(QStringLiteral("\u2192 0%")));
    assert(view.adaptiveDrillText().contains(QStringLiteral("This drill: no slips in")));
    assert(!view.summaryText().contains(QStringLiteral("no slips in")));

    // Again puts the drill back as it was before the run.
    view.findChild<QPushButton *>(QStringLiteral("summaryRetryButton"))->click();
    assert(box->title() == QStringLiteral("Why this drill") && kChip->text().contains(QStringLiteral("missed")));
    assert(!view.adaptiveDrillText().contains(QStringLiteral("This drill:")));
}

// The drill's "why" sits over the passage, as wide as it, not squeezed into the narrow side column, where three tips
// made a long ribbon of text: a chip per focus target ("k · missed 30%"), the clearest weakness first, and under them
// what was found and how to work on it, for one target at a time. A slip on a focus key brings up that key's tip.
void testDrillCardSpansThePassage() {
    auto content = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"regular", "everyday", PracticeDifficulty::Easy, "calm day"}}, 31ULL);
    auto progress = std::make_shared<ProgressService>(nullptr);
    typing::domain::AttemptObservations seen;
    seen.keys = {{"a", 40, 1, 0, 0.0, 0}, {"s", 40, 1, 0, 0.0, 0}, {"d", 40, 1, 0, 0.0, 0}, {"e", 40, 1, 0, 0.0, 0},
                 {"t", 40, 1, 0, 0.0, 0}, {"k", 40, 16, 0, 0.0, 0}, {"p", 40, 8, 0, 0.0, 0},
                 {"space", 40, 0, 0, 0.0, 0}};
    for (int i = 0; i < 3; ++i) {
        assert(progress->recordObservations(seen).ok);
    }
    PracticeView view(content, progress, std::make_shared<MemoryLessonRepository>(std::vector<Lesson>{}));
    view.resize(1400, 900);
    view.show();
    view.setSource(PracticeView::Source::WeakSpots);
    QApplication::processEvents();

    auto *box = view.findChild<QGroupBox *>(QStringLiteral("adaptiveDrillBox"));
    const QList<QPushButton *> chips = box->findChildren<QPushButton *>(QStringLiteral("adaptiveFocusChip"));
    assert(chips.size() >= 2);
    for (QPushButton *chip : chips) {
        assert(chip->isVisible() && chip->isCheckable() && chip->y() == chips.front()->y());  // one row
    }
    const auto targetOf = [](const QPushButton *chip) { return chip->text().section(QStringLiteral(" \u00B7 "), 0, 0); };
    assert(targetOf(chips.front()) == QStringLiteral("k"));  // missed most: first, and shown
    assert(chips.front()->text().contains(QStringLiteral("missed")));
    auto *detail = box->findChild<QLabel *>(QStringLiteral("adaptiveFocusDetail"));
    const auto shown = [detail]() { return QTextDocumentFragment::fromHtml(detail->text()).toPlainText(); };
    assert(chips.front()->isChecked() && detail->isVisible() && shown().startsWith(QStringLiteral("k")));
    assert(shown().contains(QStringLiteral("right middle finger")));

    QWidget *typing = view.typingWidget();
    assert(box->width() >= typing->width() * 9 / 10);
    assert(box->mapTo(&view, QPoint()).y() < typing->mapTo(&view, QPoint()).y());

    // Choosing a chip shows that target.
    chips[1]->click();
    assert(chips[1]->isChecked() && !chips.front()->isChecked());
    assert(shown().startsWith(targetOf(chips[1])));

    // A slip on k, while p is shown, brings k's tip back.
    const QString passage = QString::fromStdString(view.typingWidget()->attempt()->promptUtf8());
    const qsizetype firstK = passage.indexOf(QLatin1Char('k'), 0, Qt::CaseInsensitive);
    assert(firstK >= 0);
    for (qsizetype i = 0; i <= firstK; ++i) {
        const QString text = i == firstK ? QStringLiteral("z") : QString(passage[i]);
        QKeyEvent key(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, text);
        QApplication::sendEvent(typing, &key);
    }
    assert(chips.front()->isChecked() && shown().startsWith(QStringLiteral("k")));

    // Every target's finding and tip stay readable in one piece, for a screen reader and for the tests.
    for (const QPushButton *chip : chips) {
        assert(view.adaptiveDrillText().contains(targetOf(chip)));
    }

    // A new drill (leaving the half-typed one) does not pile new chips on the old.
    answerNextDialog(QMessageBox::Discard);
    view.setSource(PracticeView::Source::WeakSpots);
    assert(box->findChildren<QPushButton *>(QStringLiteral("adaptiveFocusChip")).size() == chips.size());
}

// From any finished passage, one click turns to a drill on the learner's weak spots.
void testResultsOfferADrillOnWeakSpots() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "ab"}}, 1ULL);
    PracticeView view(pool, std::make_shared<ProgressService>(nullptr));
    view.show();
    view.setSource(PracticeView::Source::Classic);
    typeWholePassage(view);
    auto *weakSpots = view.findChild<QPushButton *>(QStringLiteral("summaryWeakSpotsButton"));
    assert(view.isSummaryVisible() && weakSpots->isVisible());
    weakSpots->click();
    assert(view.source() == PracticeView::Source::WeakSpots && view.isAdaptiveDrillVisible());
}

}  // namespace

/// The keyboard settings link asks the window for settings and pauses the passage, so time in settings is not
/// counted; coming back to the view carries on.
void testKeyboardSettingsLinkPausesThePassageUntilShownAgain() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "abcd"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    auto *typing = view.typingWidget();
    QKeyEvent key(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QApplication::sendEvent(typing, &key);
    assert(typing->attempt()->state() == typing::domain::AttemptState::InProgress);

    auto *allSettings = view.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"));
    assert(allSettings != nullptr);
    QSignalSpy asked(&view, &PracticeView::settingsRequested);
    allSettings->trigger();  // "All settings..." in the keyboard's quick settings
    assert(asked.count() == 1);
    assert(typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::Paused);

    view.hide();
    view.show();  // back from settings
    assert(!typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::InProgress);

    // Before the first keystroke the passage is held too (no typing behind the settings page), and freed on return.
    PracticeView idle(pool);
    idle.show();
    QSignalSpy askedIdle(&idle, &PracticeView::settingsRequested);
    idle.findChild<QAction *>(QStringLiteral("keyboardAllSettingsAction"))->trigger();
    assert(askedIdle.count() == 1 && idle.typingWidget()->isPaused());
    idle.hide();
    idle.show();
    assert(!idle.typingWidget()->isPaused());
}

/// Picking a layout in the quick settings is passed on, and the passage carries on: nothing is paused or reset.
void testQuickSettingsLayoutChoiceKeepsThePassage() {
    auto pool = std::make_shared<PracticeContentPool>(
        std::vector<PracticePrompt>{{"p1", "everyday", PracticeDifficulty::Easy, "abcd"}}, 1ULL);
    PracticeView view(pool);
    view.show();
    auto *typing = view.typingWidget();
    QKeyEvent key(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("a"));
    QApplication::sendEvent(typing, &key);
    QSignalSpy chosen(&view, &PracticeView::layoutChosen);
    QAction *spanish = nullptr;
    for (QAction *entry : view.findChild<QMenu *>(QStringLiteral("keyboardQuickMenu"))->actions()) {
        if (entry->data().toString() == QStringLiteral("es")) {
            spanish = entry;
        }
    }
    assert(spanish != nullptr);
    spanish->trigger();
    assert(chosen.count() == 1 && chosen.at(0).at(0).toString() == QStringLiteral("es"));
    assert(!typing->isPaused() && typing->attempt()->state() == typing::domain::AttemptState::InProgress);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testKeyboardSettingsLinkPausesThePassageUntilShownAgain();
    testQuickSettingsLayoutChoiceKeepsThePassage();
    testMetricsCompletionRetryAndNewPrompt();
    testFreshSentencesAreNewEveryTime();
    testSwitchingSourceMidPassageAsksFirst();
    testWeakSpotsFallsBackToCuratedPromptsAndSaves();
    testWeakSpotsDrillIsWrittenAndExplained();
    testDrillCardSpansThePassage();
    testResultsOfferADrillOnWeakSpots();
    return 0;
}
