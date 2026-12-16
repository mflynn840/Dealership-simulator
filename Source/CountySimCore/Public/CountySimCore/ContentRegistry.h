// Versioned runtime content registry for Config/CountyWorld/*.json (A008).
// Pure C++20; no UObject or engine dependencies. Loads the county domain
// definitions once at startup, validates their schema, resolves compatibility
// aliases, and exposes typed definitions to gameplay systems so starter
// construction costs and behaviors come from data instead of hard-coded
// literals (CORE_ARCHITECTURE: "Load definitions on startup, validate schema,
// unique IDs, positive quantities ... Static content definitions carry
// definitionVersion").
//
// Consumption model:
// - Gameplay systems query typed accessors (module definition, parcel price,
//   item price, blueprint total) instead of embedding literals.
// - ConstructionRegistry consumes module dimensions, material bills and item
//   prices through an optional content-registry pointer; when unset it keeps
//   its built-in starter-kit fallback so existing behavior is preserved.
// - The registry is read-only after load; world state (parcels, modules,
//   wallets) stays owned by ConstructionRegistry/Bank.
#pragma once

#include "CountySimCore/Construction.h"
#include "CountySimCore/Types.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace county::sim {

// Schema version of the definitions this registry understands. Files may
// declare a compatible older version through the alias table; unknown newer
// versions are rejected at load time.
inline constexpr std::uint32_t kContentRegistrySchemaVersion = 1;

// One validation problem found while loading a definition file.
struct ContentIssue {
    std::string file;       // definition file name, e.g. "construction_definitions.json"
    std::string pointer;    // JSON-pointer-like path to the offending value
    std::string message;    // human-readable problem description
};

// Typed construction module definition resolved from data. Mirrors the
// starter-kit ModuleDef but carries the registry-sourced cost fields so
// gameplay can bill from definitions instead of literals.
struct ContentModuleDefinition {
    std::string id;                 // canonical module id, e.g. "foundation"
    ModuleKind kind = ModuleKind::Foundation;
    std::int64_t width_cm = 0;
    std::int64_t depth_cm = 0;
    std::int64_t height_cm = 0;
    std::vector<std::pair<DefinitionId, Quantity>> bill;  // material bill
    std::int64_t cost_ec = 0;       // flat construction cost in EC minor units
    std::int64_t build_time_s = 0;  // build duration in seconds
    std::vector<std::string> requires_modules;  // prerequisite module ids
    std::vector<std::string> provides;          // structural roles provided
};

// Typed parcel definition (price/limits per parcel class).
struct ContentParcelDefinition {
    std::string id;
    std::int64_t size_m2 = 0;
    std::int64_t price_ec = 0;
    std::int64_t max_modules = 0;
    std::string zone;
};

// Typed item price definition from economy_definitions.json.
struct ContentItemDefinition {
    std::string id;          // DefinitionId value, e.g. "item.lumber"
    std::string name;
    std::int64_t base_price_ec = 0;  // unit price in EC minor units
    std::string unit;
};

// Typed building blueprint definition (starter house etc.).
struct ContentBlueprintDefinition {
    std::string id;
    std::string name;
    std::vector<std::pair<std::string, std::int64_t>> module_placements;  // module id -> count
    std::int64_t total_cost_ec = 0;
    std::int64_t build_time_min = 0;
};

// Result of loading and validating one definition file.
struct ContentFileResult {
    std::string file;
    bool loaded = false;
    std::vector<ContentIssue> issues;
};

// The validated, versioned content registry. Load once at world startup;
// all accessors are const/read-only afterwards.
struct COUNTYSIMCORE_API ContentRegistry {
public:
    ContentRegistry() = default;

    // ---- Loading ---------------------------------------------------------
    // Loads every known definition file from `directory` (typically
    // Config/CountyWorld). Missing optional files are skipped; malformed or
    // schema-invalid files are recorded in `issues` and excluded from typed
    // access. Returns true when at least the required files loaded cleanly.
    [[nodiscard]] bool load_directory(
        const std::filesystem::path& directory,
        std::vector<ContentIssue>* issues = nullptr);

    // Loads one definition file by explicit path. Exposed for tests and for
    // adapters that stage definitions elsewhere.
    [[nodiscard]] bool load_file(
        const std::filesystem::path& path,
        std::vector<ContentIssue>* issues = nullptr);

    // ---- Versioning ------------------------------------------------------
    [[nodiscard]] std::uint32_t schema_version() const noexcept { return schema_version_; }
    [[nodiscard]] std::string content_version() const { return content_version_; }
    void set_content_version(std::string version) { content_version_ = std::move(version); }

    // ---- Compatibility aliases ------------------------------------------
    // Registers an alias so older definition ids resolve to the canonical id.
    // Aliases are resolved at load time; unknown aliases are reported as
    // issues rather than silently dropped.
    void add_alias(std::string alias, std::string canonical);
    [[nodiscard]] std::optional<std::string> resolve_alias(std::string_view alias) const;

    // ---- Typed construction accessors ------------------------------------
    [[nodiscard]] std::optional<ContentModuleDefinition> module(const std::string& id) const;
    [[nodiscard]] std::vector<ContentModuleDefinition> modules() const;
    [[nodiscard]] std::optional<ContentParcelDefinition> parcel(const std::string& id) const;
    [[nodiscard]] std::vector<ContentParcelDefinition> parcels() const;
    [[nodiscard]] std::optional<ContentBlueprintDefinition> blueprint(const std::string& id) const;
    [[nodiscard]] std::vector<ContentBlueprintDefinition> blueprints() const;

    // ---- Typed economy accessors -----------------------------------------
    [[nodiscard]] std::optional<ContentItemDefinition> item(const std::string& id) const;
    [[nodiscard]] std::vector<ContentItemDefinition> items() const;

    // Convenience: unit price (EC minor units) for a DefinitionId, resolved
    // through the item table. Returns nullopt when the item is unknown.
    [[nodiscard]] std::optional<std::int64_t> item_unit_price(const DefinitionId& id) const;

    // ---- Diagnostics -----------------------------------------------------
    [[nodiscard]] const std::vector<ContentFileResult>& file_results() const noexcept { return file_results_; }
    [[nodiscard]] bool has_issues() const noexcept { return !all_issues_.empty(); }
    [[nodiscard]] const std::vector<ContentIssue>& issues() const noexcept { return all_issues_; }

    // True when the registry loaded at least one usable construction module
    // definition; ConstructionRegistry uses this to decide whether to prefer
    // registry data over its built-in starter-kit fallback.
    [[nodiscard]] bool has_construction_data() const noexcept { return !modules_.empty(); }

private:
    void validate_and_store_construction(const std::string& file, const std::string& text,
                                         std::vector<ContentIssue>& issues);
    void validate_and_store_economy(const std::string& file, const std::string& text,
                                    std::vector<ContentIssue>& issues);

    std::uint32_t schema_version_ = kContentRegistrySchemaVersion;
    std::string content_version_;
    std::map<std::string, std::string> aliases_;  // alias -> canonical
    std::map<std::string, ContentModuleDefinition> modules_;
    std::map<std::string, ContentParcelDefinition> parcels_;
    std::map<std::string, ContentBlueprintDefinition> blueprints_;
    std::map<std::string, ContentItemDefinition> items_;
    std::vector<ContentFileResult> file_results_;
    std::vector<ContentIssue> all_issues_;
};

} // namespace county::sim