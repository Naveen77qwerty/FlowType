#pragma once

#include "application/ProgressRepository.h"

#include <string>

namespace typing::infrastructure {

/// Versioned local JSON persistence for UserProfile using atomic writes (QSaveFile).
/// Never stores raw typed text or API keys.
class JsonProgressRepository final : public application::ProgressRepository {
public:
    static constexpr int kCurrentSchemaVersion = 3;

    /// Returns a platform-appropriate path under QStandardPaths::AppDataLocation.
    [[nodiscard]] static std::string defaultFilePath();

    explicit JsonProgressRepository(std::string filePath = defaultFilePath());

    [[nodiscard]] const std::string& filePath() const noexcept { return filePath_; }

    [[nodiscard]] application::ProgressLoadResult load() override;
    [[nodiscard]] application::ProgressSaveResult save(const domain::UserProfile& profile) override;
    [[nodiscard]] application::ProgressSaveResult clear() override;

private:
    std::string filePath_;
};

}  // namespace typing::infrastructure
