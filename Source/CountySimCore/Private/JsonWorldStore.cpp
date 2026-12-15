#include "CountySimCore/JsonWorldStore.h"

#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>

namespace county::sim {

namespace {

using json = nlohmann::json;

[[nodiscard]] json wallet_to_json(const WalletState& wallet) {
    return json{
        {"wallet_id", wallet.wallet_id.to_string()},
        {"owner_id", wallet.owner_id.to_string()},
        {"kind", wallet.kind},
        {"balance_minor_units", wallet.balance_minor_units},
        {"revision", wallet.revision},
    };
}

[[nodiscard]] WalletState wallet_from_json(const json& j) {
    WalletState wallet;
    wallet.wallet_id = EntityId::parse(j.at("wallet_id").get<std::string>()).value();
    wallet.owner_id = EntityId::parse(j.at("owner_id").get<std::string>()).value();
    wallet.kind = j.at("kind").get<std::string>();
    wallet.balance_minor_units = j.at("balance_minor_units").get<int64_t>();
    wallet.revision = j.at("revision").get<Revision>();
    return wallet;
}

[[nodiscard]] json parcel_to_json(const ParcelState& parcel) {
    return json{
        {"parcel_id", parcel.parcel_id.to_string()},
        {"owner_id", parcel.owner_id.to_string()},
        {"lease_id", parcel.lease_id.to_string()},
        {"min_x_cm", parcel.bounds.min_x_cm},
        {"min_y_cm", parcel.bounds.min_y_cm},
        {"max_x_cm", parcel.bounds.max_x_cm},
        {"max_y_cm", parcel.bounds.max_y_cm},
        {"revision", parcel.revision},
    };
}

[[nodiscard]] ParcelState parcel_from_json(const json& j) {
    ParcelState parcel;
    parcel.parcel_id = EntityId::parse(j.at("parcel_id").get<std::string>()).value();
    parcel.owner_id = EntityId::parse(j.at("owner_id").get<std::string>()).value();
    parcel.lease_id = EntityId::parse(j.at("lease_id").get<std::string>()).value();
    parcel.bounds.min_x_cm = j.at("min_x_cm").get<int64_t>();
    parcel.bounds.min_y_cm = j.at("min_y_cm").get<int64_t>();
    parcel.bounds.max_x_cm = j.at("max_x_cm").get<int64_t>();
    parcel.bounds.max_y_cm = j.at("max_y_cm").get<int64_t>();
    parcel.revision = j.at("revision").get<Revision>();
    return parcel;
}

[[nodiscard]] json module_to_json(const PlacedModule& module) {
    return json{
        {"module_id", module.module_id.to_string()},
        {"parcel_id", module.parcel_id.to_string()},
        {"placed_by_command", module.placed_by_command.to_string()},
        {"kind", static_cast<int>(module.kind)},
        {"x_cm", module.x_cm},
        {"y_cm", module.y_cm},
        {"rotation_degrees", module.rotation_degrees},
        {"revision", module.revision},
    };
}

[[nodiscard]] PlacedModule module_from_json(const json& j) {
    PlacedModule module;
    module.module_id = EntityId::parse(j.at("module_id").get<std::string>()).value();
    module.parcel_id = EntityId::parse(j.at("parcel_id").get<std::string>()).value();
    module.placed_by_command = EntityId::parse(j.at("placed_by_command").get<std::string>()).value();
    module.kind = static_cast<ModuleKind>(j.at("kind").get<int>());
    module.x_cm = j.at("x_cm").get<int64_t>();
    module.y_cm = j.at("y_cm").get<int64_t>();
    module.rotation_degrees = j.at("rotation_degrees").get<int64_t>();
    module.revision = j.at("revision").get<Revision>();
    return module;
}

[[nodiscard]] json journal_to_json(const JournalTransaction& tx) {
    json lines = json::array();
    for (const auto& tx_line : tx.lines) {
        lines.push_back(json{
            {"wallet_id", tx_line.wallet_id.to_string()},
            {"signed_amount", tx_line.signed_amount},
        });
    }
    return json{
        {"tx_id", tx.tx_id.to_string()},
        {"command_id", tx.command_id.to_string()},
        {"reason", tx.reason},
        {"posted_at", tx.posted_at.seconds()},
        {"lines", lines},
    };
}

[[nodiscard]] JournalTransaction journal_from_json(const json& j) {
    JournalTransaction tx;
    tx.tx_id = EntityId::parse(j.at("tx_id").get<std::string>()).value();
    tx.command_id = EntityId::parse(j.at("command_id").get<std::string>()).value();
    tx.reason = j.at("reason").get<std::string>();
    tx.posted_at = SimTime::make(j.at("posted_at").get<int64_t>()).value_or(SimTime{});
    for (const auto& jline : j.at("lines")) {
        JournalLine journal_line;
        journal_line.wallet_id = EntityId::parse(jline.at("wallet_id").get<std::string>()).value();
        journal_line.signed_amount = jline.at("signed_amount").get<int64_t>();
        tx.lines.push_back(journal_line);
    }
    return tx;
}

} // namespace

JsonWorldStore::JsonWorldStore(std::filesystem::path file_path)
    : path_(std::move(file_path)) {}

std::optional<WorldSnapshot> JsonWorldStore::load() {
    std::ifstream stream(path_, std::ios::binary);
    if (!stream) return std::nullopt;

    json root;
    try {
        stream >> root;
    } catch (...) {
        return std::nullopt;
    }

    WorldSnapshot snapshot;
    snapshot.schema_version = root.at("schema_version").get<uint64_t>();
    snapshot.last_sequence = root.at("last_sequence").get<uint64_t>();
    snapshot.sim_time = SimTime::make(root.at("sim_time").get<int64_t>()).value_or(SimTime{});

    for (const auto& wentry : root.at("wallets")) {
        snapshot.wallets.push_back(wallet_from_json(wentry));
    }
    for (const auto& pentry : root.at("parcels")) {
        snapshot.parcels.push_back(parcel_from_json(pentry));
    }
    for (const auto& mentry : root.at("modules")) {
        snapshot.modules.push_back(module_from_json(mentry));
    }
    for (const auto& jentry : root.at("journal")) {
        snapshot.journal.push_back(journal_from_json(jentry));
    }
    return snapshot;
}

bool JsonWorldStore::commit_world(const WorldSnapshot& snapshot) {
    json wallets = json::array();
    for (const auto& wallet : snapshot.wallets) wallets.push_back(wallet_to_json(wallet));

    json parcels = json::array();
    for (const auto& parcel : snapshot.parcels) parcels.push_back(parcel_to_json(parcel));

    json modules = json::array();
    for (const auto& module : snapshot.modules) modules.push_back(module_to_json(module));

    json journal = json::array();
    for (const auto& transaction : snapshot.journal) journal.push_back(journal_to_json(transaction));

    json root{
        {"schema_version", snapshot.schema_version},
        {"last_sequence", snapshot.last_sequence},
        {"sim_time", snapshot.sim_time.seconds()},
        {"wallets", wallets},
        {"parcels", parcels},
        {"modules", modules},
        {"journal", journal},
    };

    // Atomic replace: write to a temp sibling then rename over the target.
    const auto temp_path = path_.string() + ".tmp";
    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << root.dump(2);
        if (!out.good()) return false;
    }
    std::error_code rename_error;
    std::filesystem::rename(temp_path, path_, rename_error);
    return !rename_error;
}

} // namespace county::sim
