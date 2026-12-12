#pragma once

#include "application/UserDirectory.h"

#include <memory>
#include <string>

namespace typing::infrastructure {

/// Keeps the user list in `users.json` and each user's progress in a JsonProgressRepository file next to it.
/// The first user is the one who used the app before there were several: their file is the existing `progress.json`.
class JsonUserDirectory final : public application::UserDirectory {
public:
    /// The folder JsonProgressRepository::defaultFilePath() lives in.
    [[nodiscard]] static std::string defaultDirectory();

    explicit JsonUserDirectory(std::string directory = defaultDirectory());

    [[nodiscard]] application::UserRoster load() override;
    [[nodiscard]] application::ProgressSaveResult save(const application::UserRoster& roster) override;
    [[nodiscard]] std::shared_ptr<application::ProgressRepository> repositoryFor(const std::string& id) override;

private:
    std::string directory_;
};

}  // namespace typing::infrastructure
