#include "CountySimCore/WorldStore.h"

namespace county::sim {

std::optional<WorldSnapshot> MemoryWorldStore::load() {
    return stored_;
}

bool MemoryWorldStore::commit_world(const WorldSnapshot& snapshot) {
    stored_ = snapshot;
    return true;
}

WorldSnapshot capture_world(
    const Bank& bank,
    const ConstructionRegistry& construction,
    SimTime now,
    std::uint64_t last_sequence) {
    (void)construction;  // modules snapshot via adapter in a later slice
    WorldSnapshot snapshot;
    snapshot.schema_version = 1;
    snapshot.last_sequence = last_sequence;
    snapshot.sim_time = now;

    snapshot.wallets = bank.all_wallets();
    snapshot.parcels = construction.all_parcels();
    snapshot.modules = construction.all_modules();
    snapshot.journal = bank.journal();
    return snapshot;
}

RestoredWorld restore_world(const WorldSnapshot& snapshot) {
    RestoredWorld restored;
    restored.bank = std::make_unique<Bank>();

    // Replay the captured journal verbatim through the adapter-only replay
    // entry point: opening-balance lines rebuild wallets with seed capital,
    // transfer pairs rebuild balances, and no receipt enforcement blocks a
    // faithful restore. Live commands resume against the rebuilt world.
    for (const auto& transaction : snapshot.journal) {
        for (const auto& line : transaction.lines) {
            if (!restored.bank->has_wallet(line.wallet_id)) {
                (void)restored.bank->open_wallet(line.wallet_id, line.wallet_id, "personal");
            }
        }
        (void)restored.bank->apply_replay_entry(transaction);
    }

    restored.construction = std::make_unique<ConstructionRegistry>(*restored.bank);
    for (const auto& parcel : snapshot.parcels) {
        restored.construction->restore_parcel(parcel);
    }
    for (const auto& module : snapshot.modules) {
        restored.construction->restore_module(module);
    }
    return restored;
}

} // namespace county::sim
