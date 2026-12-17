// Durable persistence boundary for the authoritative world (PERSISTENCE_DESIGN
// DB-01..DB-03). CountySimCore owns the contract; infrastructure adapters
// (SQLite later, memory for tests) implement WorldStore. Commit is all-or-
// nothing per command: wallet mutations, parcels, placed modules, receipts
// and the domain event sequence land together or not at all.
#pragma once

#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
#include "CountySimCore/BusinessOperations.h"
#include "CountySimCore/CountyDomains.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace county::sim {

// Canonical world snapshot for atomic checkpointing. Revisions and balances
// are captured explicitly; adapters serialize to their storage layout.
struct WorldSnapshot {
    std::uint64_t schema_version = 1;
    std::uint64_t last_sequence = 0;
    SimTime sim_time;
    std::vector<WalletState> wallets;
    std::vector<ParcelState> parcels;
    std::vector<PlacedModule> modules;
    std::vector<JournalTransaction> journal;
    std::vector<CommandReceipt> bank_receipts;
    std::optional<BusinessSnapshot> businesses;
    std::optional<CountyDomainsSnapshot> domains;
};

// Storage contract. Implementations must guarantee that commit_world is
// atomic from the writer's perspective: either the full snapshot replaces
// the previous durable state or the previous state remains readable.
class COUNTYSIMCORE_API WorldStore {
public:
    virtual ~WorldStore() = default;

    // Loads the latest durable snapshot; nullopt when the store is empty
    // (fresh world). Implementations should validate schema compatibility
    // and return nullopt on unreadable/corrupt data rather than throw.
    [[nodiscard]] virtual std::optional<WorldSnapshot> load() = 0;

    // Atomically persists the snapshot. Returns false on storage failure;
    // the caller treats a false return as "retryable, state unchanged".
    [[nodiscard]] virtual bool commit_world(const WorldSnapshot& snapshot) = 0;
};

// In-memory store for tests and headless simulation. Never loses data between
// calls; a fault-injection wrapper can simulate crash boundaries on top.
class COUNTYSIMCORE_API MemoryWorldStore final : public WorldStore {
public:
    [[nodiscard]] std::optional<WorldSnapshot> load() override;
    [[nodiscard]] bool commit_world(const WorldSnapshot& snapshot) override;

private:
    std::optional<WorldSnapshot> stored_;
};

// Captures the current authoritative state into a snapshot for commit_world.
[[nodiscard]] COUNTYSIMCORE_API WorldSnapshot capture_world(
    const Bank& bank,
    const ConstructionRegistry& construction,
    SimTime now,
    std::uint64_t last_sequence,
    const BusinessOperations* businesses = nullptr,
    const CountyDomains* domains = nullptr);

// Restores a snapshot into fresh authoritative objects. Wallets, parcels and
// modules are reconstructed with their persisted revisions.
struct RestoredWorld {
    std::unique_ptr<Bank> bank;
    std::unique_ptr<ConstructionRegistry> construction;
    std::unique_ptr<BusinessOperations> businesses;
    std::unique_ptr<CountyDomains> domains;
};

[[nodiscard]] COUNTYSIMCORE_API RestoredWorld restore_world(const WorldSnapshot& snapshot);

} // namespace county::sim
