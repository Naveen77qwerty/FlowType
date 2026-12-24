#include "infrastructure/JsonProgressRepository.h"

#include "application/KeyboardLayout.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

namespace typing::infrastructure {

namespace {

QString modeToString(domain::SessionMode mode) {
    switch (mode) {
        case domain::SessionMode::Practice:
            return QStringLiteral("practice");
        case domain::SessionMode::Teaching:
            return QStringLiteral("teaching");
    }
    return QStringLiteral("practice");
}

domain::SessionMode modeFromString(const QString& str) {
    if (str.trimmed().toLower() == QStringLiteral("teaching")) {
        return domain::SessionMode::Teaching;
    }
    return domain::SessionMode::Practice;
}

/// A saved time as a time point. The value comes from a file the user can edit, and converting a huge number of
/// milliseconds to the clock's finer ticks would overflow, so it is held to what the clock can represent.
std::chrono::system_clock::time_point timeFromEpochMs(qint64 epochMs) {
    using Clock = std::chrono::system_clock;
    const qint64 latestMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::time_point::max().time_since_epoch()).count();
    return Clock::time_point(std::chrono::milliseconds(std::min(epochMs, latestMs)));
}

domain::TestResult parseResultObject(const QJsonObject& obj) {
    domain::TestResult result;
    result.id = obj.value(QStringLiteral("id")).toString().toStdString();
    result.mode = modeFromString(obj.value(QStringLiteral("mode")).toString());
    result.contextId = obj.value(QStringLiteral("contextId")).toString().toStdString();
    result.wpm = obj.value(QStringLiteral("wpm")).toDouble(0.0);
    result.accuracy = obj.value(QStringLiteral("accuracy")).toDouble(0.0);
    result.durationSeconds = obj.value(QStringLiteral("durationSeconds")).toDouble(0.0);
    result.promptLength = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("promptLength")).toInteger(0)));
    result.typedLength = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("typedLength")).toInteger(0)));
    result.correctCharacters = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("correctCharacters")).toInteger(0)));
    result.incorrectCharacters = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("incorrectCharacters")).toInteger(0)));
    result.errorEvents = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("errorEvents")).toInteger(0)));

    const QJsonArray keyErrors = obj.value(QStringLiteral("keyErrors")).toArray();
    for (const QJsonValue& value : keyErrors) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject keyObj = value.toObject();
        domain::KeyErrorSummary summary;
        summary.expectedKey = keyObj.value(QStringLiteral("expectedKey")).toString().toStdString();
        summary.exposures = static_cast<std::size_t>(
            std::max<qint64>(0, keyObj.value(QStringLiteral("exposures")).toInteger(0)));
        summary.substitutions = static_cast<std::size_t>(
            std::max<qint64>(0, keyObj.value(QStringLiteral("substitutions")).toInteger(0)));
        summary.misses = static_cast<std::size_t>(
            std::max<qint64>(0, keyObj.value(QStringLiteral("misses")).toInteger(0)));
        summary.correctedMistakes = static_cast<std::size_t>(
            std::max<qint64>(0, keyObj.value(QStringLiteral("correctedMistakes")).toInteger(0)));
        const QJsonArray typedKeys = keyObj.value(QStringLiteral("typedKeySubstitutions")).toArray();
        for (const QJsonValue& typedValue : typedKeys) {
            if (!typedValue.isObject()) {
                continue;
            }
            const QJsonObject typedObj = typedValue.toObject();
            domain::TypedKeyErrorSummary typed;
            typed.typedKey = typedObj.value(QStringLiteral("typedKey")).toString().toStdString();
            typed.substitutions = static_cast<std::size_t>(
                std::max<qint64>(0, typedObj.value(QStringLiteral("substitutions")).toInteger(0)));
            typed.correctedMistakes = static_cast<std::size_t>(
                std::max<qint64>(0, typedObj.value(QStringLiteral("correctedMistakes")).toInteger(0)));
            summary.typedKeySubstitutions.push_back(std::move(typed));
        }
        result.keyErrors.push_back(std::move(summary));
    }

    const qint64 epochMs = obj.value(QStringLiteral("completedAtMs")).toInteger(-1);
    if (epochMs >= 0) {
        result.completedAt = timeFromEpochMs(epochMs);
    }
    result.normalize();
    return result;
}

domain::LessonProgress parseLessonProgressObject(const QJsonObject& obj) {
    domain::LessonProgress progress;
    progress.lessonId = obj.value(QStringLiteral("lessonId")).toString().trimmed().toStdString();
    progress.attempts = static_cast<std::size_t>(
        std::max<qint64>(0, obj.value(QStringLiteral("attempts")).toInteger(0)));
    progress.completed = obj.value(QStringLiteral("completed")).toBool(false);
    progress.bestAccuracy = obj.value(QStringLiteral("bestAccuracy")).toDouble(0.0);
    progress.latestAccuracy = obj.value(QStringLiteral("latestAccuracy")).toDouble(0.0);

    const qint64 epochMs = obj.value(QStringLiteral("lastAttemptAtMs")).toInteger(-1);
    if (epochMs >= 0) {
        progress.lastAttemptAt = timeFromEpochMs(epochMs);
    }
    progress.normalize();
    return progress;
}

QJsonObject serializeResult(const domain::TestResult& result) {
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), QString::fromStdString(result.id));
    obj.insert(QStringLiteral("mode"), modeToString(result.mode));
    obj.insert(QStringLiteral("contextId"), QString::fromStdString(result.contextId));
    obj.insert(QStringLiteral("wpm"), result.wpm);
    obj.insert(QStringLiteral("accuracy"), result.accuracy);
    obj.insert(QStringLiteral("durationSeconds"), result.durationSeconds);
    obj.insert(QStringLiteral("promptLength"), static_cast<qint64>(result.promptLength));
    obj.insert(QStringLiteral("typedLength"), static_cast<qint64>(result.typedLength));
    obj.insert(QStringLiteral("correctCharacters"), static_cast<qint64>(result.correctCharacters));
    obj.insert(QStringLiteral("incorrectCharacters"), static_cast<qint64>(result.incorrectCharacters));
    obj.insert(QStringLiteral("errorEvents"), static_cast<qint64>(result.errorEvents));

    QJsonArray keyErrors;
    for (const domain::KeyErrorSummary& summary : result.keyErrors) {
        QJsonObject keyObj;
        keyObj.insert(QStringLiteral("expectedKey"), QString::fromStdString(summary.expectedKey));
        keyObj.insert(QStringLiteral("exposures"), static_cast<qint64>(summary.exposures));
        keyObj.insert(QStringLiteral("substitutions"), static_cast<qint64>(summary.substitutions));
        keyObj.insert(QStringLiteral("misses"), static_cast<qint64>(summary.misses));
        keyObj.insert(QStringLiteral("correctedMistakes"),
                      static_cast<qint64>(summary.correctedMistakes));
        QJsonArray typedKeys;
        for (const domain::TypedKeyErrorSummary& typed : summary.typedKeySubstitutions) {
            QJsonObject typedObj;
            typedObj.insert(QStringLiteral("typedKey"), QString::fromStdString(typed.typedKey));
            typedObj.insert(QStringLiteral("substitutions"), static_cast<qint64>(typed.substitutions));
            typedObj.insert(QStringLiteral("correctedMistakes"),
                             static_cast<qint64>(typed.correctedMistakes));
            typedKeys.append(typedObj);
        }
        keyObj.insert(QStringLiteral("typedKeySubstitutions"), typedKeys);
        keyErrors.append(keyObj);
    }
    obj.insert(QStringLiteral("keyErrors"), keyErrors);

    const auto epochMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                             result.completedAt.time_since_epoch())
                             .count();
    obj.insert(QStringLiteral("completedAtMs"), static_cast<qint64>(epochMs));
    return obj;
}

QJsonObject serializeLessonProgress(const domain::LessonProgress& progress) {
    QJsonObject obj;
    obj.insert(QStringLiteral("lessonId"), QString::fromStdString(progress.lessonId));
    obj.insert(QStringLiteral("attempts"), static_cast<qint64>(progress.attempts));
    obj.insert(QStringLiteral("completed"), progress.completed);
    obj.insert(QStringLiteral("bestAccuracy"), progress.bestAccuracy);
    obj.insert(QStringLiteral("latestAccuracy"), progress.latestAccuracy);
    const auto epochMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                             progress.lastAttemptAt.time_since_epoch())
                             .count();
    obj.insert(QStringLiteral("lastAttemptAtMs"), static_cast<qint64>(epochMs));
    return obj;
}

/// Where each kind of target is kept in the saved skills section.
QString kindSection(domain::SkillTargetKind kind) {
    switch (kind) {
        case domain::SkillTargetKind::Key:
            return QStringLiteral("keys");
        case domain::SkillTargetKind::Bigram:
            return QStringLiteral("bigrams");
        case domain::SkillTargetKind::Trigram:
            return QStringLiteral("trigrams");
    }
    return QStringLiteral("keys");
}

/// Each target is saved as one line of numbers in this order, which keeps a full model to tens of kilobytes.
const QString kSkillFields = QStringLiteral(
    "recentExposures recentErrors longExposures longErrors latencyMs timedWeight exposures errors corrected "
    "cleanSessions lastSession");
constexpr qsizetype kSkillFieldCount = 11;

/// Three decimals are plenty for discounted counts and pauses.
QString number(double value) {
    return QString::number(std::round(value * 1000.0) / 1000.0, 'g', 15);
}

QJsonObject serializeSkills(const domain::SkillModel& model) {
    QJsonObject sections[3];
    for (const domain::TargetSkill& skill : model.targets()) {
        const QStringList fields{number(skill.recentExposures), number(skill.recentErrors),
                                 number(skill.longExposures),   number(skill.longErrors),
                                 number(skill.latencyMs),       number(skill.timedWeight),
                                 QString::number(skill.exposures), QString::number(skill.errors),
                                 QString::number(skill.corrected), QString::number(skill.cleanSessions),
                                 QString::number(skill.lastSession)};
        sections[static_cast<int>(skill.kind)].insert(QString::fromStdString(skill.target), fields.join(u' '));
    }
    QJsonObject obj;
    obj.insert(QStringLiteral("sessions"), static_cast<qint64>(model.sessions()));
    obj.insert(QStringLiteral("fields"), kSkillFields);
    for (const auto kind : {domain::SkillTargetKind::Key, domain::SkillTargetKind::Bigram,
                            domain::SkillTargetKind::Trigram}) {
        obj.insert(kindSection(kind), sections[static_cast<int>(kind)]);
    }
    return obj;
}

/// A saved skill model. Entries that cannot be read are dropped and impossible numbers are brought into range, so a
/// damaged file loses only what is damaged.
domain::SkillModel parseSkills(const QJsonObject& obj) {
    const auto amount = [](double number) {
        return std::isfinite(number) && number > 0.0 ? std::min(number, 1e12) : 0.0;
    };
    const auto count = [&amount](double number) {
        return static_cast<std::size_t>(amount(number));
    };
    const std::size_t sessions = count(obj.value(QStringLiteral("sessions")).toDouble(0.0));
    std::vector<domain::TargetSkill> targets;
    for (const auto kind : {domain::SkillTargetKind::Key, domain::SkillTargetKind::Bigram,
                            domain::SkillTargetKind::Trigram}) {
        const QJsonObject section = obj.value(kindSection(kind)).toObject();
        for (auto it = section.begin(); it != section.end(); ++it) {
            const QStringList fields = it.value().toString().split(u' ', Qt::SkipEmptyParts);
            if (it.key().isEmpty() || fields.size() != kSkillFieldCount) {
                continue;
            }
            double value[kSkillFieldCount];
            bool readable = true;
            for (qsizetype i = 0; i < kSkillFieldCount && readable; ++i) {
                value[i] = fields[i].toDouble(&readable);
            }
            if (!readable) {
                continue;
            }
            domain::TargetSkill skill;
            skill.kind = kind;
            skill.target = it.key().toStdString();
            skill.recentExposures = amount(value[0]);
            skill.recentErrors = std::min(amount(value[1]), skill.recentExposures);
            skill.longExposures = amount(value[2]);
            skill.longErrors = std::min(amount(value[3]), skill.longExposures);
            skill.latencyMs = amount(value[4]);
            skill.timedWeight = amount(value[5]);
            skill.exposures = count(value[6]);
            skill.errors = std::min(count(value[7]), skill.exposures);
            skill.corrected = std::min(count(value[8]), skill.errors);
            skill.cleanSessions = count(value[9]);
            skill.lastSession = std::min(count(value[10]), sessions);
            targets.push_back(std::move(skill));
        }
    }
    return domain::SkillModel::restore(std::move(targets), sessions);
}

}  // namespace

std::string JsonProgressRepository::defaultFilePath() {
    QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (baseDir.isEmpty()) {
        baseDir = QDir::homePath() + QStringLiteral("/.flowtype");
    }
    return QDir(baseDir).filePath(QStringLiteral("progress.json")).toStdString();
}

JsonProgressRepository::JsonProgressRepository(std::string filePath)
    : filePath_(std::move(filePath)) {}

application::ProgressLoadResult JsonProgressRepository::load() {
    const QString qPath = QString::fromStdString(filePath_);
    if (!QFileInfo::exists(qPath)) {
        return {domain::UserProfile{}, application::ProgressLoadStatus::NotFound, {}};
    }

    QFile file(qPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return {
            domain::UserProfile{},
            application::ProgressLoadStatus::RecoveredFromError,
            "Could not open saved progress file '" + filePath_ + "': " +
                file.errorString().toStdString() + ". Starting with a fresh profile."};
    }

    const QByteArray raw = file.readAll();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return {
            domain::UserProfile{},
            application::ProgressLoadStatus::RecoveredFromError,
            "Saved progress file '" + filePath_ + "' was malformed (" +
                parseError.errorString().toStdString() + "). Starting with a fresh profile."};
    }

    const QJsonObject root = doc.object();
    const int schemaVersion = root.value(QStringLiteral("schemaVersion")).toInt(0);

    if (schemaVersion > kCurrentSchemaVersion) {
        return {
            domain::UserProfile{},
            application::ProgressLoadStatus::RecoveredFromError,
            "Saved progress file uses unsupported schema version " +
                std::to_string(schemaVersion) + ". Starting with a fresh profile."};
    }

    domain::UserProfile profile(
        root.value(QStringLiteral("displayName")).toString().toStdString());

    const QJsonObject prefsObj = root.value(QStringLiteral("preferences")).toObject();
    domain::ProfilePreferences prefs;
    prefs.preferredCategory =
        prefsObj.value(QStringLiteral("preferredCategory")).toString().toStdString();
    prefs.preferredDifficulty =
        prefsObj.value(QStringLiteral("preferredDifficulty")).toString().toStdString();
    // Text size in pixels, if the app offers it. Profiles from when it was a percentage keep about their size: 125%
    // and 150% of the usual 13 px.
    if (const QJsonValue size = prefsObj.value(QStringLiteral("textSizePx")); size.isDouble()) {
        const int px = size.toInt();
        prefs.textSizePx =
            std::find(domain::kTextSizesPx.begin(), domain::kTextSizesPx.end(), px) != domain::kTextSizesPx.end() ? px : 0;
    } else {
        const int percent = prefsObj.value(QStringLiteral("textScalePercent")).toInt(100);
        prefs.textSizePx = percent == 125 ? 17 : percent == 150 ? 20 : 0;
    }
    prefs.fontFamily = prefsObj.value(QStringLiteral("fontFamily")).toString().toStdString();
    // A layout this version does not know, or does not yet offer, is not applied: the profile uses US.
    const application::KeyboardLayout &savedLayout =
        application::KeyboardLayout::byId(prefsObj.value(QStringLiteral("keyboardLayout")).toString().toStdString());
    prefs.keyboardLayout = savedLayout.lessonsReady() ? savedLayout.id() : application::KeyboardLayout::usQwerty().id();
    const std::string scheme = prefsObj.value(QStringLiteral("colorScheme")).toString().toStdString();
    prefs.colorScheme = std::find(domain::kColorSchemes.begin(), domain::kColorSchemes.end(), scheme) !=
                                domain::kColorSchemes.end()
                            ? scheme
                            : "monochrome";
    const QString appearance = prefsObj.value(QStringLiteral("appearance")).toString();
    prefs.appearance = (appearance == QLatin1String("light") || appearance == QLatin1String("dark"))
                           ? appearance.toStdString()
                           : "system";
    const QJsonArray accentsArr = prefsObj.value(QStringLiteral("fingerAccents")).toArray();
    static const QRegularExpression hexColor(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    for (qsizetype i = 0; i < static_cast<qsizetype>(prefs.fingerAccents.size()); ++i) {
        const QString accent = i < accentsArr.size() ? accentsArr.at(i).toString() : QString();
        prefs.fingerAccents[static_cast<std::size_t>(i)] =
            hexColor.match(accent).hasMatch() ? accent.toLower().toStdString() : std::string();
    }
    const QString accentColor = prefsObj.value(QStringLiteral("accentColor")).toString();
    prefs.accentColor = hexColor.match(accentColor).hasMatch() ? accentColor.toLower().toStdString() : std::string();
    prefs.cornerStyle = prefsObj.value(QStringLiteral("cornerStyle")).toString() == QLatin1String("square") ? "square" : "rounded";
    prefs.density = prefsObj.value(QStringLiteral("density")).toString() == QLatin1String("compact") ? "compact" : "comfortable";
    for (const QJsonValue& file : prefsObj.value(QStringLiteral("customFontFiles")).toArray()) {
        if (file.isString() && !file.toString().isEmpty()) {
            prefs.customFontFiles.push_back(file.toString().toStdString());
        }
    }
    prefs.showCharacterFeedback =
        prefsObj.value(QStringLiteral("showCharacterFeedback")).toBool(true);
    prefs.soundEnabled = prefsObj.value(QStringLiteral("soundEnabled")).toBool(false);
    prefs.unlockAllLessons = prefsObj.value(QStringLiteral("unlockAllLessons")).toBool(false);
    profile.setPreferences(std::move(prefs));

    const QJsonArray historyArr = root.value(QStringLiteral("history")).toArray();
    for (const QJsonValue& item : historyArr) {
        if (item.isObject()) {
            profile.addResult(parseResultObject(item.toObject()));
        }
    }

    if (schemaVersion >= 2) {
        const QJsonArray lessonProgressArr = root.value(QStringLiteral("lessonProgress")).toArray();
        for (const QJsonValue& item : lessonProgressArr) {
            if (item.isObject()) {
                profile.restoreLessonProgress(parseLessonProgressObject(item.toObject()));
            }
        }
    }

    // What personalized practice has learned. A profile saved before it existed is seeded from the per-key counts in
    // its saved results.
    if (const QJsonValue skills = root.value(QStringLiteral("skills")); skills.isObject()) {
        profile.skills() = parseSkills(skills.toObject());
    } else {
        for (const domain::TestResult& result : profile.history()) {
            if (!result.keyErrors.empty()) {
                profile.skills().recordKeyErrors(result.keyErrors);
            }
        }
    }

    if (schemaVersion < kCurrentSchemaVersion) {
        return {
            std::move(profile),
            application::ProgressLoadStatus::MigratedFromOlderVersion,
            "Migrated saved progress from schema version " +
                std::to_string(schemaVersion) + " to version " +
                std::to_string(kCurrentSchemaVersion) + "."};
    }

    return {std::move(profile), application::ProgressLoadStatus::Loaded, {}};
}

application::ProgressSaveResult JsonProgressRepository::save(const domain::UserProfile& profile) {
    const QString qPath = QString::fromStdString(filePath_);
    const QFileInfo info(qPath);
    QDir parentDir = info.dir();
    if (!parentDir.exists() && !parentDir.mkpath(QStringLiteral("."))) {
        return {
            false,
            "Failed to create progress directory '" + parentDir.absolutePath().toStdString() + "'"};
    }

    QJsonObject prefsObj;
    prefsObj.insert(
        QStringLiteral("preferredCategory"),
        QString::fromStdString(profile.preferences().preferredCategory));
    prefsObj.insert(
        QStringLiteral("preferredDifficulty"),
        QString::fromStdString(profile.preferences().preferredDifficulty));
    prefsObj.insert(QStringLiteral("textSizePx"), profile.preferences().textSizePx);
    prefsObj.insert(QStringLiteral("fontFamily"), QString::fromStdString(profile.preferences().fontFamily));
    prefsObj.insert(QStringLiteral("keyboardLayout"), QString::fromStdString(profile.preferences().keyboardLayout));
    QJsonArray fontFilesArr;
    for (const std::string& file : profile.preferences().customFontFiles) {
        fontFilesArr.append(QString::fromStdString(file));
    }
    prefsObj.insert(QStringLiteral("customFontFiles"), fontFilesArr);
    prefsObj.insert(QStringLiteral("colorScheme"), QString::fromStdString(profile.preferences().colorScheme));
    prefsObj.insert(QStringLiteral("appearance"), QString::fromStdString(profile.preferences().appearance));
    QJsonArray accentsArr;
    for (const std::string& accent : profile.preferences().fingerAccents) {
        accentsArr.append(QString::fromStdString(accent));
    }
    prefsObj.insert(QStringLiteral("fingerAccents"), accentsArr);
    prefsObj.insert(QStringLiteral("accentColor"), QString::fromStdString(profile.preferences().accentColor));
    prefsObj.insert(QStringLiteral("cornerStyle"), QString::fromStdString(profile.preferences().cornerStyle));
    prefsObj.insert(QStringLiteral("density"), QString::fromStdString(profile.preferences().density));
    prefsObj.insert(QStringLiteral("showCharacterFeedback"),
                    profile.preferences().showCharacterFeedback);
    prefsObj.insert(QStringLiteral("soundEnabled"), profile.preferences().soundEnabled);
    prefsObj.insert(QStringLiteral("unlockAllLessons"), profile.preferences().unlockAllLessons);

    QJsonArray historyArr;
    for (const auto& result : profile.history()) {
        historyArr.append(serializeResult(result));
    }

    QJsonArray lessonProgressArr;
    for (const domain::LessonProgress& progress : profile.lessonProgress()) {
        lessonProgressArr.append(serializeLessonProgress(progress));
    }

    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), kCurrentSchemaVersion);
    root.insert(QStringLiteral("displayName"), QString::fromStdString(profile.displayName()));
    root.insert(QStringLiteral("preferences"), prefsObj);
    root.insert(QStringLiteral("history"), historyArr);
    root.insert(QStringLiteral("lessonProgress"), lessonProgressArr);
    root.insert(QStringLiteral("skills"), serializeSkills(profile.skills()));

    QSaveFile saveFile(qPath);
    if (!saveFile.open(QIODevice::WriteOnly)) {
        return {
            false,
            "Failed to open progress file '" + filePath_ + "' for atomic write: " +
                saveFile.errorString().toStdString()};
    }

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (saveFile.write(payload) != payload.size()) {
        saveFile.cancelWriting();
        return {
            false,
            "Failed to write progress data to '" + filePath_ + "': " +
                saveFile.errorString().toStdString()};
    }

    if (!saveFile.commit()) {
        return {
            false,
            "Failed to commit progress file '" + filePath_ + "': " +
                saveFile.errorString().toStdString()};
    }

    return {true, {}};
}

application::ProgressSaveResult JsonProgressRepository::clear() {
    const QString qPath = QString::fromStdString(filePath_);
    if (!QFileInfo::exists(qPath)) {
        return {true, {}};
    }
    QFile file(qPath);
    if (!file.remove()) {
        return {
            false,
            "Failed to remove saved progress file '" + filePath_ + "': " +
                file.errorString().toStdString()};
    }
    return {true, {}};
}

}  // namespace typing::infrastructure
