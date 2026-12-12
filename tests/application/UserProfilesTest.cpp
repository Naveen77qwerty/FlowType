#include "application/ProgressService.h"
#include "application/UserStats.h"
#include "infrastructure/JsonProgressRepository.h"
#include "infrastructure/JsonUserDirectory.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <cassert>
#include <memory>
#include <string>
#include <vector>

using typing::application::LessonStanding;
using typing::application::ProgressService;
using typing::application::summarizeUser;
using typing::domain::Lesson;
using typing::domain::TestResult;
using typing::domain::UserProfile;
using typing::infrastructure::JsonProgressRepository;
using typing::infrastructure::JsonUserDirectory;

namespace {

std::vector<Lesson> course() {
    std::vector<Lesson> lessons(3);
    for (int i = 0; i < 3; ++i) {
        lessons[static_cast<std::size_t>(i)].id = "lesson-" + std::to_string(i + 1);
        lessons[static_cast<std::size_t>(i)].title = "Title " + std::to_string(i + 1);
        lessons[static_cast<std::size_t>(i)].order = i + 1;
    }
    return lessons;
}

TestResult result(double wpm, double accuracy) {
    TestResult r;
    r.wpm = wpm;
    r.accuracy = accuracy;
    return r;
}

std::shared_ptr<ProgressService> serviceIn(const QTemporaryDir &dir) {
    return ProgressService::forUsers(std::make_shared<JsonUserDirectory>(dir.path().toStdString()));
}

void testStatsShowWpmAccuracyAndLessonStanding() {
    const std::vector<Lesson> lessons = course();
    UserProfile profile("Alex");

    auto stats = summarizeUser(profile, lessons);
    assert(stats.lessonStanding == LessonStanding::NotStarted);
    assert(stats.attempts == 0);

    profile.addResult(result(40.0, 90.0));
    profile.addResult(result(50.0, 100.0));
    profile.recordLessonCompletion("lesson-1", 95.0);
    stats = summarizeUser(profile, lessons);
    assert(stats.attempts == 2);
    assert(stats.averageWpm == 45.0);
    assert(stats.averageAccuracy == 95.0);
    assert(stats.lessonStanding == LessonStanding::InProgress);
    assert(stats.lessonOrder == 2 && stats.lessonTitle == "Title 2");

    profile.recordLessonCompletion("lesson-2", 95.0);
    profile.recordLessonCompletion("lesson-3", 95.0);
    assert(summarizeUser(profile, lessons).lessonStanding == LessonStanding::Completed);

    // Only the first unfinished lesson counts, even when a later one was finished.
    UserProfile skipped("Sam");
    skipped.recordLessonCompletion("lesson-2", 95.0);
    stats = summarizeUser(skipped, lessons);
    assert(stats.lessonStanding == LessonStanding::InProgress && stats.lessonOrder == 1);

    assert(summarizeUser(profile, {}).lessonStanding == LessonStanding::NotStarted);
}

void testUsersKeepSeparateProgressAndSurviveRestart() {
    QTemporaryDir dir;
    assert(dir.isValid());

    // Progress saved before there were several users belongs to the first one.
    {
        ProgressService legacy(std::make_shared<JsonProgressRepository>(dir.filePath(QStringLiteral("progress.json")).toStdString()));
        assert(legacy.recordResult(result(30.0, 80.0)).ok);
    }

    auto service = serviceIn(dir);
    assert(service->userCount() == 1);
    assert(service->profile().totalAttempts() == 1);

    assert(service->addUser("  Alex ").ok);
    assert(service->userCount() == 2 && service->activeUserIndex() == 1);
    assert(service->profile().displayName() == "Alex");
    assert(service->profile().totalAttempts() == 0);
    assert(service->recordResult(result(60.0, 99.0)).ok);
    assert(service->recordLessonCompletion("lesson-1", 97.0).ok);

    assert(service->switchUser(0).ok);
    assert(service->profile().totalAttempts() == 1);
    assert(!service->profile().hasCompletedLesson("lesson-1"));
    assert(service->recordResult(result(34.0, 90.0)).ok);

    // A new service reads everything back, and remembers who was active.
    auto restarted = serviceIn(dir);
    assert(restarted->lastWarning().empty());
    assert(restarted->userCount() == 2 && restarted->activeUserIndex() == 0);
    assert(restarted->userProfile(0).totalAttempts() == 2);
    assert(restarted->userProfile(1).displayName() == "Alex");
    assert(restarted->userProfile(1).totalAttempts() == 1);
    assert(restarted->userProfile(1).hasCompletedLesson("lesson-1"));
    assert(!restarted->userProfile(0).hasCompletedLesson("lesson-1"));
}

void testAddUserRejectsBlankAndDuplicateNames() {
    QTemporaryDir dir;
    assert(dir.isValid());
    auto service = serviceIn(dir);

    assert(!service->addUser("").ok);
    assert(!service->addUser("   ").ok);
    assert(!service->addUser("learner").ok);  // the first user is called Learner; names differ by case only
    assert(service->addUser("Alex").ok);
    assert(!service->addUser("ALEX").ok);
    assert(service->userCount() == 2);
    assert(service->activeUserIndex() == 1);  // a rejected add changes nothing
    assert(!service->switchUser(5).ok);
    assert(service->activeUserIndex() == 1);
}

void testServiceWithoutDirectoryHasOneUser() {
    ProgressService service(nullptr);
    assert(service.userCount() == 1);
    assert(!service.addUser("Alex").ok);
    assert(service.userCount() == 1);
}

void testUnreadableUserListFallsBackToFirstUser() {
    QTemporaryDir dir;
    assert(dir.isValid());
    const QString usersFile = dir.filePath(QStringLiteral("users.json"));

    QFile broken(usersFile);
    assert(broken.open(QIODevice::WriteOnly));
    broken.write("{ not json");
    broken.close();
    auto roster = JsonUserDirectory(dir.path().toStdString()).load();
    assert(roster.ids == std::vector<std::string>{"default"});
    assert(!roster.warning.empty());

    // Ids become file names: anything that could leave the folder is dropped, an unknown active user falls back.
    QFile odd(usersFile);
    assert(odd.open(QIODevice::WriteOnly | QIODevice::Truncate));
    odd.write(R"({"schemaVersion":1,"activeUser":"gone","users":["../evil","default","user-2","user-2","A b"]})");
    odd.close();
    roster = JsonUserDirectory(dir.path().toStdString()).load();
    assert((roster.ids == std::vector<std::string>{"default", "user-2"}));
    assert(roster.activeId == "default");
    assert(roster.warning.empty());
}

}  // namespace

int main() {
    testStatsShowWpmAccuracyAndLessonStanding();
    testUsersKeepSeparateProgressAndSurviveRestart();
    testAddUserRejectsBlankAndDuplicateNames();
    testServiceWithoutDirectoryHasOneUser();
    testUnreadableUserListFallsBackToFirstUser();
    return 0;
}
