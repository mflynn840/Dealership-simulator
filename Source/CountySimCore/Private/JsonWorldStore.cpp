#include "CountySimCore/JsonWorldStore.h"

#include <nlohmann/json.hpp>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace county::sim {

namespace {

using json = nlohmann::json;

[[nodiscard]] std::string id_to_string(const EntityId& id) {
    return id.to_string();
}

[[nodiscard]] EntityId id_from_string(const std::string& text) {
    const auto parsed = EntityId::parse(text);
    return parsed.value_or(EntityId{});
}

[[nodiscard]] json wallet_to_json(const WalletState& wallet) {
    return json{
        {"wallet_id", id_to_string(wallet.wallet_id)},
        {"owner_id", id_to_string(wallet.owner_id)},
        {"kind", wallet.kind},
        {"balance_minor_units", wallet.balance_minor_units},
        {"revision", wallet.revision},
    };
}

[[nodiscard]] WalletState wallet_from_json(const json& j) {
    WalletState wallet;
    wallet.wallet_id = id_from_string(j.at("wallet_id").get<std::string>());
    wallet.owner_id = id_from_string(j.at("owner_id").get<std::string>());
    wallet.kind = j.at("kind").get<std::string>();
    wallet.balance_minor_units = j.at("balance_minor_units").get<std::int64_t>();
    wallet.revision = j.at("revision").get<Revision>();
    return wallet;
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
    snapshot.schema_version = root.at("schema_version").get<std::uint64_t>();
    snapshot.last_sequence = root.at("last_sequence").get<std::uint64_t>();
    snapshot.sim_time = SimTime::make(root.at("sim_time").get<std::int64_t>()).value_or(SimTime{});

    for (const auto& entry : root.at("wallets")) {
        snapshot.wallets.push_back(wallet_from_json(entry));
    }
    for (const auto& entry : root.at("parcels")) {
        ParcelState parcel;
        parcel.parcel_id = id_from_string(entry.at("parcel_id").get<std::string>());
        parcel.owner_id = id_from_string(entry.at("owner_id").get<std::string>());
        parcel.lease_id = id_from_string(entry.at("lease_id").get<std::string>());
        parcel.bounds.min_x_cm = entry.at("min_x_cm").get<std::int64_t>();
        parcel.bounds.min_y_cm = entry.at("min_y_cm").get<std::int64_t>();
        parcel.bounds.max_x_cm = entry.at("max_x_cm").get<std::int64_t>();
        parcel.bounds.max_y_cm = entry.at("max_y_cm").get<std::int64_t>();
        parcel.revision = entry.at("revision").get<Revision>();
        snapshot.parcels.push_back(parcel);
    }
    for (const auto& entry : root.at("modules")) {
        PlacedModule module;
        module.module_id = id_from_string(entry.at("module_id").get<std::string>());
        module.parcel_id = id_from_string(entry.at("parcel_id").get<std::string>());
        module.placed_by_command = id_from_string(entry.at("placed_by_command").get<std::string>());
        module.kind = static_cast<ModuleKind>(entry.at("kind").get<int>());
        module.x_cm = entry.at("x_cm").get<std::int64_t>();
        module.y_cm = entry.at("y_cm").get<std::int64_t>();
        module.rotation_degrees = entry.at("rotation_degrees").get<std::int64_t>();
        module.revision = entry.at("revision").get<Revision>();
        snapshot.modules.push_back(module);
    }
    for (const auto& entry : root.at("journal")) {
        JournalTransaction transaction;
        transaction.tx_id = id_from_string(entry.at("tx_id").get<std::string>());
        transaction.command_id = id_from_string(entry.at("command_id").get<std::string>());
        transaction.reason = entry.at("reason").get<std::string>();
        transaction.posted_at = SimTime::make(entry.at("posted_at").get<std::int64_t>()).value_or(SimTime{});
        for (const auto& line : entry.at("lines")) {
            JournalLine journal_line;
            journal_line.wallet_id = id_from_string(line.at("wallet_id").get<std::string>());
            journal_line.signed_amount = line.at("signed_amount").get<std::int64_t>();
            transaction.lines.push_back(journal_line);
        }
        snapshot.journal.push_back(transaction);
    }
    return snapshot;
}

bool JsonWorldStore::commit_world(const WorldSnapshot& snapshot) {
    json wallets = json::array();
    for (const auto& wallet : snapshot.wallets) wallets.push_back(wallet_to_json(wallet));

    json parcels = json::array();
    for (const auto& parcel : snapshot.parcels) {
        parcels.push_back(json{
            {"parcel_id", id_to_string(parcel.parcel_id)},
            {"owner_id", id_to_string(parcel.owner_id)},
            {"lease_id", id_to_string(parcel.lease_id)},
            {"min_x_cm", parcel.bounds.min_x_cm},
            {"min_y_cm", parcel.bounds.min_y_cm},
            {"max_x_cm", parcel.bounds.max_x_cm},
            {"max_y_cm", parcel.bounds.max_y_cm},
            {"revision", parcel.revision},
        });
    }

    json modules = json::array();
    for (const auto& module : snapshot.modules) {
        modules.push_back(json{
            {"module_id", id_to_string(module.module_id)},
            {"parcel_id", id_to_string(module.parcel_id)},
            {"placed_by_command", id_to_string(module.placed_by_command)},
            {"kind", static_cast<int>(module.kind)},
            {"x_cm", module.x_cm},
            {"y_cm", module.y_cm},
            {"rotation_degrees", module.rotation_degrees},
            {"revision", module.revision},
        });
    }

    json journal = json::array();
    for (const auto& transaction : snapshot.journal) {
        json lines = json::array();
        for (const auto& line : transaction.lines) {
            lines.push_back(json{
                {"wallet_id", id_to_string(line.wallet_id)},
                {"signed_amount", line.signed_amount},
            });
        }
        journal.push_back(json{
            {"tx_id", id_to_string(transaction.tx_id)},
            {"command_id", id_to_string(transaction.command_id)},
            {"reason", transaction.reason},
            {"posted_at", transaction.posted_at.seconds()},
            {"lines", lines},
        });
    }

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
