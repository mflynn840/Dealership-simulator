#include "CountySimCore/CountyPopulation.h"

#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <set>
#include <string_view>

namespace county::sim {
namespace {

constexpr std::int32_t day_minutes = 1440;
constexpr std::int32_t commute_minutes = 30;
constexpr std::uint16_t max_need = 1000;
constexpr std::size_t max_sites = 4096;
constexpr std::size_t max_checkpoint_bytes = 2 * 1024 * 1024;
constexpr std::uint32_t checkpoint_magic = 0x504e4345; // ECNP, little-endian
constexpr std::array<std::string_view, 16> first_names{
    "Alex", "Amari", "Casey", "Drew", "Eli", "Jamie", "Jules", "Kai",
    "Lee", "Morgan", "Noel", "Quinn", "Reese", "Robin", "Sage", "Taylor"
};
constexpr std::array<std::string_view, 16> last_names{
    "Allen", "Baker", "Brooks", "Chen", "Diaz", "Ford", "Gomez", "Hayes",
    "Jones", "Kim", "Lane", "Nguyen", "Patel", "Reed", "Singh", "Young"
};

std::uint64_t mix(std::uint64_t value) {
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31);
}

EntityId make_id(std::uint64_t first, std::uint64_t second) {
    EntityId::Bytes bytes{};
    for (std::size_t i = 0; i < 8; ++i) {
        bytes[i] = static_cast<std::uint8_t>(first >> (i * 8));
        bytes[8 + i] = static_cast<std::uint8_t>(second >> (i * 8));
    }
    // Application-defined UUID. Namespace and ordinal determine the value.
    bytes[6] = static_cast<std::uint8_t>((bytes[6] & 0x0f) | 0x80);
    bytes[8] = static_cast<std::uint8_t>((bytes[8] & 0x3f) | 0x80);
    return EntityId(bytes);
}

EntityId household_id(EntityId home, std::uint64_t seed) {
    auto value = seed;
    for (const auto byte : home.bytes()) {
        value = mix(value ^ byte ^ 0x9e3779b97f4a7c15ULL);
    }
    return make_id(value, mix(value ^ 0xf7b7af2cd0391f24ULL));
}

std::int32_t day_phase(std::int64_t minute) {
    return static_cast<std::int32_t>(minute % day_minutes);
}

std::int32_t elapsed_today(std::int32_t minute, std::int32_t start) {
    return (minute + day_minutes - start) % day_minutes;
}

std::uint16_t change_need(std::uint16_t value, std::int32_t delta) {
    return static_cast<std::uint16_t>(std::clamp(std::int32_t(value) + delta, 0, std::int32_t(max_need)));
}

bool normalize_config(PopulationConfig& config) {
    if (config.limit > CountyPopulation::max_residents || config.homes.size() > max_sites ||
        config.workplaces.size() > max_sites || config.shopping_sites.size() > max_sites) {
        return false;
    }
    std::ranges::sort(config.homes, {}, &HousingSite::home);
    std::ranges::sort(config.workplaces, {}, &WorkplaceSite::workplace);
    std::ranges::sort(config.shopping_sites);

    EntityId previous;
    for (const auto& home : config.homes) {
        if (home.home.is_nil() || home.home == previous || home.capacity == 0) return false;
        previous = home.home;
    }
    previous = {};
    for (const auto& work : config.workplaces) {
        if (work.workplace.is_nil() || work.workplace == previous || work.positions == 0 ||
            work.shift_start_minute >= day_minutes || work.shift_duration_minutes == 0 ||
            work.shift_duration_minutes > 16 * 60 || work.shift_days == 0 || work.shift_days > 0x7f) {
            return false;
        }
        previous = work.workplace;
    }
    previous = {};
    for (const auto& site : config.shopping_sites) {
        if (site.is_nil() || site == previous) return false;
        previous = site;
    }
    return true;
}

ResidentActivity work_activity(std::int64_t minute, const WorkplaceSite& workplace) {
    const auto day = minute / day_minutes;
    const auto phase = day_phase(minute);
    for (std::int32_t offset = -1; offset <= 1; ++offset) {
        if (day + offset < 0) continue;
        const auto weekday = static_cast<unsigned>((day + offset) % 7);
        if ((workplace.shift_days & (1u << weekday)) == 0) continue;
        const auto elapsed = phase - workplace.shift_start_minute - offset * day_minutes;
        if (elapsed >= -commute_minutes && elapsed < 0) return ResidentActivity::CommutingToWork;
        if (elapsed >= 0 && elapsed < workplace.shift_duration_minutes) return ResidentActivity::Working;
        if (elapsed >= workplace.shift_duration_minutes &&
            elapsed < workplace.shift_duration_minutes + commute_minutes) {
            return ResidentActivity::CommutingHome;
        }
    }
    return ResidentActivity::Home;
}

bool validate_residents(const PopulationSnapshot& snapshot) {
    if (snapshot.residents.size() > snapshot.config.limit) return false;
    std::set<EntityId> identities;
    std::map<EntityId, std::uint32_t> assigned_homes;
    std::map<EntityId, std::uint32_t> assigned_work;
    for (const auto& resident : snapshot.residents) {
        if (resident.id.is_nil() || !identities.insert(resident.id).second ||
            resident.first_name.empty() || resident.first_name.size() > 32 ||
            resident.last_name.empty() || resident.last_name.size() > 32 ||
            resident.age < 18 || resident.age > 120 || resident.appearance_index >= 32 ||
            resident.sleep_start_minute >= day_minutes || resident.sleep_duration_minutes > day_minutes ||
            resident.sleep_duration_minutes == 0 || resident.health > 100 ||
            resident.employment > ResidentEmployment::Retired || resident.activity > ResidentActivity::Dead ||
            resident.needs.hunger > max_need || resident.needs.thirst > max_need || resident.needs.energy > max_need ||
            (resident.health == 0) != (resident.activity == ResidentActivity::Dead) ||
            resident.household != household_id(resident.home, snapshot.config.seed)) {
            return false;
        }
        const auto home = std::ranges::lower_bound(snapshot.config.homes, resident.home, {}, &HousingSite::home);
        if (home == snapshot.config.homes.end() || home->home != resident.home ||
            ++assigned_homes[resident.home] > home->capacity) {
            return false;
        }
        if (resident.employment == ResidentEmployment::Employed) {
            const auto work = std::ranges::lower_bound(
                snapshot.config.workplaces, resident.workplace, {}, &WorkplaceSite::workplace);
            if (work == snapshot.config.workplaces.end() || work->workplace != resident.workplace ||
                ++assigned_work[resident.workplace] > work->positions) {
                return false;
            }
        } else if (!resident.workplace.is_nil()) {
            return false;
        }
        switch (resident.activity) {
        case ResidentActivity::Working:
        case ResidentActivity::CommutingToWork:
            if (resident.workplace.is_nil() || resident.destination != resident.workplace) return false;
            break;
        case ResidentActivity::Sleep:
        case ResidentActivity::Home:
        case ResidentActivity::CommutingHome:
            if (resident.destination != resident.home) return false;
            break;
        case ResidentActivity::Visiting:
            if (!std::ranges::binary_search(snapshot.config.shopping_sites, resident.destination)) return false;
            break;
        case ResidentActivity::Dead:
            if (!resident.destination.is_nil()) return false;
            break;
        }
    }
    return true;
}

struct Writer {
    std::vector<std::uint8_t> bytes;

    void number(std::uint64_t value, std::size_t width) {
        for (std::size_t i = 0; i < width; ++i) {
            bytes.push_back(static_cast<std::uint8_t>(value >> (i * 8)));
        }
    }
    void id(EntityId value) {
        bytes.insert(bytes.end(), value.bytes().begin(), value.bytes().end());
    }
    void name(std::string_view value) {
        number(value.size(), 1);
        bytes.insert(bytes.end(), value.begin(), value.end());
    }
};

struct Reader {
    std::span<const std::uint8_t> bytes;
    std::size_t position = 0;
    bool valid = true;

    std::uint64_t number(std::size_t width) {
        if (width > bytes.size() - position) {
            valid = false;
            return 0;
        }
        std::uint64_t value = 0;
        for (std::size_t i = 0; i < width; ++i) {
            value |= static_cast<std::uint64_t>(bytes[position++]) << (i * 8);
        }
        return value;
    }
    std::uint8_t u8() { return static_cast<std::uint8_t>(number(1)); }
    std::uint16_t u16() { return static_cast<std::uint16_t>(number(2)); }
    std::uint32_t u32() { return static_cast<std::uint32_t>(number(4)); }
    EntityId id() {
        EntityId::Bytes value{};
        for (auto& byte : value) byte = u8();
        return EntityId(value);
    }
    std::string name() {
        const auto length = u8();
        if (length > 32 || length > bytes.size() - position) {
            valid = false;
            return {};
        }
        std::string value;
        for (std::uint8_t i = 0; i < length; ++i) value.push_back(static_cast<char>(u8()));
        return value;
    }

    template<class T, class Read>
    bool array(std::vector<T>& values, std::size_t limit, Read read) {
        const auto count = u32();
        if (!valid || count > limit) return false;
        values.reserve(count);
        for (std::uint32_t n = 0; n < count && valid; ++n) values.push_back(read());
        return valid;
    }
};

} // namespace

bool CountyPopulation::generate(const PopulationConfig& config, std::int64_t initial_minute) {
    PopulationSnapshot candidate;
    candidate.config = config;
    candidate.minute = initial_minute;
    if (initial_minute < 0 || !normalize_config(candidate.config)) return false;
    std::size_t job = 0;
    std::uint16_t filled_positions = 0;
    candidate.residents.reserve(config.limit);
    for (const auto& home : candidate.config.homes) {
        for (std::uint32_t slot = 0; slot < home.capacity && candidate.residents.size() < config.limit; ++slot) {
            ResidentState resident;
            const auto ordinal = static_cast<std::uint64_t>(candidate.residents.size()) + 1;
            const auto random = mix(config.seed + ordinal * 0x9e3779b97f4a7c15ULL);
            resident.id = make_id(mix(config.seed ^ 0x55d67661b5875cb6ULL), random);
            resident.household = household_id(home.home, config.seed);
            resident.home = home.home;
            resident.destination = home.home;
            resident.first_name = first_names[random % first_names.size()];
            resident.last_name = last_names[mix(config.seed ^ resident.household.bytes()[15]) % last_names.size()];
            resident.age = static_cast<std::uint16_t>(18 + (random >> 8) % 62);
            resident.appearance_index = static_cast<std::uint16_t>((random >> 20) % 32);
            resident.sleep_start_minute = static_cast<std::uint16_t>(21 * 60 + ((random >> 26) % 10) * 15);
            resident.sleep_duration_minutes = static_cast<std::uint16_t>(420 + ((random >> 32) % 7) * 15);
            resident.needs.hunger = static_cast<std::uint16_t>((random >> 38) % 140);
            resident.needs.thirst = static_cast<std::uint16_t>((random >> 47) % 140);
            if (resident.age >= 67) {
                resident.employment = ResidentEmployment::Retired;
            } else if (job < candidate.config.workplaces.size()) {
                const auto& work = candidate.config.workplaces[job];
                resident.employment = ResidentEmployment::Employed;
                resident.workplace = work.workplace;
                if (++filled_positions >= work.positions) {
                    ++job;
                    filled_positions = 0;
                }
            }
            candidate.residents.push_back(std::move(resident));
        }
    }
    if (!validate_residents(candidate)) return false;
    state_ = std::move(candidate);
    for (auto& resident : state_.residents) plan(resident, false);
    return true;
}

const WorkplaceSite* CountyPopulation::workplace_for(EntityId id) const {
    const auto work = std::ranges::lower_bound(state_.config.workplaces, id, {}, &WorkplaceSite::workplace);
    return work != state_.config.workplaces.end() && work->workplace == id ? &*work : nullptr;
}

void CountyPopulation::plan(ResidentState& resident, bool update_needs) {
    if (resident.health == 0) return;
    if (update_needs) {
        const bool sleeping = resident.activity == ResidentActivity::Sleep;
        resident.needs.hunger = change_need(resident.needs.hunger, sleeping ? 2 : 7);
        resident.needs.thirst = change_need(resident.needs.thirst, sleeping ? 3 : 10);
        resident.needs.energy = change_need(resident.needs.energy, sleeping ? 36 : -10);
    }

    resident.destination = resident.home;
    resident.activity = ResidentActivity::Home;
    if (const auto* work = workplace_for(resident.workplace)) {
        resident.activity = work_activity(state_.minute, *work);
        if (resident.activity == ResidentActivity::Working || resident.activity == ResidentActivity::CommutingToWork) {
            resident.destination = work->workplace;
        }
        if (resident.activity != ResidentActivity::Home) return;
    }

    const auto phase = day_phase(state_.minute);
    const auto elapsed = elapsed_today(phase, resident.sleep_start_minute);
    if (elapsed < resident.sleep_duration_minutes) {
        resident.activity = ResidentActivity::Sleep;
        return;
    }

    // Budget and inventory reservations belong to the existing domain owners.
    // A visit is an intent; neither traveling nor waiting grants an item or a meal.
    const auto& sites = state_.config.shopping_sites;
    const auto errand_start = 10 * 60 + (resident.appearance_index % 16) * 30;
    if (!sites.empty() && resident.needs.hunger >= 340 && resident.needs.energy >= 180 &&
        phase >= errand_start && phase < errand_start + 60) {
        resident.activity = ResidentActivity::Visiting;
        resident.destination = sites[resident.appearance_index % sites.size()];
    }
}

bool CountyPopulation::advance_to(std::int64_t absolute_minute, std::uint32_t max_steps) {
    if (absolute_minute < state_.minute) return false;
    max_steps = std::min(max_steps, default_step_budget);
    while (absolute_minute - state_.minute >= tick_minutes && max_steps > 0) {
        state_.minute += tick_minutes;
        for (auto& resident : state_.residents) plan(resident, true);
        --max_steps;
    }
    return absolute_minute - state_.minute < tick_minutes;
}

bool CountyPopulation::mark_dead(EntityId id) {
    return set_health(id, 0);
}

bool CountyPopulation::set_health(EntityId id, std::uint8_t health) {
    if (health > 100) return false;
    auto resident = std::ranges::find(state_.residents, id, &ResidentState::id);
    if (resident == state_.residents.end()) return false;
    if (health > 0 && resident->activity == ResidentActivity::Dead) return false;
    resident->health = health;
    if (health == 0) {
        resident->activity = ResidentActivity::Dead;
        resident->destination = {};
    }
    return true;
}

bool CountyPopulation::acknowledge_meal(EntityId id, std::uint64_t committed_sequence) {
    auto resident = std::ranges::find(state_.residents, id, &ResidentState::id);
    if (resident == state_.residents.end() || resident->health == 0 ||
        committed_sequence <= resident->last_meal_sequence) {
        return false;
    }
    resident->last_meal_sequence = committed_sequence;
    resident->needs.hunger = change_need(resident->needs.hunger, -650);
    resident->needs.thirst = change_need(resident->needs.thirst, -300);
    return true;
}

bool CountyPopulation::restore(const PopulationSnapshot& snapshot) {
    if (snapshot.version != PopulationSnapshot::format_version || snapshot.minute < 0 ||
        snapshot.residents.size() > max_residents || snapshot.config.homes.size() > max_sites ||
        snapshot.config.workplaces.size() > max_sites || snapshot.config.shopping_sites.size() > max_sites) {
        return false;
    }
    auto candidate = snapshot;
    if (!normalize_config(candidate.config) || !validate_residents(candidate)) return false;
    state_ = std::move(candidate);
    return true;
}

std::vector<std::uint8_t> CountyPopulation::encode_checkpoint() const {
    Writer out;
    out.number(checkpoint_magic, 4);
    out.number(state_.version, 4);
    out.number(state_.minute, 8);
    out.number(state_.config.seed, 8);
    out.number(state_.config.limit, 4);
    out.number(state_.config.homes.size(), 4);
    for (const auto& site : state_.config.homes) {
        out.id(site.home);
        out.number(site.capacity, 2);
    }
    out.number(state_.config.workplaces.size(), 4);
    for (const auto& site : state_.config.workplaces) {
        out.id(site.workplace);
        out.number(site.positions, 2);
        out.number(site.shift_start_minute, 2);
        out.number(site.shift_duration_minutes, 2);
        out.number(site.shift_days, 1);
    }
    out.number(state_.config.shopping_sites.size(), 4);
    for (const auto& site : state_.config.shopping_sites) out.id(site);

    out.number(state_.residents.size(), 4);
    for (const auto& resident : state_.residents) {
        out.id(resident.id);
        out.id(resident.household);
        out.id(resident.home);
        out.id(resident.workplace);
        out.id(resident.destination);
        out.id(resident.wallet);
        out.id(resident.vehicle);
        out.name(resident.first_name);
        out.name(resident.last_name);
        out.number(resident.age, 2);
        out.number(resident.appearance_index, 2);
        out.number(resident.sleep_start_minute, 2);
        out.number(resident.sleep_duration_minutes, 2);
        out.number(resident.health, 1);
        out.number(static_cast<std::uint8_t>(resident.employment), 1);
        out.number(static_cast<std::uint8_t>(resident.activity), 1);
        out.number(resident.needs.hunger, 2);
        out.number(resident.needs.thirst, 2);
        out.number(resident.needs.energy, 2);
        out.number(resident.last_meal_sequence, 8);
    }
    return std::move(out.bytes);
}

bool CountyPopulation::restore_checkpoint(std::span<const std::uint8_t> bytes) {
    if (bytes.size() > max_checkpoint_bytes) return false;
    Reader in{bytes};
    if (in.u32() != checkpoint_magic) return false;

    PopulationSnapshot candidate;
    candidate.version = in.u32();
    const auto minute = in.number(8);
    if (candidate.version != PopulationSnapshot::format_version ||
        minute > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
        return false;
    }
    candidate.minute = static_cast<std::int64_t>(minute);
    candidate.config.seed = in.number(8);
    candidate.config.limit = in.u32();
    if (candidate.config.limit > max_residents) return false;
    if (!in.array(candidate.config.homes, max_sites, [&] { return HousingSite{in.id(), in.u16()}; }) ||
        !in.array(candidate.config.workplaces, max_sites, [&] {
            return WorkplaceSite{in.id(), in.u16(), in.u16(), in.u16(), in.u8()};
        }) ||
        !in.array(candidate.config.shopping_sites, max_sites, [&] { return in.id(); })) {
        return false;
    }
    if (!in.array(candidate.residents, candidate.config.limit, [&] {
        ResidentState resident;
        resident.id = in.id();
        resident.household = in.id();
        resident.home = in.id();
        resident.workplace = in.id();
        resident.destination = in.id();
        resident.wallet = in.id();
        resident.vehicle = in.id();
        resident.first_name = in.name();
        resident.last_name = in.name();
        resident.age = in.u16();
        resident.appearance_index = in.u16();
        resident.sleep_start_minute = in.u16();
        resident.sleep_duration_minutes = in.u16();
        resident.health = in.u8();
        resident.employment = static_cast<ResidentEmployment>(in.u8());
        resident.activity = static_cast<ResidentActivity>(in.u8());
        resident.needs.hunger = in.u16();
        resident.needs.thirst = in.u16();
        resident.needs.energy = in.u16();
        resident.last_meal_sequence = in.number(8);
        return resident;
    })) {
        return false;
    }
    return in.position == bytes.size() && restore(candidate);
}

} // namespace county::sim
