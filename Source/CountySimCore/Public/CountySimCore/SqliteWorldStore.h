// SQLite-backed durable WorldStore for the authoritative world (PERSISTENCE_DESIGN
// DB-01..DB-05). Pure C++20; no UObject or engine dependencies. One writer per
// database file, enforced by an OS lock file plus SQLite WAL with synchronous
// FULL so acknowledged commits survive process crash. Commits are single
// transactions: metadata, wallets, parcels, modules, journal and receipts land
// together or not at all. Backup/restore drill hooks and receipt retention
// follow DB-04; schema migrations are checksummed and recorded in
// migration_history (DB-02/DB-04).
#pragma once

#include "CountySimCore/WorldStore.h"

#include <filesystem>
#include <string>
#include <vector>

namespace county::sim {

struct SQLiteWorldStoreOptions {
    // Receipt retention (DB-03): receipts for non-idempotent mutation commands
    // are kept for the world lifetime by default. A positive value prunes
    // receipts older than that many committed sequences beyond the newest
    // receipt, proving a replay window instead of an arbitrary TTL. Zero keeps
    // every receipt forever (default).
    std::uint64_t receipt_retention_sequences = 0;

    // Maximum journal rows kept per commit before older journal rows are
    // archived by sequence. Zero disables journal pruning (default). Journal
    // pruning never removes receipts or world_meta history.
    std::uint64_t journal_retention_rows = 0;
};

class COUNTYSIMCORE_API SqliteWorldStore final : public WorldStore {
public:
    // Opens (creating if needed) the SQLite database at database_path. The
    // single-writer lock file lives beside it as "<database>.lock". Returns a
    // store whose load()/commit_world() report failure through the WorldStore
    // contract when the database cannot be opened or migrated.
    explicit SqliteWorldStore(
        std::filesystem::path database_path,
        SQLiteWorldStoreOptions options = {});

    ~SqliteWorldStore() override;

    SqliteWorldStore(const SqliteWorldStore&) = delete;
    SqliteWorldStore& operator=(const SqliteWorldStore&) = delete;

    [[nodiscard]] std::optional<WorldSnapshot> load() override;
    [[nodiscard]] bool commit_world(const WorldSnapshot& snapshot) override;

    // --- DB-04 backup/restore drill hooks ---------------------------------
    // Copies the durable database to backup_path using the SQLite Online
    // Backup API (consistent snapshot, not a naive file copy). The backup is
    // only reported successful after the copy completes; callers should run
    // verify_backup() before treating it as restorable.
    [[nodiscard]] bool backup_to(const std::filesystem::path& backup_path) const;

    // Restores backup_path into a fresh database at target_path and validates
    // it: integrity check plus row-count/last-sequence comparison against the
    // backup source. Returns the restored snapshot when valid, nullopt when
    // the backup is corrupt or its schema is unsupported. The original
    // database is never touched.
    [[nodiscard]] std::optional<WorldSnapshot> restore_from(
        const std::filesystem::path& backup_path,
        const std::filesystem::path& target_path) const;

    // Runs PRAGMA integrity_check on the live database. True when the durable
    // state passes SQLite's own consistency check (DB-05).
    [[nodiscard]] bool integrity_ok() const;

    // Current schema version recorded in world_meta (0 when the database is
    // empty or unreadable).
    [[nodiscard]] std::uint64_t schema_version() const;

    // Number of receipts currently retained in command_receipts.
    [[nodiscard]] std::size_t receipt_count() const;

    // --- Migration framework (DB-02/DB-04) --------------------------------
    // A migration upgrades the database from one schema version to the next
    // inside a transaction and is recorded in migration_history with a
    // checksum of its SQL text. Migrations are monotonic; a failed migration
    // leaves the previous version untouched.
    struct Migration {
        std::uint64_t from_version = 0;
        std::uint64_t to_version = 1;
        std::string description;
        std::vector<std::string> statements;
    };

    // Applies every registered migration needed to reach the latest version.
    // Returns false when a migration fails; the database keeps its previous
    // version and the failure is reported through the last_error() message.
    [[nodiscard]] bool run_migrations();

    // Registers a migration for this store instance. Migrations must be
    // registered before the first load()/commit_world() call; ordering is by
    // from_version.
    void register_migration(Migration migration);

    // Human-readable detail for the most recent failure (diagnostics only;
    // the WorldStore contract itself stays boolean/optional).
    [[nodiscard]] std::string last_error() const;

    // The schema version this implementation writes and expects (DB-02 v1).
    static constexpr std::uint64_t kCurrentSchemaVersion = 1;

private:
    struct Impl;
    Impl* impl_;
};

} // namespace county::sim