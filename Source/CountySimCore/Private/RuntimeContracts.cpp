#include "CountySimCore/RuntimeContracts.h"

#include <algorithm>
#include <utility>

namespace county::sim {

bool FakeClock::advance_to(SimTime next) noexcept {
    if (next < current_) return false;
    current_ = next;
    return true;
}

bool FakeClock::advance_by(std::int64_t delta_seconds) noexcept {
    const auto next = current_.checked_advance(delta_seconds);
    return next && advance_to(*next);
}

bool revisions_match(
    const std::map<EntityId, Revision>& current,
    const std::vector<ExpectedRevision>& expected) noexcept {
    EntityId previous;
    bool first = true;
    for (const auto& requirement : expected) {
        if (requirement.entity_id.is_nil()) return false;
        if (!first && !(previous < requirement.entity_id)) return false;
        const auto found = current.find(requirement.entity_id);
        if (found == current.end() || found->second != requirement.revision) return false;
        previous = requirement.entity_id;
        first = false;
    }
    return true;
}

ReceiptDecision CommandReceiptRegistry::classify(
    EntityId command_id,
    EntityId actor_id,
    const PayloadFingerprint& fingerprint) const noexcept {
    if (command_id.is_nil()) return ReceiptDecision::InvalidCommandId;
    const auto found = receipts_.find(command_id);
    if (found == receipts_.end()) return ReceiptDecision::NewCommand;
    const auto& prior = found->second;
    return prior.actor_id == actor_id && prior.payload_fingerprint == fingerprint
        ? ReceiptDecision::ReplayOriginal
        : ReceiptDecision::IdempotencyConflict;
}

bool CommandReceiptRegistry::record(CommandReceipt receipt) {
    if (receipt.command_id.is_nil() || receipt.actor_id.is_nil()) return false;
    return receipts_.emplace(receipt.command_id, std::move(receipt)).second;
}

std::optional<CommandReceipt> CommandReceiptRegistry::find(EntityId command_id) const {
    const auto found = receipts_.find(command_id);
    if (found == receipts_.end()) return std::nullopt;
    return found->second;
}

bool DeterministicScheduler::Later::operator()(
    const ScheduledTask& lhs,
    const ScheduledTask& rhs) const noexcept {
    if (lhs.due_time != rhs.due_time) return lhs.due_time > rhs.due_time;
    if (lhs.priority != rhs.priority) return lhs.priority > rhs.priority;
    if (lhs.entity_id != rhs.entity_id) return lhs.entity_id > rhs.entity_id;
    return lhs.task_id > rhs.task_id;
}

bool DeterministicScheduler::schedule(ScheduledTask task) {
    if (task.entity_id.is_nil() || task.task_id.is_nil()) return false;
    if (!queued_task_ids_.insert(task.task_id).second) return false;
    queue_.push(std::move(task));
    return true;
}

std::vector<ScheduledTask> DeterministicScheduler::take_due(SimTime now, std::size_t limit) {
    std::vector<ScheduledTask> ready;
    ready.reserve(std::min(limit, queue_.size()));
    while (ready.size() < limit && !queue_.empty() && queue_.top().due_time <= now) {
        ready.push_back(queue_.top());
        queued_task_ids_.erase(queue_.top().task_id);
        queue_.pop();
    }
    return ready;
}

} // namespace county::sim
