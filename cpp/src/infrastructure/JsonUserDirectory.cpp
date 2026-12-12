#include "infrastructure/JsonUserDirectory.h"

#include "infrastructure/JsonProgressRepository.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QString>

#include <algorithm>
#include <utility>

namespace typing::infrastructure {

namespace {

const QString kDefaultId = QStringLiteral("default");

QString usersFilePath(const std::string& directory) {
    return QDir(QString::fromStdString(directory)).filePath(QStringLiteral("users.json"));
}

application::UserRoster defaultRoster(std::string warning = {}) {
    return {{kDefaultId.toStdString()}, kDefaultId.toStdString(), std::move(warning)};
}

}  // namespace

std::string JsonUserDirectory::defaultDirectory() {
    return QFileInfo(QString::fromStdString(JsonProgressRepository::defaultFilePath())).absolutePath().toStdString();
}

JsonUserDirectory::JsonUserDirectory(std::string directory) : directory_(std::move(directory)) {}

application::UserRoster JsonUserDirectory::load() {
    const QString path = usersFilePath(directory_);
    if (!QFileInfo::exists(path)) {
        return defaultRoster();
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return defaultRoster("Could not open the saved user list '" + path.toStdString() + "': " +
                             file.errorString().toStdString() + ". Showing the first user only.");
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return defaultRoster("The saved user list '" + path.toStdString() + "' was malformed (" +
                             parseError.errorString().toStdString() + "). Showing the first user only.");
    }

    // Ids become file names, so anything but plain lowercase letters, digits and dashes is dropped.
    static const QRegularExpression plainId(QStringLiteral("^[a-z0-9-]+$"));
    application::UserRoster roster;
    for (const QJsonValue& value : doc.object().value(QStringLiteral("users")).toArray()) {
        const std::string id = value.toString().toStdString();
        if (plainId.match(value.toString()).hasMatch() &&
            std::find(roster.ids.begin(), roster.ids.end(), id) == roster.ids.end()) {
            roster.ids.push_back(id);
        }
    }
    if (roster.ids.empty()) {
        return defaultRoster("The saved user list '" + path.toStdString() + "' had no users. Showing the first user only.");
    }
    roster.activeId = doc.object().value(QStringLiteral("activeUser")).toString().toStdString();
    if (std::find(roster.ids.begin(), roster.ids.end(), roster.activeId) == roster.ids.end()) {
        roster.activeId = roster.ids.front();
    }
    return roster;
}

application::ProgressSaveResult JsonUserDirectory::save(const application::UserRoster& roster) {
    const QDir directory(QString::fromStdString(directory_));
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        return {false, "Failed to create the folder '" + directory.absolutePath().toStdString() + "'"};
    }

    QJsonArray users;
    for (const std::string& id : roster.ids) {
        users.append(QString::fromStdString(id));
    }
    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), 1);
    root.insert(QStringLiteral("activeUser"), QString::fromStdString(roster.activeId));
    root.insert(QStringLiteral("users"), users);

    const QString path = usersFilePath(directory_);
    QSaveFile saveFile(path);
    if (!saveFile.open(QIODevice::WriteOnly)) {
        return {false, "Failed to open the user list '" + path.toStdString() + "' for writing: " +
                           saveFile.errorString().toStdString()};
    }
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (saveFile.write(payload) != payload.size()) {
        saveFile.cancelWriting();
        return {false, "Failed to write the user list to '" + path.toStdString() + "': " +
                           saveFile.errorString().toStdString()};
    }
    if (!saveFile.commit()) {
        return {false, "Failed to save the user list '" + path.toStdString() + "': " +
                           saveFile.errorString().toStdString()};
    }
    return {true, {}};
}

std::shared_ptr<application::ProgressRepository> JsonUserDirectory::repositoryFor(const std::string& id) {
    const QDir directory(QString::fromStdString(directory_));
    const QString file = QString::fromStdString(id) == kDefaultId
                             ? QStringLiteral("progress.json")
                             : QStringLiteral("users/%1.json").arg(QString::fromStdString(id));
    return std::make_shared<JsonProgressRepository>(directory.filePath(file).toStdString());
}

}  // namespace typing::infrastructure
