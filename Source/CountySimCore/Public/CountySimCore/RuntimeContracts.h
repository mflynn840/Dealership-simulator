#pragma once

#include "CountySimCore/Types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <vector>

namespace county::sim {

class IClock {
public:
    virtual ~IClock() = default;
    [[nodiscard]] virtual SimTime now() const noexcept = 0;
};

class FakeClock final : public IClock {
public:
    explicit FakeClock(SimTime start = {}) noexcept : current_(start) {}
    [[nodiscard]] SimTime now() const noexcept override { return current_; }
    [[nodiscard]] bool advance_to(SimTime next) noexcept;
    [[nodiscard]] bool advance_by(std::int64_t delta_seconds) noexcept;

private:
    SimTime current_;
};

struct ExpectedRevision {
    EntityId entity_id;
    Revision revision = 0;
};

[[nodiscard]] bool revisions_match(
    const std::map<EntityId, Revision>& current,
    const std::vector<ExpectedRevision>& expected) noexcept;

using PayloadFingerprint = std::array<std::uint8_t, 32>;

struct CommandReceipt {
    EntityId command_id;
    EntityId actor_id;
    PayloadFingerprint payload_fingerprint{};
    std::uint64_t committed_sequence = 0;
};

enum class ReceiptDecision : std::uint8_t {
    NewCommand,
    ReplayOriginal,
    IdempotencyConflict,
    InvalidCommandId,
};

class CommandReceiptRegistry {
public:
    [[nodiscard]] ReceiptDecision classify(
        EntityId command_id,
        EntityId actor_id,
        const PayloadFingerprint& fingerprint) const noexcept;
    [[nodiscard]] bool record(CommandReceipt receipt);
    [[nodiscard]] std::optional<CommandReceipt> find(EntityId command_id) const;

private:
    std::map<EntityId, CommandReceipt> receipts_;
};

struct ScheduledTask {
    SimTime due_time;
    std::int32_t priority = 0;
    EntityId entity_id;
    EntityId task_id;
    std::uint64_t lease_epoch = 0;
};

class DeterministicScheduler {
public:
    [[nodiscard]] bool schedule(ScheduledTask task);
    [[nodiscard]] std::vector<ScheduledTask> take_due(SimTime now, std::size_t limit);
    [[nodiscard]] std::size_t size() const noexcept { return queue_.size(); }

private:
    struct Later {
        bool operator()(const ScheduledTask& lhs, const ScheduledTask& rhs) const noexcept;
    };

    std::priority_queue<ScheduledTask, std::vector<ScheduledTask>, Later> queue_;
    std::set<EntityId> queued_task_ids_;
};

} // namespace county::sim
