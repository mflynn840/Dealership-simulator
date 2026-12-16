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
    std::vector<StarterModuleConfig> starter_modules = {
        {"foundation", ModuleKind::Foundation, 200, 200, 30,
         {{"item.concrete", Quantity::make(4).value_or(Quantity{})}}},
        {"floor", ModuleKind::Floor, 200, 200, 10,
         {{"item.lumber", Quantity::make(2).value_or(Quantity{})},
          {"item.fasteners", Quantity::make(1).value_or(Quantity{})}}},
        {"wall", ModuleKind::Wall, 200, 10, 300,
         {{"item.lumber", Quantity::make(2).value_or(Quantity{})},
          {"item.fasteners", Quantity::make(1).value_or(Quantity{})}}},
        {"door_frame", ModuleKind::DoorFrame, 100, 10, 200,
         {{"item.lumber", Quantity::make(2).value_or(Quantity{})}}},
        {"roof", ModuleKind::Roof, 200, 200, 10,
         {{"item.lumber", Quantity::make(2).value_or(Quantity{})},
          {"item.fasteners", Quantity::make(1).value_or(Quantity{})}}},
    };

    // Resolves the fallback unit price for a bill item. Returns false when
    // the item has no configured fallback price.
    [[nodiscard]] bool fallback_item_price(const DefinitionId& item,
                                           std::int64_t& out_price) const;

    // Resolves the configured starter module row for a module kind. Returns
    // false when the kind has no configured row.
    [[nodiscard]] const StarterModuleConfig* starter_module(ModuleKind kind) const;
};

} // namespace county::sim