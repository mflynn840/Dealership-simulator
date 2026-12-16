// Data-driven starter economy and construction tuning (A009). Pure C++20;
// no UObject or engine dependencies (ADR-0002). Replaces the hard-coded
// starter-kit literals that used to live inline in Construction.cpp with a
// single inspectable configuration struct whose defaults reproduce the
// pre-A009 behavior exactly. The Unreal bridge (UCountyStarterEconomySettings
// in CountyGameplayContracts) copies designer-tuned values from ini/config
// into this struct at world startup; CountySimCore itself never touches
// reflected types.
#pragma once

#include "CountySimCore/Types.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace county::sim {

// One starter-kit module tuning row: grid footprint and material bill used
// when no ContentRegistry definition supplies the module. Mirrors ModuleDef
// but stays independent of the resolution pipeline so config can be built
// and validated before any registry is attached.
struct StarterModuleConfig {
    std::string id;                 // canonical module id, e.g. "foundation"
    ModuleKind kind = ModuleKind::Foundation;
    std::int64_t width_cm = 200;
    std::int64_t depth_cm = 200;
    std::int64_t height_cm = 30;
    // Material bill: item definition id -> quantity.
    std::vector<std::pair<DefinitionId, Quantity>> bill;
};

// Tuning configuration for the starter economy slice. Defaults reproduce the
// pre-A009 hard-coded behavior; every field is overridable through the
// Unreal settings bridge without recompiling gameplay code.
struct StarterEconomyConfig {
    // CON-02 two-metre construction grid: placement origins snap to multiples
    // of this cell size in centimetres.
    std::int64_t grid_cell_cm = 200;

    // Rotation rule: placements must be a multiple of this many degrees and
    // fall inside [0, 360).
    std::int64_t rotation_step_degrees = 90;

    // Built-in starter-kit fallback item unit prices (EC minor units) used
    // when no ContentRegistry item table prices the item. Keyed by
    // DefinitionId string, e.g. "item.lumber".
    std::map<std::string, std::int64_t> fallback_item_prices_minor_units = {
        {"item.lumber", 120},
        {"item.concrete", 200},
        {"item.fasteners", 40},
    };

    // Built-in starter-kit module table used when no ContentRegistry is
    // attached. Defaults match the pre-A009 built-in fallback bills.
    std::vector<StarterModuleConfig> starter_modules;
    
    StarterEconomyConfig() {
        StarterModuleConfig foundation;
        foundation.id = "foundation";
        foundation.kind = ModuleKind::Foundation;
        foundation.width_cm = 200;
        foundation.depth_cm = 200;
        foundation.height_cm = 30;
        foundation.bill.push_back({DefinitionId::parse("item.concrete").value(), Quantity::make(4).value_or(Quantity{})});
        
        StarterModuleConfig floor;
        floor.id = "floor";
        floor.kind = ModuleKind::Floor;
        floor.width_cm = 200;
        floor.depth_cm = 200;
        floor.height_cm = 10;
        floor.bill.push_back({DefinitionId::parse("item.lumber").value(), Quantity::make(2).value_or(Quantity{})});
        floor.bill.push_back({DefinitionId::parse("item.fasteners").value(), Quantity::make(1).value_or(Quantity{})});
        
        StarterModuleConfig wall;
        wall.id = "wall";
        wall.kind = ModuleKind::Wall;
        wall.width_cm = 200;
        wall.depth_cm = 10;
        wall.height_cm = 300;
        wall.bill.push_back({DefinitionId::parse("item.lumber").value(), Quantity::make(2).value_or(Quantity{})});
        wall.bill.push_back({DefinitionId::parse("item.fasteners").value(), Quantity::make(1).value_or(Quantity{})});
        
        StarterModuleConfig door_frame;
        door_frame.id = "door_frame";
        door_frame.kind = ModuleKind::DoorFrame;
        door_frame.width_cm = 100;
        door_frame.depth_cm = 10;
        door_frame.height_cm = 200;
        door_frame.bill.push_back({DefinitionId::parse("item.lumber").value(), Quantity::make(2).value_or(Quantity{})});
        
        StarterModuleConfig roof;
        roof.id = "roof";
        roof.kind = ModuleKind::Roof;
        roof.width_cm = 200;
        roof.depth_cm = 200;
        roof.height_cm = 10;
        roof.bill.push_back({DefinitionId::parse("item.lumber").value(), Quantity::make(2).value_or(Quantity{})});
        roof.bill.push_back({DefinitionId::parse("item.fasteners").value(), Quantity::make(1).value_or(Quantity{})});
        
        starter_modules.push_back(std::move(foundation));
        starter_modules.push_back(std::move(floor));
        starter_modules.push_back(std::move(wall));
        starter_modules.push_back(std::move(door_frame));
        starter_modules.push_back(std::move(roof));
    }

    // Resolves the fallback unit price for a bill item. Returns false when
    // the item has no configured fallback price.
    [[nodiscard]] bool fallback_item_price(const DefinitionId& item,
                                           std::int64_t& out_price) const;

    // Resolves the configured starter module row for a module kind. Returns
    // false when the kind has no configured row.
    [[nodiscard]] const StarterModuleConfig* starter_module(ModuleKind kind) const;
};

} // namespace county::sim