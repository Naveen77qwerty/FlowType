#include "infrastructure/JsonPracticeContentRepository.h"

#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QString>

#include <stdexcept>
#include <unordered_set>

namespace typing::infrastructure {

namespace {

domain::PracticeDifficulty parseDifficulty(const QString& value, int index, const std::string& id) {
    const QString lowered = value.trimmed().toLower();
    if (lowered == QStringLiteral("easy")) {
        return domain::PracticeDifficulty::Easy;
    }
    if (lowered == QStringLiteral("medium")) {
        return domain::PracticeDifficulty::Medium;
    }
    if (lowered == QStringLiteral("hard")) {
        return domain::PracticeDifficulty::Hard;
    }
    throw std::runtime_error(
        "Invalid practice prompt difficulty at index " + std::to_string(index) +
        " (id='" + id + "'): expected 'easy', 'medium', or 'hard', got '" +
        value.toStdString() + "'");
}

}  // namespace

std::vector<domain::PracticePrompt> JsonPracticeContentRepository::loadFromFile(
    const std::string& filePath) {
    QFile file(QString::fromStdString(filePath));
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(
            "Failed to open practice content file '" + filePath + "': " +
            file.errorString().toStdString());
    }
    const QByteArray bytes = file.readAll();
    try {
        return parseJson(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    } catch (const std::exception& ex) {
        throw std::runtime_error(
            "Invalid practice content file '" + filePath + "': " + ex.what());
    }
}

std::vector<domain::PracticePrompt> JsonPracticeContentRepository::parseJson(
    std::string_view jsonUtf8) {
    QJsonParseError parseError;
    const QByteArray raw(jsonUtf8.data(), static_cast<qsizetype>(jsonUtf8.size()));
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        const std::string reason = parseError.error != QJsonParseError::NoError
                                       ? (parseError.errorString().toStdString() + " at offset " +
                                          std::to_string(parseError.offset))
                                       : "root JSON value must be an object";
        throw std::runtime_error("Malformed practice JSON: " + reason);
    }

    const QJsonObject root = doc.object();
    if (!root.contains(QStringLiteral("prompts")) || !root.value(QStringLiteral("prompts")).isArray()) {
        throw std::runtime_error("Practice JSON must contain a 'prompts' array");
    }

    const QJsonArray array = root.value(QStringLiteral("prompts")).toArray();
    if (array.isEmpty()) {
        throw std::runtime_error("Practice JSON 'prompts' array cannot be empty");
    }

    std::vector<domain::PracticePrompt> prompts;
    prompts.reserve(static_cast<std::size_t>(array.size()));
    std::unordered_set<std::string> seenIds;

    for (int i = 0; i < array.size(); ++i) {
        if (!array[i].isObject()) {
            throw std::runtime_error(
                "Practice prompt at index " + std::to_string(i) + " must be a JSON object");
        }
        const QJsonObject obj = array[i].toObject();

        const std::string id = obj.value(QStringLiteral("id")).toString().trimmed().toStdString();
        const std::string category =
            obj.value(QStringLiteral("category")).toString().trimmed().toStdString();
        const QString difficultyStr = obj.value(QStringLiteral("difficulty")).toString();
        const std::string text = obj.value(QStringLiteral("text")).toString().trimmed().toStdString();

        if (id.empty()) {
            throw std::runtime_error(
                "Practice prompt at index " + std::to_string(i) + " is missing a non-empty 'id'");
        }
        if (!seenIds.insert(id).second) {
            throw std::runtime_error("Duplicate practice prompt id: '" + id + "'");
        }
        if (category.empty()) {
            throw std::runtime_error(
                "Practice prompt '" + id + "' is missing a non-empty 'category'");
        }
        if (text.empty()) {
            throw std::runtime_error(
                "Practice prompt '" + id + "' is missing a non-empty 'text'");
        }

        domain::PracticePrompt prompt;
        prompt.id = id;
        prompt.category = category;
        prompt.difficulty = parseDifficulty(difficultyStr, i, id);
        prompt.text = text;
        prompts.push_back(std::move(prompt));
    }

    return prompts;
}

JsonPracticeContentRepository::JsonPracticeContentRepository(const std::string& filePath)
    : pool_(loadFromFile(filePath)) {}

JsonPracticeContentRepository::JsonPracticeContentRepository(
    const std::string& filePath,
    std::uint64_t seed)
    : pool_(loadFromFile(filePath), seed) {}

}  // namespace typing::infrastructure
