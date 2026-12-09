#include "application/PracticeContentPool.h"
#include "ui/LiveTypingWidget.h"
#include "ui/PracticeView.h"

#include <QApplication>
#include <QKeyEvent>

#include <cassert>
#include <memory>
#include <vector>

using typing::application::PracticeContentPool;
using typing::domain::PracticeDifficulty;
using typing::domain::PracticePrompt;
using typing::ui::PracticeView;

namespace {

void sendKey(QWidget *target, Qt::Key key, const QString &text = {}) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
    QApplication::sendEvent(target, &event);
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

    auto *typing = view.typingWidget();
    assert(typing != nullptr);
    assert(typing->attempt().has_value());
    const std::string firstPrompt = typing->attempt()->promptUtf8();

    // Initial state.
    assert(!view.isSummaryVisible());
    assert(view.wpmText() == QStringLiteral("WPM: 0.0"));
    assert(view.accuracyText() == QStringLiteral("Accuracy: 0.0%"));
    assert(view.errorsText() == QStringLiteral("Errors: 0"));
    assert(view.timeText() == QStringLiteral("Time: 0.0s"));

    // Type one correct char and one wrong char -> live metrics update immediately.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    assert(view.accuracyText() == QStringLiteral("Accuracy: 100.0%"));
    assert(view.errorsText() == QStringLiteral("Errors: 0"));
    assert(!view.isSummaryVisible());

    sendKey(typing, Qt::Key_Z, QStringLiteral("z"));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.errorsText() == QStringLiteral("Errors: 1"));
    assert(view.accuracyText() == QStringLiteral("Accuracy: 50.0%"));
    assert(view.summaryText().contains(QStringLiteral("Accuracy: 50.0%")));
    assert(view.summaryText().contains(QStringLiteral("Current errors: 1")));

    // Retry resets state cleanly and hides summary while keeping the same prompt.
    view.restartPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(!typing->attempt()->isComplete());
    assert(typing->attempt()->promptUtf8() == firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(typing->attempt()->errorEvents() == 0);
    assert(view.errorsText() == QStringLiteral("Errors: 0"));
    assert(view.accuracyText() == QStringLiteral("Accuracy: 0.0%"));
    assert(view.timeText() == QStringLiteral("Time: 0.0s"));

    // Type perfectly and complete.
    sendKey(typing, Qt::Key_A, QString::fromStdString(firstPrompt.substr(0, 1)));
    sendKey(typing, Qt::Key_B, QString::fromStdString(firstPrompt.substr(1, 1)));
    assert(typing->attempt()->isComplete());
    assert(view.isSummaryVisible());
    assert(view.accuracyText() == QStringLiteral("Accuracy: 100.0%"));
    assert(view.errorsText() == QStringLiteral("Errors: 0"));

    // Load new prompt switches prompt and resets state cleanly.
    view.loadNextPrompt();
    assert(!view.isSummaryVisible());
    assert(typing->attempt().has_value());
    assert(typing->attempt()->promptUtf8() != firstPrompt);
    assert(typing->attempt()->typedLength() == 0);
    assert(view.errorsText() == QStringLiteral("Errors: 0"));
    assert(view.accuracyText() == QStringLiteral("Accuracy: 0.0%"));
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    testMetricsCompletionRetryAndNewPrompt();
    return 0;
}
