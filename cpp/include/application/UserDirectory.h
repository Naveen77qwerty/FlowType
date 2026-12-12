#pragma once

#include "application/ProgressRepository.h"

#include <memory>
#include <string>
#include <vector>

namespace typing::application {

/// The users who share this app, in the order they were added, and which one is using it now.
struct UserRoster {
    std::vector<std::string> ids;  ///< Never empty.
    std::string activeId;          ///< One of `ids`.
    std::string warning;           ///< Set when the saved list could not be read.
};

/// Application port: which users exist and where each one's progress is kept.
class UserDirectory {
public:
    virtual ~UserDirectory() = default;

    [[nodiscard]] virtual UserRoster load() = 0;
    [[nodiscard]] virtual ProgressSaveResult save(const UserRoster& roster) = 0;
    [[nodiscard]] virtual std::shared_ptr<ProgressRepository> repositoryFor(const std::string& id) = 0;
};

}  // namespace typing::application
