#include "CountySimCore/Construction.h"

#include "CountySimCore/ContentRegistry.h"

#include <utility>

namespace county::sim {

std::string_view to_string(ModuleKind kind) noexcept {
    switch (kind) {
        case ModuleKind::Foundation: return "foundation";
        case ModuleKind::Floor: return "floor";
        case ModuleKind::Wall: return "wall";
        case ModuleKind::DoorFrame: return "door_frame";
        case ModuleKind::Roof: return "roof";
        default: return "unknown";
    }
}

namespace {

// Canonical module ids used to look up a ContentRegistry definition for a
// ModuleKind. These match the construction_definitions.json module keys.
constexpr std::string_view module_kind_id(ModuleKind kind) noexcept {
    switch (kind) {
        case ModuleKind::Foundation: return "foundation";
        case ModuleKind::Floor: return "floor";
        case ModuleKind::Wall: return "wall";
        case ModuleKind::DoorFrame: return "door_frame";
        case ModuleKind::Roof: return "roof";
        default: return {};
    }
}

// Built-in starter-kit fallback used when no ContentRegistry is attached or
// when the registry has no definition for the requested kind. Preserves the
// pre-A008 hard-coded dimensions and material bills.
std::optional<ModuleDef> builtin_module_def(ModuleKind kind) {
    switch (kind) {
        case ModuleKind::Foundation: {
            ModuleDef def;
            def.kind = kind;
            def.width_cm = 200;
            def.depth_cm = 200;
            def.height_cm = 30;
            // 4 concrete units per CON-02 starter table.
            const auto concrete = DefinitionId::parse("item.concrete");
            const auto units = Quantity::make(4);
            if (!concrete || !units) return std::nullopt;
            def.bill.push_back({*concrete, *units});
            return def;
        }
        case ModuleKind::Floor:
        case ModuleKind::Wall:
        case ModuleKind::Roof: {
            ModuleDef def;
            def.kind = kind;
            if (kind == ModuleKind::Floor) {
                def.width_cm = 200;
                def.depth_cm = 200;
                def.height_cm = 10;
            } else if (kind == ModuleKind::Wall) {
                def.width_cm = 200;
                def.depth_cm = 10;
                def.height_cm = 300;
            } else {
                def.width_cm = 200;
                def.depth_cm = 200;
                def.height_cm = 10;
            }
            // 2 lumber + 1 fasteners for floor/roof, 2 lumber + 1 fasteners
            // for wall per CON-02 (wall is 2x3m with the same bill).
            const auto lumber = DefinitionId::parse("item.lumber");
            const auto fasteners = DefinitionId::parse("item.fasteners");
            const auto two = Quantity::make(2);
            const auto one = Quantity::make(1);
            if (!lumber || !fasteners || !two || !one) return std::nullopt;
            def.bill.push_back({*lumber, *two});
            def.bill.push_back({*fasteners, *one});
            return def;
        }
        case ModuleKind::DoorFrame: {
            ModuleDef def;
            def.kind = kind;
            def.width_cm = 100;
            def.depth_cm = 10;
            def.height_cm = 200;
            // 1 lumber per CON-02 door bill; door frame is 2 lumber.
            const auto lumber = DefinitionId::parse("item.lumber");
            const auto two = Quantity::make(2);
            if (!lumber || !two) return std::nullopt;
            def.bill.push_back({*lumber, *two});
            return def;
        }
        default:
            return std::nullopt;
    }
}

} // namespace

std::optional<ModuleDef> module_def(ModuleKind kind) {
    return builtin_module_def(kind);
}

// Registry-aware resolution: prefer validated definition data, fall back to
// the built-in starter-kit table. Used by ConstructionRegistry::place_module.
std::optional<ModuleDef> resolve_module_def(ModuleKind kind, const ContentRegistry* registry) {
    if (registry && registry->has_construction_data()) {
        const auto id = module_kind_id(kind);
        if (!id.empty()) {
            if (const auto content = registry->module(std::string(id))) {
                ModuleDef def;
                def.kind = kind;
                def.width_cm = content->width_cm;
                def.depth_cm = content->depth_cm;
                def.height_cm = content->height_cm;
                def.bill = content->bill;
                return def;
            }
        }
    }
    return builtin_module_def(kind);
}

bool ParcelBounds::contains(std::int64_t x_cm, std::int64_t y_cm) const noexcept {
    return x_cm >= min_x_cm && x_cm < max_x_cm && y_cm >= min_y_cm && y_cm < max_y_cm;
}

bool ParcelBounds::contains(
    std::int64_t x_cm, std::int64_t y_cm,
    std::int64_t width_cm, std::int64_t depth_cm) const noexcept {
    return contains(x_cm, y_cm) && contains(x_cm + width_cm, y_cm + depth_cm);
}

bool ConstructionRegistry::register_parcel(EntityId parcel_id, ParcelBounds bounds) {
    if (parcel_id.is_nil()) return false;
    if (parcels_.count(parcel_id) != 0) return false;
    if (bounds.max_x_cm <= bounds.min_x_cm || bounds.max_y_cm <= bounds.min_y_cm) return false;

    ParcelState state;
    state.parcel_id = parcel_id;
    state.bounds = bounds;
    parcels_.emplace(parcel_id, state);
    return true;
}

ConstructionError ConstructionRegistry::claim_parcel(
    EntityId command_id, EntityId actor_id, EntityId parcel_id, SimTime at) {
    (void)at;
    if (command_id.is_nil()) return ConstructionError::InvalidCommandId;
    if (parcel_id.is_nil()) return ConstructionError::InvalidParcel;

    // Claim receipt fingerprint: parcel + actor.
    PayloadFingerprint fingerprint{};
    const auto& parcel_bytes = parcel_id.bytes();
    const auto& actor_bytes = actor_id.bytes();
    for (std::size_t index = 0; index < 16; ++index) {
        fingerprint[index] = parcel_bytes[index];
        fingerprint[16 + index] = actor_bytes[index];
    }
    switch (receipts_.classify(command_id, actor_id, fingerprint)) {
        case ReceiptDecision::NewCommand:
            break;
        case ReceiptDecision::ReplayOriginal:
            return ConstructionError::None;
        case ReceiptDecision::IdempotencyConflict:
            return ConstructionError::IdempotencyConflict;
        case ReceiptDecision::InvalidCommandId:
            return ConstructionError::InvalidCommandId;
    }

    const auto found = parcels_.find(parcel_id);
    if (found == parcels_.end()) return ConstructionError::InvalidParcel;
    if (!found->second.owner_id.is_nil()) return ConstructionError::Unauthorized;

    found->second.owner_id = actor_id;
    found->second.revision += 1;
    (void)receipts_.record({command_id, actor_id, fingerprint, next_sequence_++});
    return ConstructionError::None;
}

std::optional<ParcelState> ConstructionRegistry::parcel(EntityId parcel_id) const {
    const auto found = parcels_.find(parcel_id);
    if (found == parcels_.end()) return std::nullopt;
    return found->second;
}

bool ConstructionRegistry::support_satisfied(
    const ParcelState& parcel, ModuleKind kind,
    std::int64_t x_cm, std::int64_t y_cm) const {
    switch (kind) {
        case ModuleKind::Foundation:
            // Terrain-supported: always satisfied on registered ground.
            return true;
        case ModuleKind::Floor:
        case ModuleKind::Wall:
        case ModuleKind::DoorFrame:
        case ModuleKind::Roof:
            // Starter-kit rule: supported when any foundation footprint
            // contains this module origin (floor on foundation; wall on
            // foundation or floor; roof only over a wall/floor path).
            for (const auto& [module_id, module] : modules_) {
                (void)module_id;
                if (module.parcel_id != parcel.parcel_id) continue;
                if (module.kind != ModuleKind::Foundation && kind != ModuleKind::Roof) continue;
                if (kind == ModuleKind::Roof && module.kind == ModuleKind::Foundation) continue;
                if (module.x_cm == x_cm && module.y_cm == y_cm) return true;
                if (kind == ModuleKind::Roof && module.kind == ModuleKind::Wall) {
                    // Roof needs a wall/floor path below at the same cell.
                    continue;
                }
            }
            // Roof also accepts a floor at the same cell.
            if (kind == ModuleKind::Roof) {
                for (const auto& [module_id, module] : modules_) {
                    (void)module_id;
                    if (module.parcel_id != parcel.parcel_id) continue;
                    if (module.kind == ModuleKind::Floor &&
                        module.x_cm == x_cm && module.y_cm == y_cm) return true;
                }
            }
            return false;
        default:
            return false;
    }
}

bool ConstructionRegistry::overlaps_existing(
    const ParcelState& parcel, ModuleKind kind,
    std::int64_t x_cm, std::int64_t y_cm) const {
    // Starter-kit stacking is layered: foundation (ground), floor (on
    // foundation), wall/door (on floor edge), roof (on wall/floor). Two
    // modules overlap only when they occupy the same cell AND the same
    // layer; different-layer modules at one cell compose the structure.
    const auto same_layer = [](ModuleKind a, ModuleKind b) {
        if (a == b) return true;
        // Wall and door frame share the wall layer.
        return (a == ModuleKind::Wall || a == ModuleKind::DoorFrame) &&
               (b == ModuleKind::Wall || b == ModuleKind::DoorFrame);
    };
    const auto def = module_def(kind);
    if (!def) return true;
    for (const auto& [module_id, module] : modules_) {
        (void)module_id;
        if (module.parcel_id != parcel.parcel_id) continue;
        if (!same_layer(kind, module.kind)) continue;
        const auto other = module_def(module.kind);
        if (!other) continue;
        const bool overlap_x = x_cm < module.x_cm + other->width_cm &&
                               module.x_cm < x_cm + def->width_cm;
        const bool overlap_y = y_cm < module.y_cm + other->depth_cm &&
                               module.y_cm < y_cm + def->depth_cm;
        if (overlap_x && overlap_y) return true;
    }
    return false;
}

PlacementResult ConstructionRegistry::place_module(
    EntityId command_id,
    EntityId actor_id,
    EntityId parcel_id,
    ModuleKind kind,
    std::int64_t x_cm,
    std::int64_t y_cm,
    std::int64_t rotation_degrees,
    EntityId payer_wallet_id,
    EntityId treasury_wallet_id,
    SimTime at) {
    PlacementResult result;

    if (command_id.is_nil()) {
        result.error = ConstructionError::InvalidCommandId;
        return result;
    }

    // Fingerprint: parcel + kind + snapped position + rotation + actor.
    const auto snapped_x = x_cm - (x_cm % 200);
    const auto snapped_y = y_cm - (y_cm % 200);
    PayloadFingerprint fingerprint{};
    const auto& parcel_bytes = parcel_id.bytes();
    const auto& actor_bytes = actor_id.bytes();
    const auto packed =
        (static_cast<std::uint64_t>(kind) << 56) |
        ((static_cast<std::uint64_t>(static_cast<std::uint64_t>(snapped_x) & 0xffff'ffffu)) ^
         (static_cast<std::uint64_t>(static_cast<std::uint64_t>(snapped_y) & 0xffff'ffffu) << 8) ^
         (static_cast<std::uint64_t>(rotation_degrees) << 40));
    const auto packed_bytes = packed;
    for (std::size_t index = 0; index < 8; ++index) {
        fingerprint[index] = static_cast<std::uint8_t>((packed_bytes >> (index * 8)) & 0xffu);
    }
    for (std::size_t index = 0; index < 16; ++index) {
        fingerprint[8 + index] = parcel_bytes[index];
        fingerprint[24 + index] = actor_bytes[index];
    }
    switch (receipts_.classify(command_id, actor_id, fingerprint)) {
        case ReceiptDecision::NewCommand:
            break;
        case ReceiptDecision::ReplayOriginal: {
            const auto receipt = receipts_.find(command_id);
            result.error = ConstructionError::None;
            if (receipt) {
                result.committed_sequence = receipt->committed_sequence;
            }
            // The module already exists from the original commit; return it
            // so callers (UI projections) receive the same module id.
            for (const auto& [module_id, module] : modules_) {
                if (module.placed_by_command == command_id) {
                    result.module_id = module_id;
                    break;
                }
            }
            return result;
        }
        case ReceiptDecision::IdempotencyConflict:
            result.error = ConstructionError::IdempotencyConflict;
            return result;
        case ReceiptDecision::InvalidCommandId:
            result.error = ConstructionError::InvalidCommandId;
            return result;
    }

    const auto def = resolve_module_def(kind, content_registry_);
    if (!def) {
        result.error = ConstructionError::BadModuleKind;
        return result;
    }
    if (rotation_degrees % 90 != 0 || rotation_degrees < 0 || rotation_degrees >= 360) {
        result.error = ConstructionError::BadRotation;
        return result;
    }

    const auto parcel_found = parcels_.find(parcel_id);
    if (parcel_found == parcels_.end()) {
        result.error = ConstructionError::InvalidParcel;
        return result;
    }
    const auto& parcel = parcel_found->second;
    if (parcel.owner_id.is_nil()) {
        result.error = ConstructionError::NotClaimed;
        return result;
    }
    if (parcel.owner_id != actor_id) {
        result.error = ConstructionError::Unauthorized;
        return result;
    }

    // Footprint within parcel bounds including the module extent (CON-01/02).
    const auto footprint_w = rotation_degrees % 180 == 0 ? def->width_cm : def->depth_cm;
    const auto footprint_d = rotation_degrees % 180 == 0 ? def->depth_cm : def->width_cm;
    if (!parcel.bounds.contains(snapped_x, snapped_y, footprint_w, footprint_d)) {
        result.error = ConstructionError::OutOfBounds;
        return result;
    }
    if (overlaps_existing(parcel, kind, snapped_x, snapped_y)) {
        result.error = ConstructionError::Overlap;
        return result;
    }
    if (!support_satisfied(parcel, kind, snapped_x, snapped_y)) {
        result.error = ConstructionError::Unsupported;
        return result;
    }

    // Atomic bill debit through the shared Bank. Bill total is a single
    // aggregated cost; the starter kit uses one lumber-type line so the
    // transfer is one command. Failures here leave no placed module.
    // Unit prices resolve from the attached ContentRegistry item table when
    // present; otherwise the built-in starter-kit prices apply as fallback.
    std::int64_t bill_total = 0;
    for (const auto& [item, quantity] : def->bill) {
        std::int64_t unit = 0;
        if (content_registry_) {
            if (const auto price = content_registry_->item_unit_price(item)) {
                unit = *price;
            }
        }
        if (unit == 0) {
            // Built-in starter-kit fallback prices (minor units).
            if (item.value() == "item.lumber") unit = 120;
            else if (item.value() == "item.concrete") unit = 200;
            else if (item.value() == "item.fasteners") unit = 40;
        }
        const auto line = Money::checked_multiply(Money::from_minor_units(unit), quantity.units());
        if (!line) {
            result.error = ConstructionError::InvalidAmount;
            return result;
        }
        const auto total = Money::checked_add(Money::from_minor_units(bill_total), *line);
        if (!total) {
            result.error = ConstructionError::InvalidAmount;
            return result;
        }
        bill_total = total->minor_units();
    }
    const auto tx = bank_->transfer(command_id, actor_id, payer_wallet_id,
                                    treasury_wallet_id, bill_total,
                                    std::string("build ") + std::string(to_string(kind)), at);
    if (tx.error != BankError::None) {
        result.error = tx.error == BankError::InsufficientFunds
                           ? ConstructionError::InvalidAmount
                           : ConstructionError::InvalidCommandId;
        return result;
    }

    const auto committed_sequence = next_sequence_++;
    const auto& cmd_bytes = command_id.bytes();
    EntityId::Bytes module_bytes{};
    for (std::size_t index = 0; index < 16; ++index) {
        module_bytes[index] = static_cast<std::uint8_t>(
            cmd_bytes[index] ^ static_cast<std::uint8_t>(committed_sequence >> ((index % 8) * 8)));
    }
    module_bytes[6] = static_cast<std::uint8_t>((module_bytes[6] & 0x0f) | 0x70);
    module_bytes[8] = static_cast<std::uint8_t>((module_bytes[8] & 0x3f) | 0x80);
    const EntityId module_id(module_bytes);

    PlacedModule placed;
    placed.module_id = module_id;
    placed.parcel_id = parcel_id;
    placed.placed_by_command = command_id;
    placed.kind = kind;
    placed.x_cm = snapped_x;
    placed.y_cm = snapped_y;
    placed.rotation_degrees = rotation_degrees;
    modules_.emplace(module_id, placed);
    parcel_found->second.revision += 1;

    (void)receipts_.record({command_id, actor_id, fingerprint, committed_sequence});

    result.error = ConstructionError::None;
    result.module_id = module_id;
    result.tx_id = tx.tx_id;
    result.committed_sequence = committed_sequence;
    return result;
}

std::optional<PlacedModule> ConstructionRegistry::module(EntityId module_id) const {
    const auto found = modules_.find(module_id);
    if (found == modules_.end()) return std::nullopt;
    return found->second;
}

std::vector<PlacedModule> ConstructionRegistry::modules_on_parcel(EntityId parcel_id) const {
    std::vector<PlacedModule> result;
    for (const auto& [module_id, module] : modules_) {
        (void)module_id;
        if (module.parcel_id == parcel_id) result.push_back(module);
    }
    return result;
}

void ConstructionRegistry::restore_parcel(const ParcelState& parcel) {
    parcels_.insert_or_assign(parcel.parcel_id, parcel);
}

void ConstructionRegistry::restore_module(const PlacedModule& module) {
    modules_.insert_or_assign(module.module_id, module);
}

std::vector<ParcelState> ConstructionRegistry::all_parcels() const {
    std::vector<ParcelState> result;
    result.reserve(parcels_.size());
    for (const auto& [id, state] : parcels_) {
        (void)id;
        result.push_back(state);
    }
    return result;
}

std::vector<PlacedModule> ConstructionRegistry::all_modules() const {
    std::vector<PlacedModule> result;
    result.reserve(modules_.size());
    for (const auto& [id, state] : modules_) {
        (void)id;
        result.push_back(state);
    }
    return result;
}

} // namespace county::sim
