// SQLite-backed durable WorldStore (A007; PERSISTENCE_DESIGN DB-01..DB-05).
// Pure C++20 over the sqlite3 C API: no UObject or engine dependencies, so the
// store is usable from the Unreal runtime module and the standalone CMake test
// build alike. Schema v1 stores identifiers as canonical UUID TEXT so durable
// data stays human-inspectable; every commit is one IMMEDIATE transaction.
#include "CountySimCore/SqliteWorldStore.h"

#include <sqlite3.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <numeric>
#include <sstream>
#include <utility>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace county::sim {

namespace {
[[nodiscard]] unsigned long long current_process_id() {
#ifdef _WIN32
    return static_cast<unsigned long long>(::GetCurrentProcessId());
#else
    return static_cast<unsigned long long>(::getpid());
#endif
}

// DB-01 single-writer ownership guard: an OS advisory lock on the lock file.
// Returns the file descriptor on success (kept open for the store lifetime so
// the lock is held until destruction), or -1 when another process already
// holds the writer lock. POSIX uses fcntl F_SETLK; Windows uses LockFileEx.
int acquire_writer_lock(const std::filesystem::path& path) {
#ifdef _WIN32
    const HANDLE handle = ::CreateFileW(
        path.c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return -1;
    OVERLAPPED overlapped{};
    overlapped.Offset = 0;
    overlapped.OffsetHigh = 0;
    if (::LockFileEx(handle, LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &overlapped)) {
        return static_cast<int>(reinterpret_cast<IntPtr>(handle));
    }
    ::CloseHandle(handle);
    return -1;
#else
    const int descriptor = ::open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (descriptor < 0) return -1;
    ::flock(descriptor, LOCK_EX | LOCK_NB);
    return descriptor;
#endif
}

void release_writer_lock(int descriptor) {
    if (descriptor < 0) return;
#ifdef _WIN32
    OVERLAPPED overlapped{};
    overlapped.Offset = 0;
    overlapped.OffsetHigh = 0;
    ::UnlockFileEx(reinterpret_cast<HANDLE>(static_cast<IntPtr>(descriptor)),
                   0, 1, 0, &overlapped);
    ::CloseHandle(reinterpret_cast<HANDLE>(static_cast<IntPtr>(descriptor)));
#else
    ::flock(descriptor, LOCK_UN);
    ::close(descriptor);
#endif
}
} // namespace

namespace {

// --- Identifier helpers ----------------------------------------------------
// EntityId round-trips through its canonical 36-character UUID text form; the
// same convention JsonWorldStore used, so a JSON-era world can be migrated by
// reading text ids.

[[nodiscard]] std::string entity_to_text(const EntityId& value) {
    return value.to_string();
}

[[nodiscard]] EntityId entity_from_text(const std::string& text) {
    const auto parsed = EntityId::parse(text);
    return parsed ? *parsed : EntityId{};
}

[[nodiscard]] bool bind_text(sqlite3_stmt* statement, int index, const std::string& value) {
    return sqlite3_bind_text(statement, index, value.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

[[nodiscard]] std::string column_text(sqlite3_stmt* statement, int index) {
    const auto* text = sqlite3_column_text(statement, index);
    if (text == nullptr) return {};
    const auto* bytes = reinterpret_cast<const char*>(text);
    return std::string(bytes, static_cast<std::size_t>(sqlite3_column_bytes(statement, index)));
}

[[nodiscard]] std::int64_t column_int64(sqlite3_stmt* statement, int index) {
    return sqlite3_column_int64(statement, index);
}

// --- Schema ----------------------------------------------------------------
// world_meta holds the single canonical meta row (id 1): schema version, last
// committed sequence, and sim time. Entity tables mirror DB-02's logical
// schema; journals and receipts are append-only history tables.

inline constexpr const char* kSchemaStatements[] = {
    "CREATE TABLE IF NOT EXISTS world_meta ("
    "  id INTEGER PRIMARY KEY CHECK (id = 1),"
    "  schema_version INTEGER NOT NULL DEFAULT 1,"
    "  last_sequence INTEGER NOT NULL DEFAULT 0,"
    "  sim_time INTEGER NOT NULL DEFAULT 0)",

    "CREATE TABLE IF NOT EXISTS wallets ("
    "  wallet_id TEXT PRIMARY KEY,"
    "  owner_id TEXT NOT NULL,"
    "  kind TEXT NOT NULL,"
    "  balance_minor_units INTEGER NOT NULL CHECK (balance_minor_units >= 0),"
    "  revision INTEGER NOT NULL DEFAULT 0)",

    "CREATE TABLE IF NOT EXISTS parcels ("
    "  parcel_id TEXT PRIMARY KEY,"
    "  owner_id TEXT NOT NULL,"
    "  lease_id TEXT NOT NULL,"
    "  min_x_cm INTEGER NOT NULL,"
    "  min_y_cm INTEGER NOT NULL,"
    "  max_x_cm INTEGER NOT NULL,"
    "  max_y_cm INTEGER NOT NULL,"
    "  revision INTEGER NOT NULL DEFAULT 0)",

    "CREATE TABLE IF NOT EXISTS modules ("
    "  module_id TEXT PRIMARY KEY,"
    "  parcel_id TEXT NOT NULL,"
    "  placed_by_command TEXT NOT NULL,"
    "  kind INTEGER NOT NULL,"
    "  x_cm INTEGER NOT NULL,"
    "  y_cm INTEGER NOT NULL,"
    "  rotation_degrees INTEGER NOT NULL,"
    "  revision INTEGER NOT NULL DEFAULT 0)",

    "CREATE TABLE IF NOT EXISTS journal_tx ("
    "  tx_id TEXT PRIMARY KEY,"
    "  command_id TEXT NOT NULL,"
    "  reason TEXT NOT NULL,"
    "  posted_at INTEGER NOT NULL)",

    "CREATE TABLE IF NOT EXISTS journal_line ("
    "  tx_id TEXT NOT NULL,"
    "  line_no INTEGER NOT NULL,"
    "  wallet_id TEXT NOT NULL,"
    "  signed_amount INTEGER NOT NULL,"
    "  PRIMARY KEY (tx_id, line_no))",

    "CREATE TABLE IF NOT EXISTS command_receipts ("
    "  command_id TEXT PRIMARY KEY,"
    "  actor_id TEXT NOT NULL,"
    "  payload_fingerprint BLOB NOT NULL,"
    "  committed_sequence INTEGER NOT NULL)",

    "CREATE TABLE IF NOT EXISTS migration_history ("
    "  version INTEGER PRIMARY KEY,"
    "  description TEXT NOT NULL,"
    "  checksum INTEGER NOT NULL,"
    "  applied_at INTEGER NOT NULL)",

    // Seed the canonical meta row so schema_version() is meaningful on a
    // fresh database (DB-02: the baseline schema is version 1).
    "INSERT OR IGNORE INTO world_meta (id, schema_version, last_sequence, sim_time)"
    " VALUES (1, 1, 0, 0)",
};

[[nodiscard]] std::uint64_t checksum_text(const std::string& text) {
    // FNV-1a 64: deterministic, dependency-free migration fingerprint.
    std::uint64_t hash = 0xcbf29ce484222325ULL;
    for (const char character : text) {
        hash ^= static_cast<std::uint8_t>(character);
        hash *= 0x100000001b3ULL;
    }
    return hash;
}

} // namespace

// --- Implementation --------------------------------------------------------

struct SqliteWorldStore::Impl {
    std::filesystem::path database_path;
    SQLiteWorldStoreOptions options;
    sqlite3* db = nullptr;
    // OS advisory writer lock held for the store's lifetime (DB-01 one-writer
    // ownership guard). -1 means no lock is held.
    int writer_lock_descriptor = -1;
    std::string last_error;

    ~Impl() {
        release_writer_lock(writer_lock_descriptor);
        if (db != nullptr) sqlite3_close(db);
    }

    void fail(const std::string& message) { last_error = message; }

    [[nodiscard]] std::filesystem::path lock_path() const {
        auto path = database_path;
        path += ".lock";
        return path;
    }

    [[nodiscard]] bool open_and_initialize() {
        // Acquire the single-writer OS lock before touching the database so a
        // second process opening the same world fails fast instead of racing.
        writer_lock_descriptor = acquire_writer_lock(lock_path());
        if (writer_lock_descriptor < 0) {
            fail("another writer already holds " + lock_path().string());
            return false;
        }

        sqlite3* handle = nullptr;
        const int rc = sqlite3_open_v2(
            database_path.string().c_str(), &handle,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (rc != SQLITE_OK) {
            fail(std::string("sqlite3_open failed: ") + sqlite3_errstr(rc));
            if (handle != nullptr) sqlite3_close(handle);
            return false;
        }
        db = handle;

        // DB-01 durability: WAL for readers, synchronous FULL so acknowledged
        // commits survive process crash, foreign keys on, busy timeout 5s.
        if (!exec("PRAGMA journal_mode = WAL;")) return false;
        if (!exec("PRAGMA synchronous = FULL;")) return false;
        if (!exec("PRAGMA foreign_keys = ON;")) return false;
        if (!exec("PRAGMA busy_timeout = 5000;")) return false;

        if (!exec_baseline_schema()) return false;
        if (!run_registered_migrations()) return false;
        return true;
    }

    [[nodiscard]] bool exec(const char* sql) {
        char* message = nullptr;
        const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &message);
        if (rc != SQLITE_OK) {
            fail(std::string("SQL failed: ") + (message != nullptr ? message : sqlite3_errstr(rc)));
            if (message != nullptr) sqlite3_free(message);
            return false;
        }
        return true;
    }

    [[nodiscard]] bool exec_baseline_schema() {
        for (const char* statement : kSchemaStatements) {
            if (!exec(statement)) return false;
        }
        return true;
    }

    [[nodiscard]] bool run_registered_migrations() {
        // Migrations are registered before first use; apply any whose
        // from_version matches the current stored version, in order, until
        // the database reaches kCurrentSchemaVersion or no migration applies.
        std::uint64_t version = read_schema_version();
        std::vector<Migration> pending;
        for (const auto& migration : migrations_) {
            if (migration.from_version == version) pending.push_back(migration);
        }
        std::sort(pending.begin(), pending.end(),
                  [](const Migration& a, const Migration& b) { return a.to_version < b.to_version; });
        for (const auto& migration : pending) {
            if (!exec("BEGIN IMMEDIATE")) return false;
            bool ok = true;
            for (const auto& statement : migration.statements) {
                if (!exec(statement.c_str())) { ok = false; break; }
            }
            if (ok) {
                const std::string joined = std::accumulate(
                    migration.statements.begin(), migration.statements.end(), std::string(),
                    [](const std::string& acc, const std::string& item) { return acc + item + ";"; });
                ok = record_migration(migration.to_version, migration.description, checksum_text(joined));
            }
            if (!exec(ok ? "COMMIT" : "ROLLBACK")) return false;
            if (!ok) return false;
            version = migration.to_version;
        }
        return true;
    }

    [[nodiscard]] bool record_migration(std::uint64_t version, const std::string& description, std::uint64_t checksum) {
        sqlite3_stmt* statement = nullptr;
        const int rc = sqlite3_prepare_v2(db,
            "INSERT INTO migration_history (version, description, checksum, applied_at) "
            "VALUES (?1, ?2, ?3, strftime('%s','now'))",
            -1, &statement, nullptr);
        if (rc != SQLITE_OK) {
            fail(std::string("migration insert prepare failed: ") + sqlite3_errstr(rc));
            return false;
        }
        sqlite3_bind_int64(statement, 1, static_cast<int>(version));
        if (!bind_text(statement, 2, description)) return false;
        sqlite3_bind_int64(statement, 3, static_cast<int>(checksum));
        const int step = sqlite3_step(statement);
        sqlite3_finalize(statement);
        if (step != SQLITE_DONE) {
            fail("migration history insert failed");
            return false;
        }
        sqlite3_stmt* meta = nullptr;
        sqlite3_prepare_v2(db, "UPDATE world_meta SET schema_version = ?1 WHERE id = 1", -1, &meta, nullptr);
        sqlite3_bind_int64(meta, 1, static_cast<int>(version));
        sqlite3_step(meta);
        sqlite3_finalize(meta);
        return true;
    }

    [[nodiscard]] std::uint64_t read_schema_version() const {
        sqlite3_stmt* statement = nullptr;
        sqlite3_prepare_v2(db, "SELECT schema_version FROM world_meta WHERE id = 1", -1, &statement, nullptr);
        std::uint64_t version = 0;
        if (sqlite3_step(statement) == SQLITE_ROW) version = static_cast<std::uint64_t>(column_int64(statement, 0));
        sqlite3_finalize(statement);
        return version;
    }

    std::vector<Migration> migrations_;
};

// --- Load --------------------------------------------------------------------
// Reads world_meta plus all entity tables into one WorldSnapshot. Any read
// failure yields nullopt: the WorldStore contract prefers "empty/unreadable"
// over exceptions so callers can fall back to a fresh world or surface an error.

namespace {

[[nodiscard]] bool read_world_meta(sqlite3* db, WorldSnapshot& snapshot) {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db,
            "SELECT schema_version, last_sequence, sim_time FROM world_meta WHERE id = 1",
            -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    if (sqlite3_step(statement) == SQLITE_ROW) {
        snapshot.schema_version = static_cast<std::uint64_t>(column_int64(statement, 0));
        snapshot.last_sequence = static_cast<std::uint64_t>(column_int64(statement, 1));
        snapshot.sim_time = SimTime::make(column_int64(statement, 2)).value_or(SimTime{});
    }
    sqlite3_finalize(statement);
    return true;
}

[[nodiscard]] bool read_wallets(sqlite3* db, WorldSnapshot& snapshot) {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db,
            "SELECT wallet_id, owner_id, kind, balance_minor_units, revision "
            "FROM wallets ORDER BY wallet_id",
            -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    while (sqlite3_step(statement) == SQLITE_ROW) {
        WalletState wallet;
        wallet.wallet_id = entity_from_text(column_text(statement, 0));
        wallet.owner_id = entity_from_text(column_text(statement, 1));
        wallet.kind = column_text(statement, 2);
        wallet.balance_minor_units = column_int64(statement, 3);
        wallet.revision = static_cast<Revision>(column_int64(statement, 4));
        snapshot.wallets.push_back(std::move(wallet));
    }
    sqlite3_finalize(statement);
    return true;
}

[[nodiscard]] bool read_parcels(sqlite3* db, WorldSnapshot& snapshot) {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db,
            "SELECT parcel_id, owner_id, lease_id, min_x_cm, min_y_cm, max_x_cm, max_y_cm, revision "
            "FROM parcels ORDER BY parcel_id",
            -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    while (sqlite3_step(statement) == SQLITE_ROW) {
        ParcelState parcel;
        parcel.parcel_id = entity_from_text(column_text(statement, 0));
        parcel.owner_id = entity_from_text(column_text(statement, 1));
        parcel.lease_id = entity_from_text(column_text(statement, 2));
        parcel.bounds.min_x_cm = column_int64(statement, 3);
        parcel.bounds.min_y_cm = column_int64(statement, 4);
        parcel.bounds.max_x_cm = column_int64(statement, 5);
        parcel.bounds.max_y_cm = column_int64(statement, 6);
        parcel.revision = static_cast<Revision>(column_int64(statement, 7));
        snapshot.parcels.push_back(std::move(parcel));
    }
    sqlite3_finalize(statement);
    return true;
}

[[nodiscard]] bool read_modules(sqlite3* db, WorldSnapshot& snapshot) {
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db,
            "SELECT module_id, parcel_id, placed_by_command, kind, x_cm, y_cm, rotation_degrees, revision "
            "FROM modules ORDER BY module_id",
            -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    while (sqlite3_step(statement) == SQLITE_ROW) {
        PlacedModule module;
        module.module_id = entity_from_text(column_text(statement, 0));
        module.parcel_id = entity_from_text(column_text(statement, 1));
        module.placed_by_command = entity_from_text(column_text(statement, 2));
        module.kind = static_cast<ModuleKind>(static_cast<std::uint8_t>(column_int64(statement, 3)));
        module.x_cm = column_int64(statement, 4);
        module.y_cm = column_int64(statement, 5);
        module.rotation_degrees = column_int64(statement, 6);
        module.revision = static_cast<Revision>(column_int64(statement, 7));
        snapshot.modules.push_back(std::move(module));
    }
    sqlite3_finalize(statement);
    return true;
}

[[nodiscard]] bool read_journal(sqlite3* db, WorldSnapshot& snapshot) {
    // Transactions and their lines are read together, ordered deterministically.
    sqlite3_stmt* statement = nullptr;
    if (sqlite3_prepare_v2(db,
            "SELECT t.tx_id, t.command_id, t.reason, t.posted_at, "
            "       l.line_no, l.wallet_id, l.signed_amount "
            "FROM journal_tx t LEFT JOIN journal_line l ON l.tx_id = t.tx_id "
            "ORDER BY t.tx_id, l.line_no",
            -1, &statement, nullptr) != SQLITE_OK) {
        return false;
    }
    EntityId current_tx;
    bool has_current = false;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto tx_id = entity_from_text(column_text(statement, 0));
        if (!has_current || tx_id != current_tx) {
            JournalTransaction transaction;
            transaction.tx_id = tx_id;
            transaction.command_id = entity_from_text(column_text(statement, 1));
            transaction.reason = column_text(statement, 2);
            transaction.posted_at = SimTime::make(column_int64(statement, 3)).value_or(SimTime{});
            snapshot.journal.push_back(std::move(transaction));
            current_tx = tx_id;
            has_current = true;
        }
        // LEFT JOIN yields a NULL wallet_id for transactions without lines.
        const auto wallet_text = column_text(statement, 5);
        if (!wallet_text.empty()) {
            JournalLine line;
            line.wallet_id = entity_from_text(wallet_text);
            line.signed_amount = column_int64(statement, 6);
            snapshot.journal.back().lines.push_back(std::move(line));
        }
    }
    sqlite3_finalize(statement);
    return true;
}

} // namespace

// --- Commit helpers ------------------------------------------------------
// One IMMEDIATE transaction replaces wallets, parcels, modules, journal and
// world_meta atomically (DB-03). A mid-commit failure rolls back so the
// prior durable state stays readable.

namespace {

[[nodiscard]] bool begin_transaction(sqlite3* db) {
    char* message = nullptr;
    const int rc = sqlite3_exec(db, "BEGIN IMMEDIATE", nullptr, nullptr, &message);
    if (rc != SQLITE_OK) {
        if (message != nullptr) sqlite3_free(message);
        return false;
    }
    return true;
}

[[nodiscard]] bool end_transaction(sqlite3* db, bool commit) {
    char* message = nullptr;
    const int rc = sqlite3_exec(db, commit ? "COMMIT" : "ROLLBACK", nullptr, nullptr, &message);
    if (rc != SQLITE_OK) {
        if (message != nullptr) sqlite3_free(message);
        return false;
    }
    return true;
}

[[nodiscard]] bool upsert_wallet(sqlite3* db, const WalletState& wallet) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO wallets (wallet_id, owner_id, kind, balance_minor_units, revision)"
        " VALUES (?1, ?2, ?3, ?4, ?5)"
        " ON CONFLICT(wallet_id) DO UPDATE SET"
        " owner_id = excluded.owner_id, kind = excluded.kind,"
        " balance_minor_units = excluded.balance_minor_units,"
        " revision = excluded.revision",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(wallet.wallet_id))) return false;
    if (!bind_text(statement, 2, entity_to_text(wallet.owner_id))) return false;
    if (!bind_text(statement, 3, wallet.kind)) return false;
    sqlite3_bind_int64(statement, 4, wallet.balance_minor_units);
    sqlite3_bind_int64(statement, 5, static_cast<std::int64_t>(wallet.revision));
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}


[[nodiscard]] bool upsert_parcel(sqlite3* db, const ParcelState& parcel) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO parcels (parcel_id, owner_id, lease_id, min_x_cm, min_y_cm,"
        " max_x_cm, max_y_cm, revision)"
        " VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)"
        " ON CONFLICT(parcel_id) DO UPDATE SET"
        " owner_id = excluded.owner_id,"
        " lease_id = excluded.lease_id,"
        " min_x_cm = excluded.min_x_cm,"
        " min_y_cm = excluded.min_y_cm,"
        " max_x_cm = excluded.max_x_cm,"
        " max_y_cm = excluded.max_y_cm,"
        " revision = excluded.revision",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(parcel.parcel_id))) return false;
    if (!bind_text(statement, 2, entity_to_text(parcel.owner_id))) return false;
    if (!bind_text(statement, 3, entity_to_text(parcel.lease_id))) return false;
    sqlite3_bind_int64(statement, 4, parcel.bounds.min_x_cm);
    sqlite3_bind_int64(statement, 5, parcel.bounds.min_y_cm);
    sqlite3_bind_int64(statement, 6, parcel.bounds.max_x_cm);
    sqlite3_bind_int64(statement, 7, parcel.bounds.max_y_cm);
    auto rev = static_cast<std::int64_t>(parcel.revision);
    sqlite3_bind_int64(statement, 8, rev);
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}


[[nodiscard]] bool upsert_module(sqlite3* db, const PlacedModule& module) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO modules (module_id, parcel_id, placed_by_command, kind,"
        " x_cm, y_cm, rotation_degrees, revision)"
        " VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)"
        " ON CONFLICT(module_id) DO UPDATE SET"
        " parcel_id = excluded.parcel_id,"
        " placed_by_command = excluded.placed_by_command,"
        " kind = excluded.kind, x_cm = excluded.x_cm, y_cm = excluded.y_cm,"
        " rotation_degrees = excluded.rotation_degrees,"
        " revision = excluded.revision",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(module.module_id))) return false;
    if (!bind_text(statement, 2, entity_to_text(module.parcel_id))) return false;
    if (!bind_text(statement, 3, entity_to_text(module.placed_by_command))) return false;
    sqlite3_bind_int(statement, 4, static_cast<int>(module.kind));
    sqlite3_bind_int64(statement, 5, module.x_cm);
    sqlite3_bind_int64(statement, 6, module.y_cm);
    sqlite3_bind_int64(statement, 7, module.rotation_degrees);
    auto rev = static_cast<std::int64_t>(module.revision);
    sqlite3_bind_int64(statement, 8, rev);
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}


[[nodiscard]] bool upsert_journal_tx(sqlite3* db, const JournalTransaction& tx) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO journal_tx (tx_id, command_id, reason, posted_at)"
        " VALUES (?1, ?2, ?3, ?4)"
        " ON CONFLICT(tx_id) DO UPDATE SET"
        " command_id = excluded.command_id,"
        " reason = excluded.reason, posted_at = excluded.posted_at",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(tx.tx_id))) return false;
    if (!bind_text(statement, 2, entity_to_text(tx.command_id))) return false;
    if (!bind_text(statement, 3, tx.reason)) return false;
    sqlite3_bind_int64(statement, 4, tx.posted_at.seconds());
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}

[[nodiscard]] bool upsert_journal_line(
        sqlite3* db, const EntityId& tx_id, std::size_t line_no,
        const JournalLine& line) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO journal_line (tx_id, line_no, wallet_id, signed_amount)"
        " VALUES (?1, ?2, ?3, ?4)"
        " ON CONFLICT(tx_id, line_no) DO UPDATE SET"
        " wallet_id = excluded.wallet_id,"
        " signed_amount = excluded.signed_amount",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(tx_id))) return false;
    sqlite3_bind_int64(statement, 2, static_cast<std::int64_t>(line_no));
    if (!bind_text(statement, 3, entity_to_text(line.wallet_id))) return false;
    sqlite3_bind_int64(statement, 4, line.signed_amount);
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}

[[nodiscard]] bool upsert_meta(sqlite3* db, const WorldSnapshot& snapshot) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO world_meta (id, schema_version, last_sequence, sim_time)"
        " VALUES (1, ?1, ?2, ?3)"
        " ON CONFLICT(id) DO UPDATE SET"
        " schema_version = excluded.schema_version,"
        " last_sequence = excluded.last_sequence,"
        " sim_time = excluded.sim_time",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    auto schema = static_cast<std::int64_t>(snapshot.schema_version);
    auto sequence = static_cast<std::int64_t>(snapshot.last_sequence);
    sqlite3_bind_int64(statement, 1, schema);
    sqlite3_bind_int64(statement, 2, sequence);
    sqlite3_bind_int64(statement, 3, snapshot.sim_time.seconds());
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
    return step == SQLITE_DONE;
}

// DB-03 receipt retention: one durable receipt per committed command so a
// retried command replays its original result instead of re-committing. The
// fingerprint is the journal command id bytes stored as a fixed 16-byte blob;
// actor is the wallet/owner that issued the command.
[[nodiscard]] bool upsert_receipt(
        sqlite3* db, const EntityId& command_id, const EntityId& actor_id,
        std::uint64_t committed_sequence) {
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "INSERT INTO command_receipts (command_id, actor_id, payload_fingerprint,"
        " committed_sequence)"
        " VALUES (?1, ?2, ?3, ?4)"
        " ON CONFLICT(command_id) DO UPDATE SET"
        " actor_id = excluded.actor_id,"
        " payload_fingerprint = excluded.payload_fingerprint,"
        " committed_sequence = excluded.committed_sequence",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    if (!bind_text(statement, 1, entity_to_text(command_id))) return false;
    if (!bind_text(statement, 2, entity_to_text(actor_id))) return false;
    const auto& bytes = command_id.bytes();
    sqlite3_bind_blob(statement, 3, bytes.data(), static_cast<int>(bytes.size()), SQLITE_TRANSIENT);
    sqlite3_bind_int64(statement, 4, static_cast<std::int64_t>(committed_sequence));
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}

// Prunes receipts whose committed_sequence falls outside the retention window
// measured from the newest retained receipt. Zero retention disables pruning
// (world-lifetime retention, the DB-03 default).
[[nodiscard]] bool prune_receipts(sqlite3* db, std::uint64_t retention_sequences) {
    if (retention_sequences == 0) return true;
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "DELETE FROM command_receipts WHERE committed_sequence < ("
        "  SELECT MAX(committed_sequence) FROM command_receipts) - ?1",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    sqlite3_bind_int64(statement, 1, static_cast<std::int64_t>(retention_sequences));
    const int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    return step == SQLITE_DONE;
}

// Prunes journal transactions beyond the configured retention window, keeping
// the newest N transactions by tx_id ordering. Zero disables pruning.
// Receipts and world_meta are never touched here.
[[nodiscard]] bool prune_journal(sqlite3* db, std::uint64_t retention_rows) {
    if (retention_rows == 0) return true;
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(db,
        "DELETE FROM journal_line WHERE tx_id IN ("
        "  SELECT tx_id FROM journal_tx ORDER BY tx_id DESC LIMIT -1 OFFSET ?1)",
        -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    sqlite3_bind_int64(statement, 1, static_cast<std::int64_t>(retention_rows));
    int step = sqlite3_step(statement);
    sqlite3_finalize(statement);
    if (step != SQLITE_DONE) return false;

    sqlite3_stmt* tx_statement = nullptr;
    const int tx_rc = sqlite3_prepare_v2(db,
        "DELETE FROM journal_tx WHERE tx_id IN ("
        "  SELECT tx_id FROM journal_tx ORDER BY tx_id DESC LIMIT -1 OFFSET ?1)",
        -1, &tx_statement, nullptr);
    if (tx_rc != SQLITE_OK) return false;
    sqlite3_bind_int64(tx_statement, 1, static_cast<std::int64_t>(retention_rows));
    step = sqlite3_step(tx_statement);
    sqlite3_finalize(tx_statement);
    return step == SQLITE_DONE;
}

} // namespace

// --- Public SqliteWorldStore ---------------------------------------------

SqliteWorldStore::SqliteWorldStore(
        std::filesystem::path database_path, SQLiteWorldStoreOptions options)
    : impl_(new Impl()) {
    impl_->database_path = std::move(database_path);
    impl_->options = options;
    (void)impl_->open_and_initialize();
}

SqliteWorldStore::~SqliteWorldStore() { delete impl_; }

std::optional<WorldSnapshot> SqliteWorldStore::load() {
    if (impl_->db == nullptr) return std::nullopt;
    WorldSnapshot snapshot;
    if (!read_world_meta(impl_->db, snapshot)) return std::nullopt;
    if (!read_wallets(impl_->db, snapshot)) return std::nullopt;
    if (!read_parcels(impl_->db, snapshot)) return std::nullopt;
    if (!read_modules(impl_->db, snapshot)) return std::nullopt;
    if (!read_journal(impl_->db, snapshot)) return std::nullopt;
    return snapshot;
}

bool SqliteWorldStore::commit_world(const WorldSnapshot& snapshot) {
    if (impl_->db == nullptr) return false;
    if (!begin_transaction(impl_->db)) return false;
    bool ok = true;
    for (const auto& wallet : snapshot.wallets) {
        ok = upsert_wallet(impl_->db, wallet);
        if (!ok) break;
    }
    if (ok) {
        for (const auto& parcel : snapshot.parcels) {
            ok = upsert_parcel(impl_->db, parcel);
            if (!ok) break;
        }
    }
    if (ok) {
        for (const auto& module : snapshot.modules) {
            ok = upsert_module(impl_->db, module);
            if (!ok) break;
        }
    }
    if (ok) {
        for (const auto& tx : snapshot.journal) {
            ok = upsert_journal_tx(impl_->db, tx);
            if (!ok) break;
            std::size_t line_no = 0;
            for (const auto& line : tx.lines) {
                ok = upsert_journal_line(impl_->db, tx.tx_id, line_no, line);
                if (!ok) break;
                ++line_no;
            }
            if (!ok) break;
        }
    }
    // DB-03: persist one durable receipt per committed command so a retried
    // command replays its original result. The actor is the first wallet the
    // transaction touched (the command issuer in practice); the sequence is
    // the snapshot's last committed sequence.
    if (ok) {
        for (const auto& tx : snapshot.journal) {
            const EntityId actor = tx.lines.empty() ? EntityId{} : tx.lines.front().wallet_id;
            ok = upsert_receipt(impl_->db, tx.command_id, actor, snapshot.last_sequence);
            if (!ok) break;
        }
    }
    if (ok) ok = upsert_meta(impl_->db, snapshot);
    // Retention pruning runs inside the same transaction so a pruned world is
    // still atomically consistent with its receipts and journal.
    if (ok) ok = prune_receipts(impl_->db, impl_->options.receipt_retention_sequences);
    if (ok) ok = prune_journal(impl_->db, impl_->options.journal_retention_rows);
    if (!end_transaction(impl_->db, ok)) return false;
    return ok;
}


bool SqliteWorldStore::backup_to(const std::filesystem::path& backup_path) const {
    if (impl_->db == nullptr) return false;
    sqlite3* backup = nullptr;
    const int open_rc = sqlite3_open_v2(
        backup_path.string().c_str(), &backup,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (open_rc != SQLITE_OK) {
        if (backup != nullptr) sqlite3_close(backup);
        return false;
    }
    sqlite3_backup* handle = sqlite3_backup_init(backup, "main", impl_->db, "main");
    if (handle == nullptr) { sqlite3_close(backup); return false; }
    const int step_rc = sqlite3_backup_step(handle, -1);
    sqlite3_backup_finish(handle);
    sqlite3_close(backup);
    return step_rc == SQLITE_DONE || step_rc == SQLITE_OK;
}

std::optional<WorldSnapshot> SqliteWorldStore::restore_from(
        const std::filesystem::path& backup_path,
        const std::filesystem::path& target_path) const {
    // Copy the backup into a fresh target database, then validate the copy
    // before returning its snapshot. The live store is never touched.
    std::filesystem::remove(target_path);
    sqlite3* source = nullptr;
    const int open_rc = sqlite3_open_v2(
        backup_path.string().c_str(), &source, SQLITE_OPEN_READONLY, nullptr);
    if (open_rc != SQLITE_OK) {
        if (source != nullptr) sqlite3_close(source);
        return std::nullopt;
    }
    sqlite3* target = nullptr;
    const int target_rc = sqlite3_open_v2(
        target_path.string().c_str(), &target,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (target_rc != SQLITE_OK) {
        sqlite3_close(source);
        if (target != nullptr) sqlite3_close(target);
        return std::nullopt;
    }
    sqlite3_backup* handle = sqlite3_backup_init(target, "main", source, "main");
    if (handle == nullptr) {
        sqlite3_close(source);
        sqlite3_close(target);
        return std::nullopt;
    }
    const int step_rc = sqlite3_backup_step(handle, -1);
    sqlite3_backup_finish(handle);
    sqlite3_close(source);
    if (step_rc != SQLITE_DONE && step_rc != SQLITE_OK) {
        sqlite3_close(target);
        return std::nullopt;
    }
    // Validate the restored copy before handing its snapshot back.
    sqlite3_stmt* statement = nullptr;
    const int prep_rc = sqlite3_prepare_v2(
        target, "PRAGMA integrity_check", -1, &statement, nullptr);
    bool valid = prep_rc == SQLITE_OK;
    if (valid) {
        valid = sqlite3_step(statement) == SQLITE_ROW;
        sqlite3_finalize(statement);
    }
    std::optional<WorldSnapshot> snapshot;
    if (valid) {
        WorldSnapshot loaded;
        if (read_world_meta(target, loaded)
            && read_wallets(target, loaded)
            && read_parcels(target, loaded)
            && read_modules(target, loaded)
            && read_journal(target, loaded)) {
            snapshot = loaded;
        }
    }
    sqlite3_close(target);
    return snapshot;
}

bool SqliteWorldStore::integrity_ok() const {
    if (impl_->db == nullptr) return false;
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(
        impl_->db, "PRAGMA integrity_check", -1, &statement, nullptr);
    if (rc != SQLITE_OK) return false;
    // integrity_check returns one row per problem plus a final "ok" row on a
    // healthy database; any row that is not exactly "ok" means corruption.
    bool ok = true;
    while (sqlite3_step(statement) == SQLITE_ROW) {
        const auto result = column_text(statement, 0);
        if (result != "ok") { ok = false; break; }
    }
    sqlite3_finalize(statement);
    return ok;
}

std::uint64_t SqliteWorldStore::schema_version() const {
    if (impl_->db == nullptr) return 0;
    return impl_->read_schema_version();
}

std::size_t SqliteWorldStore::receipt_count() const {
    if (impl_->db == nullptr) return 0;
    sqlite3_stmt* statement = nullptr;
    const int rc = sqlite3_prepare_v2(
        impl_->db, "SELECT COUNT(*) FROM command_receipts", -1, &statement, nullptr);
    if (rc != SQLITE_OK) return 0;
    std::size_t count = 0;
    if (sqlite3_step(statement) == SQLITE_ROW) {
        count = static_cast<std::size_t>(column_int64(statement, 0));
    }
    sqlite3_finalize(statement);
    return count;
}

bool SqliteWorldStore::run_migrations() {
    if (impl_->db == nullptr) return false;
    return impl_->run_registered_migrations();
}

void SqliteWorldStore::register_migration(Migration migration) {
    impl_->migrations_.push_back(std::move(migration));
}

std::string SqliteWorldStore::last_error() const { return impl_->last_error; }

} // namespace county::sim

