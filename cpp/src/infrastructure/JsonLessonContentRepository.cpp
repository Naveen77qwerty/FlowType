#include "infrastructure/JsonLessonContentRepository.h"

#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QString>

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace typing::infrastructure {

namespace {

std::string lessonLabel(const std::string& id, int index) {
    return id.empty() ? "lesson at index " + std::to_string(index)
                      : "lesson '" + id + "'";
}

std::string requiredString(
    const QJsonObject& object,
    const QString& field,
    const std::string& label) {
    const QJsonValue value = object.value(field);
    const std::string text = value.isString() ? value.toString().trimmed().toStdString() : "";
    if (text.empty()) {
        throw std::runtime_error(label + " is missing a non-empty '" + field.toStdString() + "'");
    }
    return text;
}

std::vector<std::string> parseStringArray(
    const QJsonValue& value,
    const std::string& field,
    const std::string& label,
    bool mustBeNonEmpty) {
    if (!value.isArray()) {
        throw std::runtime_error(label + " field '" + field + "' must be an array");
    }

    const QJsonArray array = value.toArray();
    if (mustBeNonEmpty && array.isEmpty()) {
        throw std::runtime_error(label + " field '" + field + "' cannot be empty");
    }

    std::vector<std::string> values;
    values.reserve(static_cast<std::size_t>(array.size()));
    std::unordered_set<std::string> seen;
    for (int i = 0; i < array.size(); ++i) {
        if (!array[i].isString()) {
            throw std::runtime_error(
                label + " field '" + field + "' item " + std::to_string(i) + " must be a string");
        }
        const std::string entry = array[i].toString().trimmed().toStdString();
        if (entry.empty()) {
            throw std::runtime_error(
                label + " field '" + field + "' contains an empty item at index " +
                std::to_string(i));
        }
        if (!seen.insert(entry).second) {
            throw std::runtime_error(
                label + " field '" + field + "' contains duplicate value '" + entry + "'");
        }
        values.push_back(entry);
    }
    return values;
}

domain::LessonKind parseLessonKind(const std::string& kind, const std::string& label) {
    if (kind == "instruction") {
        return domain::LessonKind::Instruction;
    }
    if (kind == "focusedPractice") {
        return domain::LessonKind::FocusedPractice;
    }
    if (kind == "cumulativeReview") {
        return domain::LessonKind::CumulativeReview;
    }
    if (kind == "assessment") {
        return domain::LessonKind::Assessment;
    }
    throw std::runtime_error(
        label + " has unknown kind '" + kind +
        "' (expected instruction, focusedPractice, cumulativeReview, or assessment)");
}

domain::LessonScreenKind parseScreenKind(const std::string& kind, const std::string& label) {
    if (kind == "instruction") {
        return domain::LessonScreenKind::Instruction;
    }
    if (kind == "typing") {
        return domain::LessonScreenKind::Typing;
    }
    if (kind == "reflection") {
        return domain::LessonScreenKind::Reflection;
    }
    if (kind == "freeResponse") {
        return domain::LessonScreenKind::FreeResponse;
    }
    if (kind == "timedTest") {
        return domain::LessonScreenKind::TimedTest;
    }
    if (kind == "personalizedPractice") {
        return domain::LessonScreenKind::PersonalizedPractice;
    }
    throw std::runtime_error(
        label + " has unknown screen kind '" + kind +
        "' (expected instruction, typing, reflection, freeResponse, timedTest, or personalizedPractice)");
}

domain::TypingPresentation parsePresentation(const std::string& value, const std::string& label) {
    if (value == "text") {
        return domain::TypingPresentation::Text;
    }
    if (value == "tiles") {
        return domain::TypingPresentation::Tiles;
    }
    if (value == "fallingLetters") {
        return domain::TypingPresentation::FallingLetters;
    }
    if (value == "fallingWords") {
        return domain::TypingPresentation::FallingWords;
    }
    throw std::runtime_error(
        label + " has unknown presentation '" + value +
        "' (expected text, tiles, fallingLetters, or fallingWords)");
}

int optionalPositiveInt(
    const QJsonObject& object,
    const QString& field,
    const std::string& label) {
    const QJsonValue value = object.value(field);
    if (value.isUndefined()) {
        return 0;
    }
    if (!value.isDouble() || value.toInt(-1) < 1) {
        throw std::runtime_error(label + " field '" + field.toStdString() + "' must be a positive integer");
    }
    return value.toInt();
}

std::vector<domain::LessonScreen> parseScreens(
    const QJsonValue& value,
    const std::string& label,
    int& typingScreenCount) {
    if (!value.isArray() || value.toArray().isEmpty()) {
        throw std::runtime_error(label + " field 'screens' must be a non-empty array");
    }

    const QJsonArray array = value.toArray();
    std::vector<domain::LessonScreen> screens;
    screens.reserve(static_cast<std::size_t>(array.size()));
    std::unordered_set<std::string> screenIds;

    for (int i = 0; i < array.size(); ++i) {
        if (!array[i].isObject()) {
            throw std::runtime_error(
                label + " screen at index " + std::to_string(i) + " must be an object");
        }
        const QJsonObject object = array[i].toObject();
        domain::LessonScreen screen;
        screen.id = requiredString(object, QStringLiteral("id"), label + " screen");
        if (!screenIds.insert(screen.id).second) {
            throw std::runtime_error(
                label + " contains duplicate screen id '" + screen.id + "'");
        }
        screen.instruction = requiredString(
            object, QStringLiteral("instruction"), label + " screen '" + screen.id + "'");
        const std::string screenKind = requiredString(
            object, QStringLiteral("kind"), label + " screen '" + screen.id + "'");
        screen.kind = parseScreenKind(screenKind, label + " screen '" + screen.id + "'");

        const std::string screenLabel = label + " screen '" + screen.id + "'";
        const QJsonValue textValue = object.value(QStringLiteral("text"));
        const bool hasText = screen.kind == domain::LessonScreenKind::Typing ||
                             screen.kind == domain::LessonScreenKind::TimedTest ||
                             screen.kind == domain::LessonScreenKind::PersonalizedPractice;
        if (hasText) {
            // Enter and Tab are real keys, so a drill made only of them is valid; only empty or
            // all-space text is rejected.
            const QString rawText = textValue.toString();
            if (!textValue.isString() || rawText.isEmpty() ||
                rawText.count(QLatin1Char(' ')) == rawText.size()) {
                throw std::runtime_error(screenLabel + " is missing non-empty 'text'");
            }
            screen.text = textValue.toString().toStdString();
            if (screen.kind == domain::LessonScreenKind::Typing) {
                ++typingScreenCount;
            }
        } else if (!textValue.isUndefined()) {
            if (!textValue.isString()) {
                throw std::runtime_error(
                    label + " screen '" + screen.id + "' field 'text' must be a string");
            }
            screen.text = textValue.toString().toStdString();
        }

        const QJsonValue presentation = object.value(QStringLiteral("presentation"));
        if (!presentation.isUndefined()) {
            if (screen.kind != domain::LessonScreenKind::Typing) {
                throw std::runtime_error(screenLabel + " field 'presentation' is only valid for typing screens");
            }
            if (!presentation.isString()) {
                throw std::runtime_error(screenLabel + " field 'presentation' must be a string");
            }
            screen.presentation = parsePresentation(presentation.toString().toStdString(), screenLabel);
        }

        const QJsonValue naturalText = object.value(QStringLiteral("naturalText"));
        if (!naturalText.isUndefined()) {
            if (screen.kind != domain::LessonScreenKind::Typing && screen.kind != domain::LessonScreenKind::TimedTest &&
                screen.kind != domain::LessonScreenKind::PersonalizedPractice) {
                throw std::runtime_error(screenLabel + " field 'naturalText' is only valid for screens with typed text");
            }
            if (!naturalText.isBool()) {
                throw std::runtime_error(screenLabel + " field 'naturalText' must be true or false");
            }
            screen.naturalText = naturalText.toBool();
        }

        const QJsonValue targetKey = object.value(QStringLiteral("targetKey"));
        if (!targetKey.isUndefined()) {
            if (screen.kind != domain::LessonScreenKind::Instruction) {
                throw std::runtime_error(screenLabel + " field 'targetKey' is only valid for instruction screens");
            }
            screen.targetKey = targetKey.isString() ? targetKey.toString().trimmed().toStdString() : "";
            if (screen.targetKey.empty()) {
                throw std::runtime_error(screenLabel + " field 'targetKey' must be a non-empty string");
            }
        }
        const QJsonValue targetShifted = object.value(QStringLiteral("targetShifted"));
        if (!targetShifted.isUndefined()) {
            if (!targetShifted.isBool()) {
                throw std::runtime_error(screenLabel + " field 'targetShifted' must be true or false");
            }
            if (screen.targetKey.empty()) {
                throw std::runtime_error(screenLabel + " field 'targetShifted' needs a 'targetKey'");
            }
            screen.targetShifted = targetShifted.toBool();
        }

        screen.minimumWords = optionalPositiveInt(object, QStringLiteral("minimumWords"), screenLabel);
        screen.timeLimitSeconds = optionalPositiveInt(object, QStringLiteral("timeLimitSeconds"), screenLabel);
        if (screen.kind == domain::LessonScreenKind::FreeResponse && screen.minimumWords == 0) {
            throw std::runtime_error(screenLabel + " needs a positive 'minimumWords'");
        }
        if (screen.kind != domain::LessonScreenKind::FreeResponse && screen.minimumWords != 0) {
            throw std::runtime_error(screenLabel + " field 'minimumWords' is only valid for freeResponse screens");
        }
        if (screen.kind == domain::LessonScreenKind::TimedTest && screen.timeLimitSeconds == 0) {
            throw std::runtime_error(screenLabel + " needs a positive 'timeLimitSeconds'");
        }
        if (screen.kind != domain::LessonScreenKind::TimedTest &&
            screen.kind != domain::LessonScreenKind::PersonalizedPractice && screen.timeLimitSeconds != 0) {
            throw std::runtime_error(
                screenLabel + " field 'timeLimitSeconds' is only valid for timedTest and personalizedPractice screens");
        }
        screens.push_back(std::move(screen));
    }
    return screens;
}

domain::LessonCompletionCriteria parseCompletion(
    const QJsonValue& value,
    const std::string& label,
    int typingScreenCount) {
    if (!value.isObject()) {
        throw std::runtime_error(label + " is missing object field 'completion'");
    }
    const QJsonObject object = value.toObject();
    const QJsonValue accuracy = object.value(QStringLiteral("minimumAccuracyPercent"));
    const QJsonValue screenCount = object.value(QStringLiteral("minimumTypingScreens"));
    if (!accuracy.isDouble()) {
        throw std::runtime_error(
            label + " completion field 'minimumAccuracyPercent' must be a number");
    }
    if (!screenCount.isDouble() || screenCount.toInt(-1) < 0) {
        throw std::runtime_error(
            label + " completion field 'minimumTypingScreens' must be a non-negative integer");
    }
    const double accuracyValue = accuracy.toDouble();
    const int requiredScreens = screenCount.toInt(-1);
    if (accuracyValue < 0.0 || accuracyValue > 100.0) {
        throw std::runtime_error(
            label + " completion field 'minimumAccuracyPercent' must be between 0 and 100");
    }
    if (requiredScreens > typingScreenCount) {
        throw std::runtime_error(
            label + " completion requires more typing screens than the lesson contains");
    }
    return {accuracyValue, requiredScreens};
}

domain::Lesson parseLesson(const QJsonValue& value, int index) {
    if (!value.isObject()) {
        throw std::runtime_error("Lesson at index " + std::to_string(index) + " must be an object");
    }
    const QJsonObject object = value.toObject();
    domain::Lesson lesson;
    lesson.id = requiredString(object, QStringLiteral("id"), lessonLabel({}, index));
    const std::string label = lessonLabel(lesson.id, index);
    lesson.title = requiredString(object, QStringLiteral("title"), label);

    const QJsonValue order = object.value(QStringLiteral("order"));
    if (!order.isDouble() || order.toInt(-1) < 1) {
        throw std::runtime_error(label + " field 'order' must be a positive integer");
    }
    lesson.order = order.toInt();

    const QJsonValue unitId = object.value(QStringLiteral("unitId"));
    if (!unitId.isUndefined() && !unitId.isString()) {
        throw std::runtime_error(label + " field 'unitId' must be a string when provided");
    }
    lesson.unitId = unitId.toString().trimmed().toStdString();

    const QJsonValue chapterId = object.value(QStringLiteral("chapterId"));
    const QJsonValue chapterTitle = object.value(QStringLiteral("chapterTitle"));
    if ((!chapterId.isUndefined() && !chapterId.isString()) ||
        (!chapterTitle.isUndefined() && !chapterTitle.isString())) {
        throw std::runtime_error(label + " fields 'chapterId' and 'chapterTitle' must be strings when provided");
    }
    lesson.chapterId = chapterId.toString().trimmed().toStdString();
    lesson.chapterTitle = chapterTitle.toString().trimmed().toStdString();
    if (lesson.chapterId.empty() != lesson.chapterTitle.empty()) {
        throw std::runtime_error(label + " must provide both 'chapterId' and 'chapterTitle', or neither");
    }

    lesson.kind = parseLessonKind(
        requiredString(object, QStringLiteral("kind"), label), label);
    lesson.targetKeys = parseStringArray(
        object.value(QStringLiteral("targetKeys")), "targetKeys", label, true);
    lesson.previouslyLearnedKeys = parseStringArray(
        object.value(QStringLiteral("previouslyLearnedKeys")), "previouslyLearnedKeys", label, false);
    lesson.instruction = requiredString(object, QStringLiteral("instruction"), label);
    lesson.fingerGuidance = requiredString(object, QStringLiteral("fingerGuidance"), label);

    int typingScreenCount = 0;
    lesson.screens = parseScreens(object.value(QStringLiteral("screens")), label, typingScreenCount);
    lesson.completion = parseCompletion(
        object.value(QStringLiteral("completion")), label, typingScreenCount);
    lesson.reviewOf = parseStringArray(object.value(QStringLiteral("reviewOf")), "reviewOf", label, false);

    if (lesson.kind == domain::LessonKind::CumulativeReview && lesson.reviewOf.empty()) {
        throw std::runtime_error(label + " cumulative review must reference at least one lesson in 'reviewOf'");
    }
    if (lesson.kind != domain::LessonKind::CumulativeReview && !lesson.reviewOf.empty()) {
        throw std::runtime_error(label + " field 'reviewOf' is only valid for cumulativeReview lessons");
    }
    return lesson;
}

}  // namespace

std::vector<domain::Lesson> JsonLessonContentRepository::loadFromFile(const std::string& filePath) {
    QFile file(QString::fromStdString(filePath));
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            "Failed to open lesson content file '" + filePath + "': " +
            file.errorString().toStdString());
    }
    const QByteArray bytes = file.readAll();
    try {
        return parseJson(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    } catch (const std::exception& ex) {
        throw std::runtime_error("Invalid lesson content file '" + filePath + "': " + ex.what());
    }
}

std::vector<domain::Lesson> JsonLessonContentRepository::parseJson(std::string_view jsonUtf8) {
    const QByteArray raw(jsonUtf8.data(), static_cast<qsizetype>(jsonUtf8.size()));
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        const std::string reason = parseError.error != QJsonParseError::NoError
                                       ? parseError.errorString().toStdString() + " at offset " +
                                             std::to_string(parseError.offset)
                                       : "root JSON value must be an object";
        throw std::runtime_error("Malformed lesson JSON: " + reason);
    }

    const QJsonObject root = document.object();
    const QJsonValue schemaVersion = root.value(QStringLiteral("schemaVersion"));
    if (!schemaVersion.isDouble() || schemaVersion.toInt(-1) != kCurrentSchemaVersion) {
        throw std::runtime_error(
            "Lesson JSON must use schemaVersion " + std::to_string(kCurrentSchemaVersion));
    }
    const QJsonValue lessonsValue = root.value(QStringLiteral("lessons"));
    if (!lessonsValue.isArray() || lessonsValue.toArray().isEmpty()) {
        throw std::runtime_error("Lesson JSON must contain a non-empty 'lessons' array");
    }

    const QJsonArray lessonArray = lessonsValue.toArray();
    std::vector<domain::Lesson> lessons;
    lessons.reserve(static_cast<std::size_t>(lessonArray.size()));
    std::unordered_set<std::string> ids;
    std::unordered_set<int> orders;

    for (int i = 0; i < lessonArray.size(); ++i) {
        domain::Lesson lesson = parseLesson(lessonArray[i], i);
        if (!ids.insert(lesson.id).second) {
            throw std::runtime_error("Duplicate lesson id: '" + lesson.id + "'");
        }
        if (!orders.insert(lesson.order).second) {
            throw std::runtime_error("Duplicate lesson order: " + std::to_string(lesson.order));
        }
        lessons.push_back(std::move(lesson));
    }

    for (const domain::Lesson& lesson : lessons) {
        for (const std::string& reviewId : lesson.reviewOf) {
            if (reviewId == lesson.id || ids.find(reviewId) == ids.end()) {
                throw std::runtime_error(
                    "Unknown lesson in reviewOf for lesson '" + lesson.id + "': '" +
                    reviewId + "'");
            }
        }
    }

    std::sort(lessons.begin(), lessons.end(), [](const domain::Lesson& left, const domain::Lesson& right) {
        return left.order < right.order;
    });
    return lessons;
}

JsonLessonContentRepository::JsonLessonContentRepository(const std::string& filePath)
    : lessons_(loadFromFile(filePath)) {}

}  // namespace typing::infrastructure
