#include "CountySimCore/BusinessOperations.h"

#include <limits>

namespace county::sim {
namespace {
constexpr std::array<BusinessProfile, static_cast<std::size_t>(BusinessActivity::Count)> profiles{{
    {"Merchandise", "Shelf goods", 12, 12, 12000, 26000, 0},
    {"Ingredients", "Prepared meals", 4, 4, 8500, 22000, 0},
    {"Timber and fittings", "Packed furniture", 8, 2, 18000, 48000, 8},
    {"Food seed", "Produce", 6, 12, 6000, 21000, 25},
    {"Detergent", "Customer laundry load", 1, 1, 4500, 14500, 12},
    {"Cabinet service supplies", "Arcade admission", 1, 1, 5000, 19500, 8},
}};

std::optional<std::int64_t> total_after(std::int64_t old_total, std::int64_t addition) {
    const auto total = Money::checked_add(Money::from_minor_units(old_total), Money::from_minor_units(addition));
    if (!total) return std::nullopt;
    return total->minor_units();
}
}

const BusinessProfile* business_profile(BusinessActivity activity) {
    const auto index = static_cast<std::size_t>(activity);
    return index < profiles.size() ? &profiles[index] : nullptr;
}

BusinessOperations::BusinessOperations(Bank& bank, BusinessSnapshot initial)
    : bank_(bank), state_(std::move(initial)) {}

const BusinessSite* BusinessOperations::site(EntityId id) const {
    const auto found = state_.sites.find(id);
    return found == state_.sites.end() ? nullptr : &found->second;
}

bool BusinessOperations::register_site(EntityId id, EntityId owner, EntityId wallet, BusinessActivity activity) {
    const auto account = bank_.wallet(wallet);
    if (id.is_nil() || owner.is_nil() || !account || account->owner_id != owner || !business_profile(activity)) {
        return false;
    }
    BusinessSite initial{};
    initial.owner = owner;
    initial.wallet = wallet;
    initial.activity = activity;
    return state_.sites.emplace(id, initial).second;
}

bool BusinessOperations::change_activity(EntityId id, EntityId owner, BusinessActivity activity) {
    auto found = state_.sites.find(id);
    if (!business_profile(activity) || found == state_.sites.end()) return false;
    BusinessSite& current = found->second;
    if (current.owner != owner || current.next_action != BusinessAction::Receive ||
        current.inputs != 0 || current.outputs != 0 || current.revision == std::numeric_limits<Revision>::max()) return false;
    current.activity = activity;
    ++current.revision;
    return true;
}

BusinessResult BusinessOperations::execute(const BusinessCommand& command, SimTime now) {
    if (command.id.is_nil() || command.actor.is_nil() || command.site.is_nil()) return {BusinessError::Invalid};
    if (const auto receipt = state_.receipts.find(command.id); receipt != state_.receipts.end()) {
        return receipt->second.command == command ? receipt->second.result : BusinessResult{BusinessError::Conflict};
    }

    auto found = state_.sites.find(command.site);
    if (found == state_.sites.end() || found->second.owner != command.actor) return {BusinessError::Denied};
    auto& current = found->second;
    if (current.revision != command.expected_revision) return {BusinessError::Stale, current.revision};
    if (current.next_action != command.action) return {BusinessError::WrongAction, current.revision};
    const auto* profile = business_profile(current.activity);
    if (!profile || current.revision == std::numeric_limits<Revision>::max()) return {BusinessError::Invalid};

    auto next = current;
    auto& offered = state_.supplier_stock[static_cast<std::size_t>(current.activity)];
    auto next_offered = offered;
    EntityId debit;
    EntityId credit;
    std::int64_t charge = 0;
    const char* reason = nullptr;
    switch (command.action) {
        case BusinessAction::Receive: {
            if (offered < profile->input_units) return {BusinessError::StockExhausted};
            if (command.price_basis_points < 1000 || command.price_basis_points > 50000 ||
                current.inputs != 0 || current.outputs != 0) return {BusinessError::Invalid};
            const auto expenses = total_after(current.expenses, profile->input_price);
            const auto quote = Money::checked_multiply(Money::from_minor_units(profile->sale_price),
                                                       command.price_basis_points);
            if (!expenses || !quote) return {BusinessError::Invalid};
            next.quoted_price = quote->minor_units() / 10000;
            next.expenses = *expenses;
            next.inputs = profile->input_units;
            next_offered -= profile->input_units;
            debit = current.wallet;
            credit = state_.supplier_wallet;
            charge = profile->input_price;
            reason = "Business supply receipt";
            next.next_action = BusinessAction::Start;
            break;
        }
        case BusinessAction::Start: {
            const auto available = Quantity::make(current.inputs);
            const auto needed = Quantity::make(profile->input_units);
            const auto remainder = available && needed ? Quantity::checked_subtract(*available, *needed) : std::nullopt;
            const auto ready = now.checked_advance(profile->duration_seconds);
            if (!remainder || !ready) return {BusinessError::Invalid};
            next.inputs = remainder->units();
            next.ready_at = *ready;
            next.next_action = BusinessAction::Finish;
            break;
        }
        case BusinessAction::Finish:
            if (now < current.ready_at) return {BusinessError::Busy, current.revision};
            if (current.outputs != 0) return {BusinessError::Invalid};
            next.outputs = profile->output_units;
            next.next_action = BusinessAction::Settle;
            break;
        case BusinessAction::Settle: {
            if (current.outputs != profile->output_units || current.quoted_price <= 0) return {BusinessError::Invalid};
            const auto revenue = total_after(current.revenue, current.quoted_price);
            const auto cycles = total_after(current.cycles, 1);
            if (!revenue || !cycles) return {BusinessError::Invalid};
            debit = state_.buyer_wallet;
            credit = current.wallet;
            charge = current.quoted_price;
            reason = "Business customer settlement";
            next.revenue = *revenue;
            next.cycles = *cycles;
            next.outputs = 0;
            next.quoted_price = 0;
            next.ready_at = {};
            next.next_action = BusinessAction::Receive;
            break;
        }
        default: return {BusinessError::Invalid};
    }

    if (reason) {
        const auto payment = bank_.transfer(command.id, command.actor, debit, credit, charge, reason, now);
        if (payment.error != BankError::None || payment.tx_id.is_nil()) {
            return {BusinessError::PaymentRejected};
        }
    }
    ++next.revision;
    current = next;
    offered = next_offered;
    const BusinessResult result{BusinessError::None, next.revision};
    state_.receipts.emplace(command.id, BusinessReceipt{command, result});
    return result;
}

} // namespace county::sim
