#include "application/ProgressService.h"
#include "infrastructure/JsonProgressRepository.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <cassert>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>

using typing::application::ProgressLoadStatus;
using typing::domain::AttemptObservations;
using typing::domain::SkillTargetKind;
using typing::application::ProgressService;
using typing::domain::ProfilePreferences;
using typing::domain::SessionMode;
using typing::domain::TestResult;
using typing::domain::UserProfile;
using typing::infrastructure::JsonProgressRepository;

namespace {

void testRoundTripAndClear() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const std::string filePath = tempDir.filePath(QStringLiteral("nested/progress.json")).toStdString();

    auto repo = std::make_shared<JsonProgressRepository>(filePath);

    // Absent file on first load.
    const auto initialLoad = repo->load();
    assert(initialLoad.status == ProgressLoadStatus::NotFound);
    assert(initialLoad.profile.totalAttempts() == 0);
    assert(initialLoad.warningMessage.empty());

    ProgressService service(repo);
    ProfilePreferences prefs;
    prefs.preferredCategory = "nature";
    prefs.preferredDifficulty = "easy";
    prefs.fontFamily = "Atkinson Hyperlegible";
    prefs.keyboardLayout = "es";
    prefs.colorScheme = "color";
    prefs.appearance = "dark";
    prefs.accentColor = "#a1b2c3";
    prefs.cornerStyle = "square";
    prefs.density = "compact";
    prefs.fingerAccents = {"#112233", "", "#abcdef", "", "#000000"};
    prefs.customFontFiles = {"/home/learner/fonts/Atkinson.ttf", "/home/learner/fonts/Other.otf"};
    prefs.unlockAllLessons = true;
    assert(service.updatePreferences(prefs).ok);

    TestResult r1;
    r1.id = "res-1";
    r1.mode = SessionMode::Practice;
    r1.contextId = "easy-nature-01";
    r1.wpm = 52.5;
    r1.accuracy = 96.0;
    r1.durationSeconds = 18.4;
    r1.promptLength = 80;
    r1.typedLength = 80;
    r1.correctCharacters = 77;
    r1.incorrectCharacters = 3;
    r1.errorEvents = 4;
    r1.keyErrors = {{"a", 5, 2, 1, 1, {{"x", 2, 1}}}, {"space", 2, 0, 0, 0}};
    assert(service.recordResult(r1).ok);
    const auto lessonAttempt1 = std::chrono::system_clock::time_point(std::chrono::seconds(10));
    const auto lessonAttempt2 = std::chrono::system_clock::time_point(std::chrono::seconds(20));
    assert(service.recordLessonCompletion("home-row", 94.0, lessonAttempt1).ok);
    assert(service.recordLessonCompletion("home-row", 88.0, lessonAttempt2).ok);

    // Reload from disk in a new repository instance.
    auto repoReloaded = std::make_shared<JsonProgressRepository>(filePath);
    const auto reloaded = repoReloaded->load();
    assert(reloaded.status == ProgressLoadStatus::Loaded);
    assert(reloaded.warningMessage.empty());
    assert(reloaded.profile.preferences().preferredCategory == "nature");
    assert(reloaded.profile.preferences().preferredDifficulty == "easy");
    assert(reloaded.profile.preferences().fontFamily == "Atkinson Hyperlegible");
    assert(reloaded.profile.preferences().keyboardLayout == "es");
    assert(reloaded.profile.preferences().colorScheme == "color");
    assert(reloaded.profile.preferences().appearance == "dark");
    assert(reloaded.profile.preferences().accentColor == "#a1b2c3");
    assert(reloaded.profile.preferences().cornerStyle == "square");
    assert(reloaded.profile.preferences().density == "compact");
    assert(reloaded.profile.preferences().fingerAccents ==
           (std::vector<std::string>{"#112233", "", "#abcdef", "", "#000000"}));
    assert(reloaded.profile.preferences().customFontFiles ==
           (std::vector<std::string>{"/home/learner/fonts/Atkinson.ttf", "/home/learner/fonts/Other.otf"}));
    assert(reloaded.profile.preferences().unlockAllLessons);
    assert(reloaded.profile.totalAttempts() == 1);

    const auto& loadedResult = reloaded.profile.history().front();
    assert(loadedResult.id == "res-1");
    assert(loadedResult.mode == SessionMode::Practice);
    assert(loadedResult.contextId == "easy-nature-01");
    assert(std::abs(loadedResult.wpm - 52.5) < 1e-6);
    assert(std::abs(loadedResult.accuracy - 96.0) < 1e-6);
    assert(loadedResult.errorEvents == 4);
    assert(loadedResult.keyErrors.size() == 2);
    assert(loadedResult.keyErrors[0].expectedKey == "a");
    assert(loadedResult.keyErrors[0].exposures == 5);
    assert(loadedResult.keyErrors[0].substitutions == 2);
    assert(loadedResult.keyErrors[0].misses == 1);
    assert(loadedResult.keyErrors[0].correctedMistakes == 1);
    assert(loadedResult.keyErrors[0].typedKeySubstitutions.size() == 1);
    assert(loadedResult.keyErrors[0].typedKeySubstitutions[0].typedKey == "x");
    assert(loadedResult.keyErrors[0].typedKeySubstitutions[0].substitutions == 2);
    assert(loadedResult.keyErrors[0].typedKeySubstitutions[0].correctedMistakes == 1);
    assert(reloaded.profile.hasCompletedLesson("home-row"));
    const auto *lessonProgress = reloaded.profile.lessonProgressFor("home-row");
    assert(lessonProgress != nullptr);
    assert(lessonProgress->attempts == 2);
    assert(std::abs(lessonProgress->bestAccuracy - 94.0) < 1e-6);
    assert(std::abs(lessonProgress->latestAccuracy - 88.0) < 1e-6);
    assert(lessonProgress->lastAttemptAt == lessonAttempt2);

    // Clear removes history on disk and in memory.
    assert(service.clearHistory().ok);
    assert(service.profile().totalAttempts() == 0);
    const auto afterClear = repoReloaded->load();
    assert(afterClear.profile.totalAttempts() == 0);
    assert(afterClear.profile.hasCompletedLesson("home-row"));
    assert(afterClear.profile.lessonProgressFor("home-row")->attempts == 2);
}

void testMalformedAndSchemaVersions() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress.json"));
    auto repo = std::make_shared<JsonProgressRepository>(path.toStdString());

    // Malformed JSON recovers cleanly.
    {
        QFile f(path);
        assert(f.open(QIODevice::WriteOnly));
        f.write("{broken json");
        f.close();
    }
    const auto malformed = repo->load();
    assert(malformed.status == ProgressLoadStatus::RecoveredFromError);
    assert(!malformed.warningMessage.empty());
    assert(malformed.profile.totalAttempts() == 0);

    // Older schema version (schemaVersion: 0) migrates cleanly.
    {
        QFile f(path);
        assert(f.open(QIODevice::WriteOnly));
        f.write(R"({
            "schemaVersion": 0,
            "displayName": "Alex",
            "history": [
                {
                    "id": "legacy-1",
                    "mode": "practice",
                    "contextId": "p1",
                    "wpm": 40.0,
                    "accuracy": 95.0,
                    "durationSeconds": 12.0,
                    "promptLength": 40,
                    "typedLength": 40,
                    "correctCharacters": 38,
                    "incorrectCharacters": 2,
                    "errorEvents": 2
                }
            ]
        })");
        f.close();
    }
    const auto migrated = repo->load();
    assert(migrated.status == ProgressLoadStatus::MigratedFromOlderVersion);
    assert(!migrated.warningMessage.empty());
    assert(migrated.profile.displayName() == "Alex");
    assert(migrated.profile.totalAttempts() == 1);

    // Unsupported future schema version recovers cleanly.
    {
        QFile f(path);
        assert(f.open(QIODevice::WriteOnly));
        f.write(R"({"schemaVersion": 99, "displayName": "Future"})");
        f.close();
    }
    const auto future = repo->load();
    assert(future.status == ProgressLoadStatus::RecoveredFromError);
    assert(!future.warningMessage.empty());
    assert(future.profile.totalAttempts() == 0);
}

void testSchemaVersionOneMigratesWithEmptyCourseProgress() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress-v1.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    file.write(R"({"schemaVersion":1,"displayName":"Sam","history":[],"preferences":{}})");
    file.close();

    JsonProgressRepository repo(path.toStdString());
    const auto loaded = repo.load();
    assert(loaded.status == ProgressLoadStatus::MigratedFromOlderVersion);
    assert(loaded.profile.displayName() == "Sam");
    assert(loaded.profile.lessonProgress().empty());
    assert(loaded.profile.preferences().fontFamily.empty());  // profiles saved before font choice keep the default
    assert(loaded.profile.preferences().customFontFiles.empty());
    // Profiles saved before appearance settings are monochrome with the scheme's own finger colours.
    assert(loaded.profile.preferences().colorScheme == "monochrome");
    assert(loaded.profile.preferences().accentColor.empty());  // the theme's accent, rounded, comfortable
    assert(loaded.profile.preferences().cornerStyle == "rounded");
    assert(loaded.profile.preferences().density == "comfortable");
    assert(!loaded.profile.preferences().unlockAllLessons);  // lessons still open in order
    assert(loaded.profile.preferences().fingerAccents.size() == 5);
    for (const std::string &accent : loaded.profile.preferences().fingerAccents) {
        assert(accent.empty());
    }
}

void testUnknownSchemeAndBadAccentsFallBackToDefaults() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress-bad-appearance.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    file.write(R"({"schemaVersion":2,"displayName":"Sam","history":[],"preferences":{"colorScheme":"neon","appearance":"sepia",
        "fingerAccents":["#ZZZZZZ","red","#A1B2C3",7,"#12345"],"accentColor":"red","cornerStyle":"round","density":"tight"}})");
    file.close();
    const auto loaded = JsonProgressRepository(path.toStdString()).load();
    const auto &prefs = loaded.profile.preferences();
    assert(prefs.colorScheme == "monochrome");  // an unknown scheme is not trusted
    assert(prefs.appearance == "system");       // nor an unknown appearance
    assert(prefs.fingerAccents ==
           (std::vector<std::string>{"", "", "#a1b2c3", "", ""}));  // only well-formed #RRGGBB values survive, lower-cased
    assert(prefs.accentColor.empty() && prefs.cornerStyle == "rounded" && prefs.density == "comfortable");

    // Every theme the app offers is a known scheme.
    const QString themed = tempDir.filePath(QStringLiteral("progress-forest.json"));
    QFile themedFile(themed);
    assert(themedFile.open(QIODevice::WriteOnly));
    themedFile.write(R"({"schemaVersion":2,"displayName":"Sam","history":[],"preferences":{"colorScheme":"forest","accentColor":"#FFD000"}})");
    themedFile.close();
    const auto themedPrefs = JsonProgressRepository(themed.toStdString()).load().profile.preferences();
    assert(themedPrefs.colorScheme == "forest" && themedPrefs.accentColor == "#ffd000");
}

/// A saved layout this version does not know, or does not offer yet, is not applied; profiles saved before the
/// setting existed use US.
void testKeyboardLayoutFallsBackToUs() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const auto layoutOf = [&](const char *json) {
        const QString path = tempDir.filePath(QStringLiteral("layout.json"));
        QFile file(path);
        assert(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(json);
        file.close();
        return JsonProgressRepository(path.toStdString()).load().profile.preferences().keyboardLayout;
    };
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{"keyboardLayout":"dvorak"}})") == "us");    // not offered yet
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{"keyboardLayout":"de-ch"}})") == "de-ch");
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{"keyboardLayout":"klingon"}})") == "us");   // unknown
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{"keyboardLayout":7}})") == "us");           // wrong type
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{}})") == "us");                              // saved before the setting
    assert(layoutOf(R"({"schemaVersion":3,"preferences":{"keyboardLayout":"uk"}})") == "uk");
}

/// Text size is saved in pixels; a size the app does not offer is not applied. Profiles from when it was a percentage
/// keep about the size they had: 125% and 150% of the usual 13 px become 17 and 20 px.
void testTextSizeIsSavedInPixels() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const auto sizeOf = [&](const char *json) {
        const QString path = tempDir.filePath(QStringLiteral("size.json"));
        QFile file(path);
        assert(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(json);
        file.close();
        return JsonProgressRepository(path.toStdString()).load().profile.preferences().textSizePx;
    };
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textSizePx":18}})") == 18);
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textSizePx":99}})") == 0);   // not offered
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textSizePx":"18"}})") == 0); // wrong type
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{}})") == 0);                  // the system's size
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textScalePercent":100}})") == 0);
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textScalePercent":125}})") == 17);
    assert(sizeOf(R"({"schemaVersion":3,"preferences":{"textScalePercent":150}})") == 20);

    const QString path = tempDir.filePath(QStringLiteral("saved.json"));
    ProgressService service(std::make_shared<JsonProgressRepository>(path.toStdString()));
    ProfilePreferences prefs;
    prefs.textSizePx = 15;
    assert(service.updatePreferences(prefs).ok);
    assert(JsonProgressRepository(path.toStdString()).load().profile.preferences().textSizePx == 15);
}

void testSchemaVersionTwoMigratesWithoutPerKeySummaries() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress-v2.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    file.write(R"({"schemaVersion":2,"history":[{"contextId":"legacy","promptLength":3,"typedLength":3,"correctCharacters":3}]})");
    file.close();

    JsonProgressRepository repo(path.toStdString());
    const auto loaded = repo.load();
    assert(loaded.status == ProgressLoadStatus::MigratedFromOlderVersion);
    assert(loaded.profile.totalAttempts() == 1);
    assert(loaded.profile.history().front().keyErrors.empty());
}

void testSaveFailurePreservesSession() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());

    // Create a regular file where a parent directory would be needed so save fails.
    const QString blockerFile = tempDir.filePath(QStringLiteral("not_a_dir"));
    {
        QFile f(blockerFile);
        assert(f.open(QIODevice::WriteOnly));
        f.write("x");
        f.close();
    }

    auto repo = std::make_shared<JsonProgressRepository>(
        (blockerFile + QStringLiteral("/progress.json")).toStdString());
    ProgressService service(repo);

    TestResult r;
    r.wpm = 64.0;
    r.accuracy = 98.0;
    r.promptLength = 50;
    r.typedLength = 50;
    r.correctCharacters = 49;
    r.incorrectCharacters = 1;

    const auto saveRes = service.recordResult(r);
    assert(!saveRes.ok);
    assert(!saveRes.errorMessage.empty());
    // In-memory session must still retain the recorded result.
    assert(service.profile().totalAttempts() == 1);
    assert(std::abs(service.profile().bestWpm() - 64.0) < 1e-6);
}

void testHugeSavedTimesAreHeldToWhatTheClockCanHold() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress-huge-time.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    // A hand-edited file: converting this many milliseconds to the clock's ticks would overflow.
    file.write(R"({"schemaVersion":3,"displayName":"Sam","preferences":{},
        "history":[{"id":"r","mode":"practice","contextId":"p","completedAtMs":9223372036854775807}],
        "lessonProgress":[{"lessonId":"l","attempts":1,"completed":true,"lastAttemptAtMs":9223372036854775807}]})");
    file.close();

    JsonProgressRepository repo(path.toStdString());
    const auto loaded = repo.load();
    assert(loaded.profile.history().size() == 1);
    assert(loaded.profile.history().front().completedAt > std::chrono::system_clock::now());
    const auto *progress = loaded.profile.lessonProgressFor("l");
    assert(progress != nullptr);
    assert(progress->lastAttemptAt > std::chrono::system_clock::now());
}

}  // namespace

// What personalized practice has learned is saved with the profile and comes back exactly (to four decimals).
void testSkillModelIsSavedAndRestored() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const std::string path = tempDir.filePath(QStringLiteral("progress.json")).toStdString();
    auto repo = std::make_shared<JsonProgressRepository>(path);
    ProgressService service(repo);
    AttemptObservations seen;
    seen.keys = {{"e", 10, 2, 1, 2000.0, 8}, {"space", 3, 0, 0, 600.0, 3}};
    seen.bigrams = {{"th", 4, 1, 0, 0.0, 0}};
    seen.trigrams = {{"the", 3, 1, 1, 0.0, 0}};
    assert(service.recordObservations(seen).ok);
    assert(service.profile().totalAttempts() == 0);  // a lesson screen teaches the model without adding a result

    const auto loaded = JsonProgressRepository(path).load();
    assert(loaded.status == ProgressLoadStatus::Loaded);
    const auto &skills = loaded.profile.skills();
    assert(skills.sessions() == 1);
    assert(skills.targets().size() == 4);
    const auto *e = skills.find(SkillTargetKind::Key, "e");
    assert(e && e->exposures == 10 && e->errors == 2 && e->corrected == 1 && e->lastSession == 1);
    assert(std::abs(e->latencyMs - 250.0) < 1e-3 && std::abs(e->recentErrors - 2.0) < 1e-3);
    assert(skills.find(SkillTargetKind::Bigram, "th")->errors == 1);
    assert(skills.find(SkillTargetKind::Trigram, "the")->corrected == 1);
}

// A practice result and what it showed are recorded together, in one save.
void testRecordResultAlsoTeachesTheModel() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const std::string path = tempDir.filePath(QStringLiteral("progress.json")).toStdString();
    ProgressService service(std::make_shared<JsonProgressRepository>(path));
    AttemptObservations seen;
    seen.keys = {{"k", 5, 1, 0, 0.0, 0}};
    TestResult result;
    result.contextId = "p1";
    result.promptLength = 5;
    result.typedLength = 5;
    assert(service.recordResult(result, seen).ok);
    const auto loaded = JsonProgressRepository(path).load();
    assert(loaded.profile.totalAttempts() == 1);
    assert(loaded.profile.skills().find(SkillTargetKind::Key, "k")->errors == 1);
}

// A profile saved before the model existed is seeded from the per-key counts in its saved results, one session each.
void testProfileWithoutSkillsIsSeededFromSavedKeyErrors() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress-v3.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    file.write(R"({"schemaVersion":3,"history":[
        {"contextId":"one","promptLength":20,"typedLength":20,"correctCharacters":18,
         "keyErrors":[{"expectedKey":"a","exposures":10,"substitutions":3,"misses":0,"correctedMistakes":1}]},
        {"contextId":"two","promptLength":20,"typedLength":20,"correctCharacters":20,
         "keyErrors":[{"expectedKey":"a","exposures":5,"substitutions":0,"misses":0,"correctedMistakes":0}]}]})");
    file.close();

    const auto loaded = JsonProgressRepository(path.toStdString()).load();
    const auto &skills = loaded.profile.skills();
    assert(skills.sessions() == 2);
    const auto *a = skills.find(SkillTargetKind::Key, "a");
    assert(a && a->exposures == 15 && a->errors == 3 && a->corrected == 1);
}

// A full skill model (600 targets) is saved on every result, so it is kept to tens of kilobytes, not hundreds.
void testFullSkillModelStaysSmallOnDisk() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress.json"));
    ProgressService service(std::make_shared<JsonProgressRepository>(path.toStdString()));
    AttemptObservations seen;
    for (char a = 'a'; a <= 'z'; ++a) {
        seen.keys.push_back({std::string(1, a), 37, 3, 1, 37 * 213.457, 35});
        for (char b = 'a'; b <= 'z'; ++b) {
            seen.bigrams.push_back({std::string{a, b}, 13, 1, 1, 13 * 187.913, 12});
        }
    }
    assert(service.recordObservations(seen).ok);
    assert(service.profile().skills().targets().size() == typing::domain::SkillModel::kCapacity);
    const qint64 bytes = QFileInfo(path).size();
    assert(bytes < 60 * 1024);
    const auto loaded = JsonProgressRepository(path.toStdString()).load();
    assert(loaded.profile.skills().targets().size() == typing::domain::SkillModel::kCapacity);
    const auto &original = service.profile().skills().targets().back();
    const auto *restored = loaded.profile.skills().find(original.kind, original.target);
    assert(restored && restored->exposures == original.exposures);
    assert(std::abs(restored->latencyMs - original.latencyMs) < 1e-2);
    assert(std::abs(restored->recentExposures - original.recentExposures) < 1e-2);
}

// A damaged skills section loses only the damaged entries.
void testDamagedSkillEntriesAreSkipped() {
    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString path = tempDir.filePath(QStringLiteral("progress.json"));
    QFile file(path);
    assert(file.open(QIODevice::WriteOnly));
    file.write(R"({"schemaVersion":3,"history":[],"skills":{"sessions":4,
        "keys":{"a":"10 2 10 2 200 8 10 2 1 0 4", "b":"1 2 3", "c":"1 2 x 4 5 6 7 8 9 10 11", "":"1 1 1 1 1 1 1 1 1 1 1",
                "d":7},
        "bigrams":{"ab":"-5 99 0 0 0 0 2 9 0 0 1"},
        "quadgrams":{"abcd":"1 1 1 1 1 1 1 1 1 1 1"}}})");
    file.close();

    const auto loaded = JsonProgressRepository(path.toStdString()).load();
    const auto &skills = loaded.profile.skills();
    assert(skills.sessions() == 4);
    assert(skills.targets().size() == 2);
    assert(skills.find(SkillTargetKind::Key, "a")->errors == 2);
    const auto *ab = skills.find(SkillTargetKind::Bigram, "ab");
    assert(ab && ab->recentExposures == 0.0 && ab->recentErrors == 0.0 && ab->errors == 2);
}

int main() {
    testHugeSavedTimesAreHeldToWhatTheClockCanHold();
    testRoundTripAndClear();
    testMalformedAndSchemaVersions();
    testSchemaVersionOneMigratesWithEmptyCourseProgress();
    testSchemaVersionTwoMigratesWithoutPerKeySummaries();
    testUnknownSchemeAndBadAccentsFallBackToDefaults();
    testKeyboardLayoutFallsBackToUs();
    testTextSizeIsSavedInPixels();
    testSaveFailurePreservesSession();
    testSkillModelIsSavedAndRestored();
    testRecordResultAlsoTeachesTheModel();
    testProfileWithoutSkillsIsSeededFromSavedKeyErrors();
    testDamagedSkillEntriesAreSkipped();
    testFullSkillModelStaysSmallOnDisk();
    return 0;
}
