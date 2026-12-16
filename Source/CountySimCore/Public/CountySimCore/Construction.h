// Plot/parcel claims and a minimal starter construction kit.
// Pure C++20; no UObject or engine dependencies. Owns CON-01 (parcel claim,
// finite plots, deed/lease ownership) and the CON-02 starter kit placement
// rules (foundation/floor/wall/door/roof) with server-revalidatable bounds,
// support-graph checks, and atomic material billing through Bank transfers.
#pragma once

#include "CountySimCore/Bank.h"
#include "CountySimCore/StarterEconomyConfig.h"
#include "CountySimCore/Types.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace county::sim {

// Starter kit modules (CON-02). Bill items are DefinitionIds in ITEM_CATALOG.
enum class ModuleKind : std::uint8_t {
    Foundation,
    Floor,
    Wall,
    DoorFrame,
    Roof,
};

[[nodiscard]] std::string_view to_string(ModuleKind kind) noexcept;

// Two-metre grid dimensions and material bill per CON-02 starter kit.
struct ModuleDef {
    ModuleKind kind;
    std::int64_t width_cm = 0;
    std::int64_t depth_cm = 0;
    std::int64_t height_cm = 0;
    // Material bill: item definition id -> quantity.
    std::vector<std::pair<DefinitionId, Quantity>> bill;
};

[[nodiscard]] std::optional<ModuleDef> module_def(ModuleKind kind);

// Axis-aligned parcel bounds in world centimetres with 2m grid snapping.
struct ParcelBounds {
    std::int64_t min_x_cm = 0;
    std::int64_t min_y_cm = 0;
    std::int64_t max_x_cm = 0;
    std::int64_t max_y_cm = 0;

    [[nodiscard]] bool contains(std::int64_t x_cm, std::int64_t y_cm) const noexcept;
    [[nodiscard]] bool contains(std::int64_t x_cm, std::int64_t y_cm,
                                std::int64_t width_cm, std::int64_t depth_cm) const noexcept;
};

struct ParcelState {
    EntityId parcel_id;
    EntityId owner_id;          // EntityId{} while unclaimed
    EntityId lease_id;          // EntityId{} when owner-occupied
    ParcelBounds bounds;
    Revision revision = 0;
};

// Placed module on a parcel; revision bumped on every mutation.
struct PlacedModule {
    EntityId module_id;
    EntityId parcel_id;
    EntityId placed_by_command;  // idempotency receipt for replay lookups
    ModuleKind kind = ModuleKind::Foundation;
    std::int64_t x_cm = 0;      // world-space snapped origin
    std::int64_t y_cm = 0;
    std::int64_t rotation_degrees = 0;  // CON-02: 90° increments structural
    Revision revision = 0;
};

enum class ConstructionError : std::uint8_t {
    None,
    InvalidParcel,
    NotClaimed,
    Unauthorized,
    OutOfBounds,
    Overlap,
    Unsupported,          // support-graph violation (floor without foundation, etc.)
    BadRotation,
    InvalidCommandId,
    IdempotencyConflict,
    InvalidAmount,
    BadModuleKind,
};

struct PlacementResult {
    ConstructionError error = ConstructionError::None;
    EntityId module_id;
    EntityId tx_id;              // atomic material-debit transaction
    std::int64_t committed_sequence = 0;
};

// Authoritative parcel/construction registry. Bill debits go through the
// shared Bank so economy invariants hold in one place. When a ContentRegistry
// is attached, module dimensions, material bills and item unit prices are
// resolved from validated definition data instead of the built-in starter-kit
// literals (A008); without one, the attached StarterEconomyConfig supplies
// the tuning values (A009). Its defaults reproduce the pre-A009 literals, so
// behavior is identical until a designer overrides them through config.
class COUNTYSIMCORE_API ConstructionRegistry {
public:
    explicit ConstructionRegistry(Bank& bank) : bank_(&bank) {}

    // Attaches a validated content registry for data-driven module definitions
    // and item pricing. Passing nullptr restores the config-driven fallback.
    void set_content_registry(const class ContentRegistry* registry) noexcept {
        content_registry_ = registry;
    }
    [[nodiscard]] const class ContentRegistry* content_registry() const noexcept {
        return content_registry_;
    }

    // Attaches starter-economy tuning (grid cell, rotation step, fallback
    // prices, starter module table). Passing nullptr restores the built-in
    // defaults declared in StarterEconomyConfig.
    void set_starter_config(const class StarterEconomyConfig* config) noexcept {
        starter_config_ = config;
    }
    [[nodiscard]] const class StarterEconomyConfig* starter_config() const noexcept {
        return starter_config_;
    }

    // Registers a claimable plot. Fails on nil id or degenerate bounds.
    [[nodiscard]] bool register_parcel(EntityId parcel_id, ParcelBounds bounds);

    // Atomic claim; idempotent by command_id. Second claim by a different
    // actor on a claimed parcel is Unauthorized.
    [[nodiscard]] ConstructionError claim_parcel(
        EntityId command_id, EntityId actor_id, EntityId parcel_id, SimTime at);

    [[nodiscard]] std::optional<ParcelState> parcel(EntityId parcel_id) const;
    [[nodiscard]] std::size_t parcel_count() const noexcept { return parcels_.size(); }
    // Snapshot access for persistence adapters.
    [[nodiscard]] std::vector<ParcelState> all_parcels() const;
    [[nodiscard]] std::vector<PlacedModule> all_modules() const;
    // Persistence adapter restore: inserts state verbatim, no commands.
    void restore_parcel(const ParcelState& parcel);
    void restore_module(const PlacedModule& module);

    // Places a module. Validates bounds, 90° rotation, support graph and
    // overlap before debiting the bill atomically from the claimant's wallet
    // to the county treasury. Idempotent by command_id.
    [[nodiscard]] PlacementResult place_module(
        EntityId command_id,
        EntityId actor_id,
        EntityId parcel_id,
        ModuleKind kind,
        std::int64_t x_cm,
        std::int64_t y_cm,
        std::int64_t rotation_degrees,
        EntityId payer_wallet_id,
        EntityId treasury_wallet_id,
        SimTime at);

    [[nodiscard]] std::optional<PlacedModule> module(EntityId module_id) const;
    [[nodiscard]] std::size_t module_count() const noexcept { return modules_.size(); }

    // Modules on a parcel, ordered by module id for deterministic reads.
    [[nodiscard]] std::vector<PlacedModule> modules_on_parcel(EntityId parcel_id) const;

private:
    [[nodiscard]] bool support_satisfied(
        const ParcelState& parcel, ModuleKind kind,
        std::int64_t x_cm, std::int64_t y_cm) const;
    [[nodiscard]] bool overlaps_existing(
        const ParcelState& parcel, ModuleKind kind,
        std::int64_t x_cm, std::int64_t y_cm) const;

    Bank* bank_;
    const class ContentRegistry* content_registry_ = nullptr;
    const class StarterEconomyConfig* starter_config_ = nullptr;
    std::map<EntityId, ParcelState> parcels_;
    std::map<EntityId, PlacedModule> modules_;
    CommandReceiptRegistry receipts_;
    std::uint64_t next_sequence_ = 1;
};

} // namespace county::sim
