#pragma once

#include "CountySimCore/Types.h"

#include <cstdint>
#include <span>
#include <vector>

namespace county::sim {

enum class ResidentActivity : std::uint8_t {
    Sleep,
    Home,
    CommutingToWork,
    Working,
    CommutingHome,
    Visiting,
    Dead
};

enum class ResidentEmployment : std::uint8_t { Unemployed, Employed, Retired };

struct HousingSite {
    EntityId home;
    std::uint16_t capacity = 1;
    bool operator==(const HousingSite&) const = default;
};

struct WorkplaceSite {
    EntityId workplace;
    std::uint16_t positions = 1;
    std::uint16_t shift_start_minute = 480;
    std::uint16_t shift_duration_minutes = 480;
    // Bits zero through six represent Monday through Sunday.
    std::uint8_t shift_days = 0x1f;
    bool operator==(const WorkplaceSite&) const = default;
};

struct PopulationConfig {
    std::uint64_t seed = 1;
    std::uint32_t limit = 500;
    std::vector<HousingSite> homes;
    std::vector<WorkplaceSite> workplaces;
    std::vector<EntityId> shopping_sites;
    bool operator==(const PopulationConfig&) const = default;
};

// High hunger/thirst are unmet needs. High energy is rested.
struct ResidentNeeds {
    std::uint16_t hunger = 0;
    std::uint16_t thirst = 0;
    std::uint16_t energy = 1000;
    bool operator==(const ResidentNeeds&) const = default;
};

struct ResidentState {
    EntityId id;
    EntityId household;
    EntityId home;
    EntityId workplace;
    EntityId wallet;
    EntityId vehicle;
    std::string first_name;
    std::string last_name;
    std::uint16_t age = 18;
    std::uint16_t appearance_index = 0;
    std::uint16_t sleep_start_minute = 1320;
    std::uint16_t sleep_duration_minutes = 480;
    std::uint8_t health = 100;
    ResidentEmployment employment = ResidentEmployment::Unemployed;
    ResidentActivity activity = ResidentActivity::Home;
    ResidentNeeds needs;
    EntityId destination;
    std::uint64_t last_meal_sequence = 0;
    bool operator==(const ResidentState&) const = default;
};

struct PopulationSnapshot {
    static constexpr std::uint32_t format_version = 1;
    std::uint32_t version = format_version;
    PopulationConfig config;
    std::int64_t minute = 0;
    std::vector<ResidentState> residents;
    bool operator==(const PopulationSnapshot&) const = default;
};

/** Bounded schedule owner. Actors represent its residents without settling economic commands. */
class COUNTYSIMCORE_API CountyPopulation {
public:
    static constexpr std::uint32_t max_residents = 2000;
    static constexpr std::int64_t tick_minutes = 15;
    static constexpr std::uint32_t default_step_budget = 96;

    bool generate(const PopulationConfig& config, std::int64_t initial_minute);
    /** Returns whether all complete intervals through absolute_minute were processed. */
    bool advance_to(std::int64_t absolute_minute, std::uint32_t max_steps = default_step_budget);
    bool set_health(EntityId id, std::uint8_t health);
    bool mark_dead(EntityId id);
    /** Completes a meal already paid for or withdrawn through the authoritative inventory owner. */
    bool acknowledge_meal(EntityId id, std::uint64_t committed_sequence);

    [[nodiscard]] const std::vector<ResidentState>& residents() const noexcept { return state_.residents; }
    [[nodiscard]] std::int64_t current_minute() const noexcept { return state_.minute; }
    [[nodiscard]] PopulationSnapshot capture() const { return state_; }
    bool restore(const PopulationSnapshot& snapshot);
    [[nodiscard]] std::vector<std::uint8_t> encode_checkpoint() const;
    bool restore_checkpoint(std::span<const std::uint8_t> bytes);

private:
    void plan(ResidentState& resident, bool update_needs);
    [[nodiscard]] const WorkplaceSite* workplace_for(EntityId id) const;

    PopulationSnapshot state_;
};

} // namespace county::sim
