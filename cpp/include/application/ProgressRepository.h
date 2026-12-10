#pragma once

#include "domain/UserProfile.h"

#include <string>

namespace typing::application {

enum class ProgressLoadStatus {
    Loaded,
    NotFound,
    MigratedFromOlderVersion,
    RecoveredFromError
};

struct ProgressLoadResult {
    domain::UserProfile profile;
    ProgressLoadStatus status = ProgressLoadStatus::NotFound;
    std::string warningMessage;
};

struct ProgressSaveResult {
    bool ok = true;
    std::string errorMessage;
};

/// Application port for loading, saving, and clearing versioned local progress.
class ProgressRepository {
public:
    virtual ~ProgressRepository() = default;

    [[nodiscard]] virtual ProgressLoadResult load() = 0;
    [[nodiscard]] virtual ProgressSaveResult save(const domain::UserProfile& profile) = 0;
    [[nodiscard]] virtual ProgressSaveResult clear() = 0;
};

}  // namespace typing::application
