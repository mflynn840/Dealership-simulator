// Bank ledger and wallet domain for the durable player/account slice.
// Pure C++20; no UObject or engine dependencies. Owns journal-posting rules
// per ECON-01/ECON-02: balanced debit/credit entries, checked currency,
// idempotent transfers with receipts, and no unauthorized overdraft.
#pragma once

#include "CountySimCore/RuntimeContracts.h"
#include "CountySimCore/Types.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace county::sim {

// Reason codes for rejected bank commands (CORE_ARCHITECTURE §4 taxonomy).
enum class BankError : std::uint8_t {
    None,
    InvalidWallet,
    InvalidAmount,
    InsufficientFunds,
    IdempotencyConflict,
    InvalidCommandId,
    UnknownReceipt,
};

struct JournalLine {
    // Signed minor-unit amount; negative = debit from wallet, positive =
    // credit to wallet. Sum of lines in a transaction must be zero.
    EntityId wallet_id;
    std::int64_t signed_amount = 0;
};

struct JournalTransaction {
    EntityId tx_id;
    EntityId command_id;
    std::string reason;
    SimTime posted_at;
    std::vector<JournalLine> lines;
};

struct WalletState {
    EntityId wallet_id;
    EntityId owner_id;
    std::string kind;                 // "personal", "company", "escrow", "treasury"
    std::int64_t balance_minor_units = 0;  // checked, may not go negative
    Revision revision = 0;
};

struct TransferResult {
    BankError error = BankError::None;
    EntityId tx_id;
    std::int64_t committed_sequence = 0;
    // Resulting balances after commit (post-debit, post-credit).
    std::int64_t debit_wallet_balance = 0;
    std::int64_t credit_wallet_balance = 0;
};

// In-memory authoritative bank. A persistence adapter later journals every
// committed transaction to durable storage through the same public API.
class COUNTYSIMCORE_API Bank {
public:
    Bank() = default;

    // Opens or returns the wallet. Owner and kind are immutable after open.
    [[nodiscard]] bool open_wallet(EntityId wallet_id, EntityId owner_id, std::string kind);
    [[nodiscard]] bool has_wallet(EntityId wallet_id) const;
    [[nodiscard]] std::optional<WalletState> wallet(EntityId wallet_id) const;
    [[nodiscard]] std::size_t wallet_count() const noexcept { return wallets_.size(); }

    // Atomic debit/credit transfer between two opened wallets. Idempotent by
    // command_id: retries with the same command return the original result;
    // a different payload with the same command is a conflict.
    [[nodiscard]] TransferResult transfer(
        EntityId command_id,
        EntityId actor_id,
        EntityId debit_wallet_id,
        EntityId credit_wallet_id,
        std::int64_t amount_minor_units,
        const std::string& reason,
        SimTime at);

    // Explicit opening-balance credit (ECON-01 initialization event / ECON-03
    // seed capital). The only way a wallet receives funds without a matching
    // debit inside this world; every other flow is zero-sum. Idempotent by
    // command_id like transfers. The wallet must already be open.
    [[nodiscard]] TransferResult opening_balance(
        EntityId command_id,
        EntityId actor_id,
        EntityId wallet_id,
        std::int64_t amount_minor_units,
        const std::string& reason,
        SimTime at);

    // Replay support for persistence adapters (DB-02): applies a journaled
    // transaction to balances without receipt enforcement. Adapters replay
    // captured entries verbatim; receipts are rebuilt from the journal by the
    // adapter when live commands resume. Returns false on mismatch.
    [[nodiscard]] bool apply_replay_entry(const JournalTransaction& transaction, const CommandReceipt* receipt = nullptr);

    [[nodiscard]] const std::map<EntityId, WalletState>& wallets() const noexcept { return wallets_; }
    [[nodiscard]] std::optional<CommandReceipt> receipt(EntityId command_id) const { return receipts_.find(command_id); }

    // Journal access for persistence/replay adapters.
    [[nodiscard]] const std::vector<JournalTransaction>& journal() const noexcept { return journal_; }

    // Domain reconciliation invariant: sum of all wallet balances equals sum
    // of all posted journal line amounts (zero-sum transfers). Used by tests
    // and by a future adapter before checkpointing.
    [[nodiscard]] bool journal_balances_wallets() const noexcept;

private:
    std::map<EntityId, WalletState> wallets_;
    std::vector<JournalTransaction> journal_;
    CommandReceiptRegistry receipts_;
    std::uint64_t next_sequence_ = 1;
};

} // namespace county::sim
