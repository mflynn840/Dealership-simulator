#include "CountySimCore/ContentRegistry.h"

#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>

#include <fstream>
#include <sstream>
#include <utility>

namespace county::sim {
namespace {

// RapidJSON parse helper: returns nullopt on parse failure.
std::optional<rapidjson::Document> parse_json(const std::string& text) {
    rapidjson::Document doc;
    doc.Parse(text.c_str(), text.size());
    if (doc.HasParseError()) return std::nullopt;
    return doc;
}

// Read an integer field from a RapidJSON object; nullopt when absent or wrong type.
std::optional<std::int64_t> json_int(const rapidjson::Value& obj, const char* key) {
    if (!obj.IsObject()) return std::nullopt;
    if (!obj.HasMember(key)) return std::nullopt;
    const auto& v = obj[key];
    if (v.IsInt64()) return v.GetInt64();
    if (v.IsInt()) return static_cast<std::int64_t>(v.GetInt());
    if (v.IsDouble()) return static_cast<std::int64_t>(v.GetDouble());
    return std::nullopt;
}

std::optional<std::string> json_str(const rapidjson::Value& obj, const char* key) {
    if (!obj.IsObject()) return std::nullopt;
    if (!obj.HasMember(key)) return std::nullopt;
    const auto& v = obj[key];
    if (v.IsString()) return std::string(v.GetString());
    return std::nullopt;
}

} // namespace

void ContentRegistry::add_alias(std::string alias, std::string canonical) {
    aliases_[std::move(alias)] = std::move(canonical);
}

std::optional<std::string> ContentRegistry::resolve_alias(std::string_view alias) const {
    const auto found = aliases_.find(std::string(alias));
    if (found == aliases_.end()) return std::nullopt;
    return found->second;
}

std::optional<ContentModuleDefinition> ContentRegistry::module(const std::string& id) const {
    const auto found = modules_.find(id);
    if (found == modules_.end()) return std::nullopt;
    return found->second;
}

std::vector<ContentModuleDefinition> ContentRegistry::modules() const {
    std::vector<ContentModuleDefinition> result;
    result.reserve(modules_.size());
    for (const auto& [id, def] : modules_) {
        (void)id;
        result.push_back(def);
    }
    return result;
}

std::optional<ContentParcelDefinition> ContentRegistry::parcel(const std::string& id) const {
    const auto found = parcels_.find(id);
    if (found == parcels_.end()) return std::nullopt;
    return found->second;
}

std::vector<ContentParcelDefinition> ContentRegistry::parcels() const {
    std::vector<ContentParcelDefinition> result;
    result.reserve(parcels_.size());
    for (const auto& [id, def] : parcels_) {
        (void)id;
        result.push_back(def);
    }
    return result;
}

std::optional<ContentBlueprintDefinition> ContentRegistry::blueprint(const std::string& id) const {
    const auto found = blueprints_.find(id);
    if (found == blueprints_.end()) return std::nullopt;
    return found->second;
}

std::vector<ContentBlueprintDefinition> ContentRegistry::blueprints() const {
    std::vector<ContentBlueprintDefinition> result;
    result.reserve(blueprints_.size());
    for (const auto& [id, def] : blueprints_) {
        (void)id;
        result.push_back(def);
    }
    return result;
}

std::optional<ContentItemDefinition> ContentRegistry::item(const std::string& id) const {
    const auto found = items_.find(id);
    if (found == items_.end()) return std::nullopt;
    return found->second;
}

std::vector<ContentItemDefinition> ContentRegistry::items() const {
    std::vector<ContentItemDefinition> result;
    result.reserve(items_.size());
    for (const auto& [id, def] : items_) {
        (void)id;
        result.push_back(def);
    }
    return result;
}

std::optional<std::int64_t> ContentRegistry::item_unit_price(const DefinitionId& id) const {
    const auto found = items_.find(id.value());
    if (found == items_.end()) return std::nullopt;
    return found->second.base_price_ec;
}

bool ContentRegistry::load_directory(
    const std::filesystem::path& directory,
    std::vector<ContentIssue>* issues) {
    static const std::vector<std::string> kFiles = {
        "construction_definitions.json",
        "economy_definitions.json",
    };
    bool any_loaded = false;
    for (const auto& name : kFiles) {
        const auto path = directory / name;
        if (!std::filesystem::exists(path)) continue;
        if (load_file(path, issues)) any_loaded = true;
    }
    return any_loaded;
}

bool ContentRegistry::load_file(
    const std::filesystem::path& path,
    std::vector<ContentIssue>* issues) {
    ContentFileResult result;
    result.file = path.filename().string();

    std::ifstream stream(path);
    if (!stream) {
        result.issues.push_back({result.file, "", "file not found"});
        all_issues_.insert(all_issues_.end(), result.issues.begin(), result.issues.end());
        file_results_.push_back(result);
        if (issues) issues->insert(issues->end(), result.issues.begin(), result.issues.end());
        return false;
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    const std::string text = buffer.str();

    auto doc = parse_json(text);
    if (!doc) {
        result.issues.push_back({result.file, "", "JSON parse error"});
        all_issues_.insert(all_issues_.end(), result.issues.begin(), result.issues.end());
        file_results_.push_back(result);
        if (issues) issues->insert(issues->end(), result.issues.begin(), result.issues.end());
        return false;
    }

    const std::string stem = path.stem().string();
    if (stem == "construction_definitions") {
        validate_and_store_construction(result.file, text, result.issues);
        result.loaded = !result.issues.empty() ? false : !modules_.empty();
    } else if (stem == "economy_definitions") {
        validate_and_store_economy(result.file, text, result.issues);
        result.loaded = result.issues.empty();
    } else {
        // Unknown file: accepted as loaded but not typed-consumed yet.
        result.loaded = true;
    }

    all_issues_.insert(all_issues_.end(), result.issues.begin(), result.issues.end());
    file_results_.push_back(result);
    if (issues) issues->insert(issues->end(), result.issues.begin(), result.issues.end());
    return result.loaded;
}

void ContentRegistry::validate_and_store_construction(const std::string& file,
                                                       const std::string& text,
                                                       std::vector<ContentIssue>& issues) {
    auto doc = parse_json(text);
    if (!doc || !doc->IsObject()) {
        issues.push_back({file, "", "expected a JSON object"});
        return;
    }
    const auto& root = *doc;

    // modules object
    if (root.HasMember("modules") && root["modules"].IsObject()) {
        const auto& mods = root["modules"];
        for (auto it = mods.MemberBegin(); it != mods.MemberEnd(); ++it) {
            const std::string id = it->name.GetString();
            const auto& m = it->value;
            ContentModuleDefinition def;
            def.id = id;
            // Resolve ModuleKind from the module_kinds map (KindName -> int),
            // honoring compatibility aliases; fall back to the canonical id
            // table. The map value is the enum ordinal (0..4).
            def.kind = ModuleKind::Foundation;
            bool kind_resolved = false;
            if (root.HasMember("module_kinds") && root["module_kinds"].IsObject()) {
                const auto& kinds = root["module_kinds"];
                for (auto kit = kinds.MemberBegin(); kit != kinds.MemberEnd(); ++kit) {
                    std::string kind_name(kit->name.GetString());
                    for (auto& c : kind_name) c = static_cast<char>(std::tolower(c));
                    const bool matches = (kind_name == id) ||
                        (resolve_alias(id) && *resolve_alias(id) == kind_name) ||
                        (resolve_alias(kind_name) && *resolve_alias(kind_name) == id);
                    if (!matches || !kit->value.IsInt()) continue;
                    const auto ordinal = kit->value.GetInt();
                    if (ordinal >= 0 && ordinal <= 4) {
                        def.kind = static_cast<ModuleKind>(ordinal);
                        kind_resolved = true;
                    }
                    break;
                }
            }
            if (!kind_resolved) {
                if (id == "foundation") def.kind = ModuleKind::Foundation;
                else if (id == "floor") def.kind = ModuleKind::Floor;
                else if (id == "wall") def.kind = ModuleKind::Wall;
                else if (id == "door_frame") def.kind = ModuleKind::DoorFrame;
                else if (id == "roof") def.kind = ModuleKind::Roof;
            }

            if (auto w = json_int(m, "width_cm")) def.width_cm = *w;
            if (auto d = json_int(m, "depth_cm")) def.depth_cm = *d;
            if (auto h = json_int(m, "height_cm")) def.height_cm = *h;
            if (auto c = json_int(m, "cost_ec")) def.cost_ec = *c;
            if (auto t = json_int(m, "build_time_s")) def.build_time_s = *t;

            if (m.HasMember("materials") && m["materials"].IsArray()) {
                for (const auto& mat : m["materials"].GetArray()) {
                    auto item_id = json_str(mat, "item");
                    auto qty = json_int(mat, "quantity");
                    if (!item_id || !qty) {
                        issues.push_back({file, "modules/" + id + "/materials",
                                          "material needs item and quantity"});
                        continue;
                    }
                    auto parsed = DefinitionId::parse(*item_id);
                    auto quantity = Quantity::make(*qty);
                    if (!parsed || !quantity) {
                        issues.push_back({file, "modules/" + id + "/materials",
                                          "invalid item id or quantity"});
                        continue;
                    }
                    def.bill.push_back(std::make_pair(*parsed, *quantity));
                }
            }
            if (m.HasMember("requires") && m["requires"].IsArray()) {
                for (const auto& r : m["requires"].GetArray()) {
                    if (r.IsString()) def.requires_modules.push_back(r.GetString());
                }
            }
            if (m.HasMember("provides") && m["provides"].IsArray()) {
                for (const auto& p : m["provides"].GetArray()) {
                    if (p.IsString()) def.provides.push_back(p.GetString());
                }
            }
            modules_[id] = def;
        }
    } else {
        issues.push_back({file, "modules", "missing or non-object 'modules'"});
    }

    // parcels object
    if (root.HasMember("parcels") && root["parcels"].IsObject()) {
        const auto& parcels = root["parcels"];
        for (auto it = parcels.MemberBegin(); it != parcels.MemberEnd(); ++it) {
            const std::string id = it->name.GetString();
            const auto& p = it->value;
            ContentParcelDefinition def;
            def.id = id;
            if (auto s = json_int(p, "size_m2")) def.size_m2 = *s;
            if (auto pr = json_int(p, "price_ec")) def.price_ec = *pr;
            if (auto mx = json_int(p, "max_modules")) def.max_modules = *mx;
            if (auto z = json_str(p, "zone")) def.zone = *z;
            parcels_[id] = def;
        }
    }

    // blueprints object
    if (root.HasMember("blueprints") && root["blueprints"].IsObject()) {
        const auto& bps = root["blueprints"];
        for (auto it = bps.MemberBegin(); it != bps.MemberEnd(); ++it) {
            const std::string id = it->name.GetString();
            const auto& b = it->value;
            ContentBlueprintDefinition def;
            def.id = id;
            if (auto n = json_str(b, "name")) def.name = *n;
            if (auto c = json_int(b, "total_cost_ec")) def.total_cost_ec = *c;
            if (auto t = json_int(b, "build_time_min")) def.build_time_min = *t;
            if (b.HasMember("modules") && b["modules"].IsArray()) {
                std::map<std::string, std::int64_t> counts;
                for (const auto& mod : b["modules"].GetArray()) {
                    auto kind = json_str(mod, "kind");
                    if (kind) counts[*kind] += 1;
                }
                for (const auto& [k, v] : counts) {
                    def.module_placements.push_back({k, v});
                }
            }
            blueprints_[id] = def;
        }
    }

    if (!modules_.empty()) {
        // At least one module loaded cleanly.
    }
}

void ContentRegistry::validate_and_store_economy(const std::string& file,
                                                  const std::string& text,
                                                  std::vector<ContentIssue>& issues) {
    auto doc = parse_json(text);
    if (!doc || !doc->IsObject()) {
        issues.push_back({file, "", "expected a JSON object"});
        return;
    }
    const auto& root = *doc;

    // items: object of arrays (raw_materials, food, fuel, ammunition)
    if (root.HasMember("items") && root["items"].IsObject()) {
        const auto& items_root = root["items"];
        for (auto cat = items_root.MemberBegin(); cat != items_root.MemberEnd(); ++cat) {
            if (!cat->value.IsArray()) continue;
            for (const auto& item : cat->value.GetArray()) {
                auto id = json_str(item, "id");
                if (!id) {
                    issues.push_back({file, "items/" + std::string(cat->name.GetString()),
                                      "item missing id"});
                    continue;
                }
                ContentItemDefinition def;
                def.id = *id;
                if (auto n = json_str(item, "name")) def.name = *n;
                if (auto base_price = json_int(item, "base_price_ec")) def.base_price_ec = *base_price;
                else if (auto round_price = json_int(item, "price_per_round_ec")) def.base_price_ec = *round_price;
                if (auto u = json_str(item, "unit")) def.unit = *u;
                items_[*id] = def;
            }
        }
    }
}

} // namespace county::sim