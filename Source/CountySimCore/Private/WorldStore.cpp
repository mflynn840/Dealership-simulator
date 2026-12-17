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
    std::uint64_t last_sequence,
    const BusinessOperations* businesses,
    const CountyDomains* domains) {
    (void)construction;  // modules snapshot via adapter in a later slice
    WorldSnapshot snapshot;
    snapshot.schema_version = 3;
    snapshot.last_sequence = last_sequence;
    snapshot.sim_time = now;
    for (const auto& [id, wallet] : bank.wallets()) {
        (void)id;
        snapshot.wallets.push_back(wallet);
    }
    snapshot.journal = bank.journal();
    for (const auto& transaction : snapshot.journal) {
        if (const auto receipt = bank.receipt(transaction.command_id)) {
            snapshot.bank_receipts.push_back(*receipt);
        }
    }
    if (businesses) snapshot.businesses = businesses->snapshot();
    if (domains) snapshot.domains = domains->snapshot();
    return snapshot;
}

RestoredWorld restore_world(const WorldSnapshot& snapshot) {
    if (snapshot.schema_version != 1 && snapshot.schema_version != 2 && snapshot.schema_version != 3) return {};
    if (!snapshot.bank_receipts.empty() && snapshot.journal.size() != snapshot.bank_receipts.size()) return {};
    RestoredWorld restored;
    restored.bank = std::make_unique<Bank>();
    for (const auto& wallet : snapshot.wallets) {
        if (!restored.bank->open_wallet(wallet.wallet_id, wallet.owner_id, wallet.kind)) return {};
    }
    for (std::size_t index = 0; index < snapshot.journal.size(); ++index) {
        const auto& transaction = snapshot.journal[index];
        for (const auto& line : transaction.lines) {
            if (!restored.bank->has_wallet(line.wallet_id)) {
                if (snapshot.schema_version != 1 ||
                    !restored.bank->open_wallet(line.wallet_id, line.wallet_id, "personal")) return {};
            }
        }
        const auto* receipt = snapshot.bank_receipts.empty() ? nullptr : &snapshot.bank_receipts[index];
        if (!restored.bank->apply_replay_entry(transaction, receipt)) return {};
    }
    for (const auto& wallet : snapshot.wallets) {
        const auto loaded = restored.bank->wallet(wallet.wallet_id);
        if (!loaded || loaded->balance_minor_units != wallet.balance_minor_units ||
            loaded->revision != wallet.revision) return {};
    }

    restored.construction = std::make_unique<ConstructionRegistry>(*restored.bank);
    if (snapshot.businesses) {
        const auto& saved = *snapshot.businesses;
        if (!restored.bank->has_wallet(saved.supplier_wallet) || !restored.bank->has_wallet(saved.buyer_wallet) ||
            saved.supplier_wallet == saved.buyer_wallet) return {};
        for (const auto& [id, site] : saved.sites) {
            const auto wallet = restored.bank->wallet(site.wallet);
            if (id.is_nil() || !wallet || wallet->owner_id != site.owner || !business_profile(site.activity)) return {};
        }
        for (const auto& [id, employment] : saved.roster) {
            const auto payer = restored.bank->wallet(employment.pay_from);
            const auto wallet = restored.bank->wallet(employment.wallet);
            if (id.is_nil() || !payer || !wallet || payer->owner_id != employment.employer ||
                wallet->owner_id != id || employment.site.is_nil()) return {};
        }
        restored.businesses = std::make_unique<BusinessOperations>(*restored.bank, saved);
    }
    if (snapshot.domains) {
        restored.domains = std::make_unique<CountyDomains>(*restored.bank, *snapshot.domains);
    }
    return restored;
}

} // namespace county::sim
