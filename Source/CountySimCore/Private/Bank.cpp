#include "CountySimCore/Bank.h"

#include <utility>

namespace county::sim {

bool Bank::open_wallet(EntityId wallet_id, EntityId owner_id, std::string kind) {
    if (wallet_id.is_nil()) return false;
    if (wallets_.count(wallet_id) != 0) return false;
    if (kind.empty()) return false;

    WalletState state;
    state.wallet_id = wallet_id;
    state.owner_id = owner_id;
    state.kind = std::move(kind);
    state.balance_minor_units = 0;
    state.revision = 0;
    wallets_.emplace(wallet_id, state);
    return true;
}

bool Bank::has_wallet(EntityId wallet_id) const {
    return wallets_.count(wallet_id) != 0;
}

std::optional<WalletState> Bank::wallet(EntityId wallet_id) const {
    const auto found = wallets_.find(wallet_id);
    if (found == wallets_.end()) return std::nullopt;
    return found->second;
}

TransferResult Bank::transfer(
    EntityId command_id,
    EntityId actor_id,
    EntityId debit_wallet_id,
    EntityId credit_wallet_id,
    std::int64_t amount_minor_units,
    const std::string& reason,
    SimTime at) {
    TransferResult result;

    if (command_id.is_nil()) {
        result.error = BankError::InvalidCommandId;
        return result;
    }

    // Canonical fingerprint: amount + wallets + actor so a changed payload
    // with the same command id is rejected as a conflict (CORE-02).
    PayloadFingerprint fingerprint{};
    const auto amount_bytes = static_cast<std::uint64_t>(amount_minor_units);
    for (std::size_t index = 0; index < sizeof(amount_bytes); ++index) {
        fingerprint[index] = static_cast<std::uint8_t>((amount_bytes >> (index * 8)) & 0xffu);
    }
    const auto& debit_bytes = debit_wallet_id.bytes();
    const auto& credit_bytes = credit_wallet_id.bytes();
    const auto& actor_bytes = actor_id.bytes();
    for (std::size_t index = 0; index < 16; ++index) {
        fingerprint[8 + index] = debit_bytes[index];
        fingerprint[16 + index] = credit_bytes[index];
        fingerprint[24 + index] = actor_bytes[index];
    }

    switch (receipts_.classify(command_id, actor_id, fingerprint)) {
        case ReceiptDecision::NewCommand:
            break;
        case ReceiptDecision::ReplayOriginal: {
            const auto receipt = receipts_.find(command_id);
            result.error = BankError::None;
            if (receipt) {
                result.committed_sequence = receipt->committed_sequence;
            }
            return result;
        }
        case ReceiptDecision::IdempotencyConflict:
            result.error = BankError::IdempotencyConflict;
            return result;
        case ReceiptDecision::InvalidCommandId:
            result.error = BankError::InvalidCommandId;
            return result;
    }

    if (debit_wallet_id.is_nil() || credit_wallet_id.is_nil() ||
        debit_wallet_id == credit_wallet_id) {
        result.error = BankError::InvalidWallet;
        return result;
    }
    if (amount_minor_units <= 0 || reason.empty()) {
        result.error = BankError::InvalidAmount;
        return result;
    }

    const auto debit_found = wallets_.find(debit_wallet_id);
    const auto credit_found = wallets_.find(credit_wallet_id);
    if (debit_found == wallets_.end() || credit_found == wallets_.end()) {
        result.error = BankError::InvalidWallet;
        return result;
    }

    const auto amount = Money::from_minor_units(amount_minor_units);
    const auto new_debit = Money::checked_subtract(
        Money::from_minor_units(debit_found->second.balance_minor_units), amount);
    // Wallets are cash accounts: no overdraft, even though Money itself is
    // signed for journal line arithmetic (ECON-01/CORE §2).
    if (!new_debit || new_debit->minor_units() < 0) {
        result.error = BankError::InsufficientFunds;
        return result;
    }
    const auto new_credit = Money::checked_add(
        Money::from_minor_units(credit_found->second.balance_minor_units), amount);
    if (!new_credit) {
        result.error = BankError::InvalidAmount;
        return result;
    }

    // All validation passed: commit balances, journal entry and receipt
    // together. No partial state for any rejection above.
    const auto committed_sequence = next_sequence_;
    const auto& cmd_bytes = command_id.bytes();
    EntityId::Bytes tx_bytes{};
    for (std::size_t index = 0; index < 16; ++index) {
        tx_bytes[index] = static_cast<std::uint8_t>(
            cmd_bytes[index] ^ static_cast<std::uint8_t>(committed_sequence >> ((index % 8) * 8)));
    }
    // Preserve UUID version/variant nibbles for canonical formatting.
    tx_bytes[6] = static_cast<std::uint8_t>((tx_bytes[6] & 0x0f) | 0x70);
    tx_bytes[8] = static_cast<std::uint8_t>((tx_bytes[8] & 0x3f) | 0x80);
    const EntityId tx_id(tx_bytes);

    debit_found->second.balance_minor_units = new_debit->minor_units();
    debit_found->second.revision += 1;
    credit_found->second.balance_minor_units = new_credit->minor_units();
    credit_found->second.revision += 1;
    ++next_sequence_;

    JournalTransaction transaction;
    transaction.tx_id = tx_id;
    transaction.command_id = command_id;
    transaction.reason = reason;
    transaction.posted_at = at;
    transaction.lines.push_back({debit_wallet_id, -amount_minor_units});
    transaction.lines.push_back({credit_wallet_id, amount_minor_units});
    journal_.push_back(std::move(transaction));

    (void)receipts_.record({command_id, actor_id, fingerprint, committed_sequence});

    result.error = BankError::None;
    result.tx_id = tx_id;
    result.committed_sequence = committed_sequence;
    result.debit_wallet_balance = new_debit->minor_units();
    result.credit_wallet_balance = new_credit->minor_units();
    return result;
}


TransferResult Bank::opening_balance(
    EntityId command_id,
    EntityId actor_id,
    EntityId wallet_id,
    std::int64_t amount_minor_units,
    const std::string& reason,
    SimTime at) {
    TransferResult result;

    if (command_id.is_nil()) {
        result.error = BankError::InvalidCommandId;
        return result;
    }

    // Fingerprint covers amount + credited wallet + actor, matching the
    // transfer scheme so receipts share one registry.
    PayloadFingerprint fingerprint{};
    const auto amount_bytes = static_cast<std::uint64_t>(amount_minor_units);
    for (std::size_t index = 0; index < sizeof(amount_bytes); ++index) {
        fingerprint[index] = static_cast<std::uint8_t>((amount_bytes >> (index * 8)) & 0xffu);
    }
    const auto& wallet_bytes = wallet_id.bytes();
    const auto& actor_bytes = actor_id.bytes();
    for (std::size_t index = 0; index < 16; ++index) {
        fingerprint[8 + index] = wallet_bytes[index];
        fingerprint[24 + index] = actor_bytes[index];
    }

    switch (receipts_.classify(command_id, actor_id, fingerprint)) {
        case ReceiptDecision::NewCommand:
            break;
        case ReceiptDecision::ReplayOriginal: {
            const auto receipt = receipts_.find(command_id);
            result.error = BankError::None;
            if (receipt) {
                result.committed_sequence = receipt->committed_sequence;
            }
            return result;
        }
        case ReceiptDecision::IdempotencyConflict:
            result.error = BankError::IdempotencyConflict;
            return result;
        case ReceiptDecision::InvalidCommandId:
            result.error = BankError::InvalidCommandId;
            return result;
    }

    if (wallet_id.is_nil()) {
        result.error = BankError::InvalidWallet;
        return result;
    }
    if (amount_minor_units <= 0 || reason.empty()) {
        result.error = BankError::InvalidAmount;
        return result;
    }
    const auto wallet_found = wallets_.find(wallet_id);
    if (wallet_found == wallets_.end()) {
        result.error = BankError::InvalidWallet;
        return result;
    }

    const auto new_balance = Money::checked_add(
        Money::from_minor_units(wallet_found->second.balance_minor_units),
        Money::from_minor_units(amount_minor_units));
    if (!new_balance) {
        result.error = BankError::InvalidAmount;
        return result;
    }

    const auto committed_sequence = next_sequence_;
    const auto& cmd_bytes = command_id.bytes();
    EntityId::Bytes tx_bytes{};
    for (std::size_t index = 0; index < 16; ++index) {
        tx_bytes[index] = static_cast<std::uint8_t>(
            cmd_bytes[index] ^ static_cast<std::uint8_t>(committed_sequence >> ((index % 8) * 8)));
    }
    tx_bytes[6] = static_cast<std::uint8_t>((tx_bytes[6] & 0x0f) | 0x70);
    tx_bytes[8] = static_cast<std::uint8_t>((tx_bytes[8] & 0x3f) | 0x80);
    const EntityId tx_id(tx_bytes);

    wallet_found->second.balance_minor_units = new_balance->minor_units();
    wallet_found->second.revision += 1;
    ++next_sequence_;

    JournalTransaction transaction;
    transaction.tx_id = tx_id;
    transaction.command_id = command_id;
    transaction.reason = reason;
    transaction.posted_at = at;
    // Single positive line marks the explicit initialization posting; the
    // world-level conservation check is via reconciliation against the seed
    // manifest, not zero-sum (see journal_balances_wallets docs).
    transaction.lines.push_back({wallet_id, amount_minor_units});
    journal_.push_back(std::move(transaction));

    (void)receipts_.record({command_id, actor_id, fingerprint, committed_sequence});

    result.error = BankError::None;
    result.tx_id = tx_id;
    result.committed_sequence = committed_sequence;
    result.credit_wallet_balance = new_balance->minor_units();
    return result;
}

bool Bank::apply_replay_entry(const JournalTransaction& transaction) {
    if (transaction.lines.empty() || transaction.command_id.is_nil()) return false;

    for (const auto& line : transaction.lines) {
        const auto wallet_found = wallets_.find(line.wallet_id);
        if (wallet_found == wallets_.end()) return false;
    }

    for (const auto& line : transaction.lines) {
        auto wallet_found = wallets_.find(line.wallet_id);
        const auto updated = Money::checked_add(
            Money::from_minor_units(wallet_found->second.balance_minor_units),
            Money::from_minor_units(line.signed_amount));
        if (!updated || updated->minor_units() < 0) return false;
    }
    // All lines validated: commit balances and record a receipt keyed to the
    // journal command id with a canonical replay actor (the command id itself,
    // matching how restore_world attributes journal entries). A live
    // resubmission of the same command replays instead of re-committing.
    for (const auto& line : transaction.lines) {
        auto wallet_found = wallets_.find(line.wallet_id);
        wallet_found->second.balance_minor_units += line.signed_amount;
        wallet_found->second.revision += 1;
    }
    journal_.push_back(transaction);

    PayloadFingerprint receipt_fingerprint{};
    if (transaction.lines.size() == 1) {
        // Opening-balance layout: amount[0..7], wallet[8..23], actor[24..39].
        const auto& line = transaction.lines.front();
        const auto signed_amount = static_cast<std::uint64_t>(line.signed_amount);
        for (std::size_t index = 0; index < 8; ++index) {
            receipt_fingerprint[index] = static_cast<std::uint8_t>((signed_amount >> (index * 8)) & 0xffu);
        }
        const auto& wallet_bytes = line.wallet_id.bytes();
        const auto& actor_bytes = transaction.command_id.bytes();
        for (std::size_t index = 0; index < 16; ++index) {
            receipt_fingerprint[8 + index] = wallet_bytes[index];
        }
        for (std::size_t index = 0; index < 8; ++index) {
            receipt_fingerprint[24 + index] = actor_bytes[index];
        }
        (void)receipts_.record({transaction.command_id, transaction.command_id,
            receipt_fingerprint, next_sequence_ - 1});
    }
    return true;
}

std::vector<WalletState> Bank::all_wallets() const {
    std::vector<WalletState> result;
    result.reserve(wallets_.size());
    for (const auto& [id, state] : wallets_) {
        (void)id;
        result.push_back(state);
    }
    return result;
}

bool Bank::journal_balances_wallets() const noexcept {
    // Reconciliation invariant (Bank.h): sum of all wallet balances equals
    // sum of all posted journal line amounts. Opening-balance entries inject
    // external seed capital, so the journal total is nonzero by design;
    // transfers themselves remain zero-sum.
    std::int64_t journal_total = 0;
    for (const auto& transaction : journal_) {
        for (const auto& line : transaction.lines) {
            journal_total += line.signed_amount;
        }
    }
    std::int64_t wallet_total = 0;
    for (const auto& [id, state] : wallets_) {
        (void)id;
        wallet_total += state.balance_minor_units;
    }
    return journal_total == wallet_total;
}

} // namespace county::sim
