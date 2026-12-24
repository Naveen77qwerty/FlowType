// Plays the whole course the way a keyboard-only learner would, and checks every screen on the way.
//
// For each setup (normal, large text, small window) the test completes all lessons using key
// presses alone: it finds keys, types passages (failing each gated passage once first, then recovering with the
// keyboard), writes free responses with Ctrl+Enter, and moves on with Enter. On every new screen it checks that
//   - something actionable has keyboard focus, and it is not hidden below the fold of the page,
//   - no label or button is cut off,
//   - painted widgets are not squeezed below their minimum size.
// A screen the walker cannot leave counts as a failure too, so an unreachable lesson cannot go unnoticed.
#include "application/KeyboardLayout.h"
#include "application/LessonRunner.h"
#include "application/ProgressService.h"
#include "domain/Lesson.h"
#include "ui/LiveTypingWidget.h"
#include "ui/MainWindow.h"
#include "ui/TeachingView.h"

#include <QAbstractButton>
#include <QApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSet>
#include <QTest>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

using typing::application::KeyboardLayout;
using typing::application::ProgressService;
using typing::domain::LessonScreen;
using typing::domain::LessonScreenKind;
using typing::ui::LiveTypingWidget;
using typing::ui::TeachingView;

namespace {

struct Setup {
    const char *name;
    QSize window;
    int textSizePx;  // 0: the system's size
};

QWidget *keyTarget(MainWindow &window) {
    if (QWidget *focus = QApplication::focusWidget()) {
        return focus;
    }
    return &window;
}

/// Types one character the way a keyboard does (Enter, Tab and Space as keys, everything else as text).
void typeCharacter(MainWindow &window, char32_t c) {
    QWidget *target = keyTarget(window);
    if (c == U' ') {
        QTest::keyClick(target, Qt::Key_Space);
    } else if (c == U'\n') {
        QTest::keyClick(target, Qt::Key_Return);
    } else if (c == U'\t') {
        QTest::keyClick(target, Qt::Key_Tab);
    } else {
        QKeyEvent press(QEvent::KeyPress, Qt::Key_unknown, Qt::NoModifier, QString::fromUcs4(&c, 1));
        QApplication::sendEvent(target, &press);
    }
}

LiveTypingWidget *visibleTyping(MainWindow &window) {
    for (auto *typing : window.findChildren<LiveTypingWidget *>()) {
        if (typing->isVisible()) {
            return typing;
        }
    }
    return nullptr;
}

QString describe(const QWidget *w) {
    return QStringLiteral("%1#%2").arg(QString::fromLatin1(w->metaObject()->className()), w->objectName());
}

bool insideWindow(MainWindow &window, QWidget *w) {
    return window.rect().contains(QRect(w->mapTo(&window, QPoint(0, 0)), w->size()));
}

/// The offscreen platform sometimes drops window activation, which a desktop would not; without an active window Qt
/// keeps no keyboard focus at all.
void keepWindowActive(MainWindow &window) {
    if (!QApplication::activeWindow()) {
        window.activateWindow();
        // Deprecated, but activateWindow() alone does not bring activation back on the offscreen platform.
        QT_WARNING_PUSH
        QT_WARNING_DISABLE_DEPRECATED
        QApplication::setActiveWindow(&window);
        QT_WARNING_POP
        QApplication::processEvents();
    }
}

/// Everything wrong with the screen currently showing, one line each.
std::vector<std::string> auditScreen(MainWindow &window) {
    std::vector<std::string> problems;
    keepWindowActive(window);
    const auto report = [&problems](const QString &text) { problems.push_back(text.toStdString()); };

    QWidget *focus = QApplication::focusWidget();
    if (!focus) {
        report(QStringLiteral("nothing has keyboard focus (active window: %1, modal: %2)")
                   .arg(QApplication::activeWindow() ? describe(QApplication::activeWindow()) : QStringLiteral("none"),
                        QApplication::activeModalWidget() ? describe(QApplication::activeModalWidget())
                                                          : QStringLiteral("none")));
    } else if (!focus->isVisible() || !focus->isEnabled()) {
        report(QStringLiteral("focus is on a hidden or disabled widget %1").arg(describe(focus)));
    } else if (!insideWindow(window, focus)) {
        report(QStringLiteral("the focused widget %1 is below the fold of its page (at %2,%3 size %4x%5 in a %6x%7 window)")
                   .arg(describe(focus)).arg(focus->mapTo(&window, QPoint(0, 0)).x()).arg(focus->mapTo(&window, QPoint(0, 0)).y())
                   .arg(focus->width()).arg(focus->height()).arg(window.width()).arg(window.height()));
    }

    for (auto *label : window.findChildren<QLabel *>()) {
        if (!label->isVisible() || label->text().isEmpty() || label->width() < 2) {
            continue;
        }
        const QString text = label->text().simplified().left(50);
        if (!label->wordWrap()) {
            if (label->width() + 1 < label->sizeHint().width()) {
                report(QStringLiteral("label '%1' is cut off (%2px of %3px)")
                           .arg(text).arg(label->width()).arg(label->sizeHint().width()));
            }
        } else if (label->hasHeightForWidth() && label->height() + 1 < label->heightForWidth(label->width())) {
            report(QStringLiteral("label '%1' is cut off (%2px of %3px tall)")
                       .arg(text).arg(label->height()).arg(label->heightForWidth(label->width())));
        }
    }
    for (auto *button : window.findChildren<QAbstractButton *>()) {
        // Measure the text itself: a styled button's cached sizeHint can be stale. 16px covers border and padding.
        const int needed = QFontMetrics(button->font()).horizontalAdvance(QString(button->text()).remove(QLatin1Char('&'))) + 16;
        if (button->isVisible() && !button->text().isEmpty() && button->width() < needed) {
            report(QStringLiteral("button '%1' is cut off (%2px of %3px; font %4pt, pixel %5)")
                       .arg(button->text()).arg(button->width()).arg(needed)
                       .arg(button->font().pointSizeF()).arg(button->font().pixelSize()));
        }
    }
    for (auto *widget : window.findChildren<QWidget *>()) {
        const QString className = QString::fromLatin1(widget->metaObject()->className());
        if (!widget->isVisible() || !className.startsWith(QLatin1String("typing::ui::")) ||
            className.contains(QLatin1String("View"))) {
            continue;
        }
        const QSize minimum = widget->minimumSizeHint();
        if (minimum.isValid() && (widget->width() + 2 < minimum.width() || widget->height() + 2 < minimum.height())) {
            report(QStringLiteral("%1 is squeezed to %2x%3, below its minimum %4x%5")
                       .arg(className).arg(widget->width()).arg(widget->height())
                       .arg(minimum.width()).arg(minimum.height()));
        }
    }
    return problems;
}

/// Pixels whose channels differ by more than anti-aliasing could explain: the app is monochrome, so there must be none.
int colouredPixels(const QImage &image) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            count += std::max({c.red(), c.green(), c.blue()}) - std::min({c.red(), c.green(), c.blue()}) > 24 ? 1 : 0;
        }
    }
    return count;
}

/// Plays every lesson. Returns the problems found, each prefixed with the screen it was found on.
std::vector<std::string> walkCourse(const Setup &setup, std::size_t &screensChecked, std::size_t &lessonsFinished,
                                    std::size_t &lessonCount) {
    std::vector<std::string> problems;
    auto service = std::make_shared<ProgressService>(nullptr);
    typing::domain::ProfilePreferences preferences = service->profile().preferences();
    preferences.textSizePx = setup.textSizePx;
    (void)service->updatePreferences(preferences);

    MainWindow window(nullptr, service, 0);
    window.resize(setup.window);
    window.show();
    window.activateWindow();
    (void)QTest::qWaitForWindowActive(&window);
    QApplication::processEvents();
    // Only layout, visibility and focus are judged, not pixels, so skip painting: it dominates the run time.
    window.setUpdatesEnabled(false);

    auto *teaching = window.findChild<TeachingView *>();
    const auto &runner = teaching->runner();
    lessonCount = runner.availableLessons().size();
    QTest::keyClick(&window, Qt::Key_L);
    QTest::keyClick(&window, Qt::Key_Return);

    QSet<QString> failedOnce;
    QSet<QString> pictured;
    QString lastKey;
    int sameKey = 0;
    const KeyboardLayout &layout = KeyboardLayout::usQwerty();

    for (int step = 0; step < 200000 && lessonsFinished < lessonCount; ++step) {
        QApplication::processEvents();
        QApplication::processEvents();  // deferred work (scrolling focus into view) runs on the second pass
        keepWindowActive(window);

        const LessonScreen *screen = runner.currentScreen();
        QString key;
        if (teaching->isCoursePageVisible()) {
            key = QStringLiteral("course");
        } else if (teaching->isCompletionPageVisible()) {
            key = QStringLiteral("done:%1").arg(QString::fromStdString(runner.currentLesson()->id));
        } else if (screen) {
            key = QStringLiteral("%1/%2").arg(QString::fromStdString(runner.currentLesson()->id))
                      .arg(runner.currentScreenIndex() + 1);
            if (!visibleTyping(window) && screen->kind != LessonScreenKind::Instruction &&
                screen->kind != LessonScreenKind::Reflection && screen->kind != LessonScreenKind::FreeResponse) {
                key += QStringLiteral(":result");
            }
        }

        if (key != lastKey) {
            lastKey = key;
            sameKey = 0;
            ++screensChecked;
            QTest::qWait(10);  // let a freshly shown screen finish its layout before it is judged
            for (const std::string &problem : auditScreen(window)) {
                problems.push_back(std::string(setup.name) + " · " + key.toStdString() + ": " + problem);
            }
            // One picture per kind of screen (not per lesson) must hold no colour at all.
            const QString shape = teaching->isCoursePageVisible() || teaching->isCompletionPageVisible() || !screen
                ? key.left(key.indexOf(QLatin1Char(':')) < 0 ? 4 : key.indexOf(QLatin1Char(':')))
                : QStringLiteral("%1/%2/%3").arg(static_cast<int>(screen->kind)).arg(static_cast<int>(screen->presentation))
                      .arg(key.endsWith(QLatin1String(":result")) ? QStringLiteral("result") : QStringLiteral("play"));
            if (!pictured.contains(shape)) {
                pictured.insert(shape);
                window.setUpdatesEnabled(true);  // painting is off for speed; these few pictures need it
                const int coloured = colouredPixels(window.grab().toImage());
                window.setUpdatesEnabled(false);
                if (coloured > 0) {
                    problems.push_back(std::string(setup.name) + " · " + key.toStdString() + ": " +
                                       std::to_string(coloured) + " coloured pixels in a monochrome app");
                }
            }
        }
        if (++sameKey > 12) {
            LiveTypingWidget *typing = visibleTyping(window);
            problems.push_back(std::string(setup.name) + " · " + key.toStdString() + ": the walker cannot leave this screen (focus " +
                               (QApplication::focusWidget() ? describe(QApplication::focusWidget()).toStdString() : std::string("none")) +
                               ", typing " + (typing ? "visible, expected U+" + std::to_string(static_cast<unsigned>(typing->currentExpected())) : std::string("hidden")) + ")");
            break;
        }

        if (key == QLatin1String("course")) {
            QTest::keyClick(keyTarget(window), Qt::Key_Return);
        } else if (key.startsWith(QLatin1String("done:"))) {
            ++lessonsFinished;
            if (lessonsFinished < lessonCount) {
                QTest::keyClick(keyTarget(window), Qt::Key_Return);  // "Next lesson" has focus
            }
        } else if (screen->kind == LessonScreenKind::Instruction && !screen->targetKey.empty() && sameKey == 1 &&
                   !key.endsWith(QLatin1String(":result"))) {
            char32_t c = 0;
            for (const auto &k : layout.keys()) {
                if (k.id == screen->targetKey) {
                    c = screen->targetShifted ? k.shifted : k.base;
                }
            }
            typeCharacter(window, c);
        } else if (screen->kind == LessonScreenKind::FreeResponse && qobject_cast<QPlainTextEdit *>(QApplication::focusWidget())) {
            for (int i = 0; i < screen->minimumWords; ++i) {
                for (QChar ch : QStringLiteral("word ")) {
                    typeCharacter(window, ch.unicode());
                }
            }
            QTest::keyClick(keyTarget(window), Qt::Key_Return, Qt::ControlModifier);
        } else if (LiveTypingWidget *typing = visibleTyping(window)) {
            // Fail each passage once, then type it properly; a passage that is not gated just completes.
            const bool failThisTime = !failedOnce.contains(key);
            failedOnce.insert(key);
            for (int i = 0; i < 4000 && typing->currentExpected() != 0; ++i) {
                const char32_t expected = typing->currentExpected();
                typeCharacter(window, failThisTime ? (expected == U'z' ? U'q' : U'z') : expected);
            }
        } else {
            QTest::keyClick(keyTarget(window), Qt::Key_Return);  // Continue / Restart screen / Next lesson
        }
    }
    return problems;
}

}  // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    const Setup setups[] = {
        {"normal", QSize(1280, 820), 0},
        {"large text", QSize(1280, 820), 24},
        {"small window", QSize(1024, 640), 0},
    };
    bool ok = true;
    for (const Setup &setup : setups) {
        QElapsedTimer clock;
        clock.start();
        std::size_t screens = 0;
        std::size_t lessons = 0;
        std::size_t lessonCount = 0;
        const auto problems = walkCourse(setup, screens, lessons, lessonCount);
        std::fprintf(stderr, "%s: %zu of %zu lessons finished, %zu screens checked, %zu problems (%lld ms)\n", setup.name,
                     lessons, lessonCount, screens, problems.size(), static_cast<long long>(clock.elapsed()));
        for (const std::string &problem : problems) {
            std::fprintf(stderr, "  %s\n", problem.c_str());
        }
        ok = ok && problems.empty() && lessons == lessonCount && lessonCount > 0;
    }
    return ok ? 0 : 1;
}
