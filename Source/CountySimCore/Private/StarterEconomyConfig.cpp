// Data-driven starter economy tuning accessors (A009). Pure C++20; mirrors
// the defaults declared in StarterEconomyConfig.h.
#include "CountySimCore/StarterEconomyConfig.h"

namespace county::sim {

bool StarterEconomyConfig::fallback_item_price(const DefinitionId& item,
                                               std::int64_t& out_price) const {
    const auto found = fallback_item_prices_minor_units.find(item.value());
    if (found == fallback_item_prices_minor_units.end()) {
        return false;
    }
    out_price = found->second;
    return true;
}

const StarterModuleConfig* StarterEconomyConfig::starter_module(ModuleKind kind) const {
    for (const auto& row : starter_modules) {
        if (row.kind == kind) {
            return &row;
        }
    }
    return nullptr;
}

} // namespace county::sim