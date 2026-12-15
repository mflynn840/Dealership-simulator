// Durable file-backed WorldStore for the UE game instance. JSON on disk with
// atomic replace (write temp, rename) so a crash mid-write leaves the previous
// snapshot readable. SQLite remains the DB-01 decision for a later slice.
#pragma once

#include "CountySimCore/WorldStore.h"

#include <filesystem>

namespace county::sim {

class COUNTYSIMCORE_API JsonWorldStore final : public WorldStore {
public:
    explicit JsonWorldStore(std::filesystem::path file_path);

    [[nodiscard]] std::optional<WorldSnapshot> load() override;
    [[nodiscard]] bool commit_world(const WorldSnapshot& snapshot) override;

private:
    std::filesystem::path path_;
};

} // namespace county::sim
