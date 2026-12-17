#include "CountySimCore/BusinessOperations.h"

#include <limits>

namespace county::sim {
namespace {
constexpr std::array<BusinessProfile, static_cast<std::size_t>(BusinessActivity::Count)> profiles{{
    {"item.packaged_food", "Merchandise", "Shelf goods", 12, 12, 12000, 26000, 0},
    {"item.raw_food", "Ingredients", "Prepared meals", 4, 4, 8500, 22000, 0},
    {"item.lumber", "Timber", "Packed furniture", 8, 2, 18000, 48000, 8},
    {"item.seed_food", "Food seed", "Produce", 6, 12, 6000, 21000, 25},
    {"item.detergent", "Detergent", "Customer laundry load", 1, 1, 4500, 14500, 12},
    {"item.arcade_part", "Cabinet service supplies", "Arcade admission", 1, 1, 5000, 19500, 8},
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
        current.inputs != 0 || current.prepaid_inputs != 0 || current.outputs != 0 || current.revision == std::numeric_limits<Revision>::max()) return false;
    current.activity = activity;
    ++current.revision;
    return true;
}

bool BusinessOperations::supply_inputs(EntityId command, EntityId seller, EntityId seller_wallet,
                                       EntityId buyer_site, std::string_view item_id, std::int64_t units, SimTime now) {
    const auto seller_account = bank_.wallet(seller_wallet);
    const auto found = state_.sites.find(buyer_site);
    if (command.is_nil() || seller.is_nil() || !seller_account || seller_account->owner_id != seller ||
        found == state_.sites.end() || found->second.owner == seller) return false;
    auto& buyer = found->second;
    const auto* profile = business_profile(buyer.activity);
    if (!profile || profile->input_id != item_id || units != profile->input_units ||
        buyer.prepaid_inputs != 0 || buyer.revision == std::numeric_limits<Revision>::max()) return false;
    const auto expenses = total_after(buyer.expenses, profile->input_price);
    if (!expenses) return false;
    const auto payment = bank_.transfer(command, seller, buyer.wallet, seller_wallet, profile->input_price,
                                        "Business supplier settlement", now);
    if (payment.error != BankError::None || payment.tx_id.is_nil()) return false;
    buyer.prepaid_inputs = units;
    buyer.expenses = *expenses;
    ++buyer.revision;
    return true;
}

bool BusinessOperations::hire(EntityId worker, EntityId employer, EntityId pay_from, EntityId site, CompanyRole role) {
    const auto payer = bank_.wallet(pay_from);
    const auto* workplace = this->site(site);
    if (worker.is_nil() || worker == employer || site.is_nil() || !payer || payer->owner_id != employer ||
        role == CompanyRole::None || role == CompanyRole::Owner ||
        (workplace && (workplace->owner != employer || workplace->wallet != pay_from))) return false;
    if (const auto prior = state_.roster.find(worker); prior != state_.roster.end()) {
        if (prior->second.active || prior->second.employer != employer) return false;
        prior->second = {employer, pay_from, worker, site, role, true};
        return true;
    }
    if (!bank_.has_wallet(worker) && !bank_.open_wallet(worker, worker, "employee")) return false;
    state_.roster.emplace(worker, BusinessEmployment{employer, pay_from, worker, site, role, true});
    return true;
}

bool BusinessOperations::set_worker_role(EntityId worker, EntityId employer, CompanyRole role) {
    const auto found = state_.roster.find(worker);
    if (found == state_.roster.end() || !found->second.active || found->second.employer != employer) return false;
    if (role != CompanyRole::Employee && role != CompanyRole::Manager) return false;
    found->second.role = role;
    return true;
}

CompanyRole BusinessOperations::actor_role_for_site(EntityId actor, EntityId site_id) const {
    if (actor.is_nil() || site_id.is_nil()) return CompanyRole::None;
    const auto found_site = state_.sites.find(site_id);
    if (found_site == state_.sites.end()) return CompanyRole::None;
    if (found_site->second.owner == actor) return CompanyRole::Owner;
    const auto found_worker = state_.roster.find(actor);
    if (found_worker != state_.roster.end() && found_worker->second.active && found_worker->second.site == site_id) {
        return found_worker->second.role;
    }
    return CompanyRole::None;
}

TransferResult BusinessOperations::owner_withdraw(EntityId command, EntityId actor, EntityId site_id,
                                                EntityId destination_wallet, std::int64_t amount, SimTime now) {
    const auto found_site = state_.sites.find(site_id);
    if (found_site == state_.sites.end() || found_site->second.owner != actor) {
        return TransferResult{BankError::InvalidWallet, {}, 0, 0, 0};
    }
    const auto dest = bank_.wallet(destination_wallet);
    if (!dest || dest->owner_id != actor) {
        return TransferResult{BankError::InvalidWallet, {}, 0, 0, 0};
    }
    return bank_.transfer(command, actor, found_site->second.wallet, destination_wallet, amount,
                          "Company owner draw", now);
}

bool BusinessOperations::claim_station(EntityId station_id, EntityId site_id, EntityId actor,
                                       SimTime now, std::int64_t lease_seconds) {
    if (station_id.is_nil() || site_id.is_nil() || actor.is_nil() || lease_seconds <= 0) return false;
    const auto expires = now.checked_advance(lease_seconds);
    if (!expires) return false;
    const auto found = state_.station_leases.find(station_id);
    if (found != state_.station_leases.end()) {
        if (found->second.holder_id != actor && now < found->second.expires_at) {
            return false;
        }
        const auto next_epoch = found->second.epoch + 1;
        found->second = StationLease{station_id, site_id, actor, next_epoch, *expires};
        return true;
    }
    state_.station_leases.emplace(station_id, StationLease{station_id, site_id, actor, 1, *expires});
    return true;
}

bool BusinessOperations::release_station(EntityId station_id, EntityId actor) {
    const auto found = state_.station_leases.find(station_id);
    if (found == state_.station_leases.end()) return false;
    if (found->second.holder_id != actor) return false;
    state_.station_leases.erase(found);
    return true;
}

const StationLease* BusinessOperations::station_lease(EntityId station_id) const {
    const auto found = state_.station_leases.find(station_id);
    return found == state_.station_leases.end() ? nullptr : &found->second;
}

bool BusinessOperations::terminate(EntityId worker, EntityId employer) {
    const auto found = state_.roster.find(worker);
    if (found == state_.roster.end() || found->second.employer != employer || !found->second.active) return false;
    found->second.active = false;
    return true;
}

TransferResult BusinessOperations::pay_worker(EntityId command, EntityId employer, EntityId worker,
                                              std::int64_t amount, SimTime now) {
    const auto found = state_.roster.find(worker);
    if (found == state_.roster.end() || found->second.employer != employer) {
        return TransferResult{BankError::InvalidWallet, {}, 0, 0, 0};
    }
    // A retry of an already accepted payment remains valid after termination.
    if (!found->second.active && !bank_.receipt(command)) return TransferResult{BankError::InvalidWallet, {}, 0, 0, 0};
    return bank_.transfer(command, employer, found->second.pay_from, found->second.wallet, amount,
                          "Business payroll", now);
}

BusinessResult BusinessOperations::execute(const BusinessCommand& command, SimTime now) {
    if (command.id.is_nil() || command.actor.is_nil() || command.site.is_nil()) return {BusinessError::Invalid};
    if (const auto receipt = state_.receipts.find(command.id); receipt != state_.receipts.end()) {
        return receipt->second.command == command ? receipt->second.result : BusinessResult{BusinessError::Conflict};
    }

    auto found = state_.sites.find(command.site);
    const CompanyRole role = actor_role_for_site(command.actor, command.site);
    if (found == state_.sites.end() || (role != CompanyRole::Owner && role != CompanyRole::Manager)) {
        return {BusinessError::Denied};
    }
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
            const bool received_locally = current.prepaid_inputs == profile->input_units;
            if (!received_locally && offered < profile->input_units) return {BusinessError::StockExhausted};
            if (command.price_basis_points < 1000 || command.price_basis_points > 50000 ||
                current.inputs != 0 || current.outputs != 0) return {BusinessError::Invalid};
            const auto expenses = total_after(current.expenses, received_locally ? 0 : profile->input_price);
            const auto quote = Money::checked_multiply(Money::from_minor_units(profile->sale_price),
                                                       command.price_basis_points);
            if (!expenses || !quote) return {BusinessError::Invalid};
            next.quoted_price = quote->minor_units() / 10000;
            next.expenses = *expenses;
            next.inputs = profile->input_units;
            if (received_locally) {
                next.prepaid_inputs = 0;
            } else {
                next_offered -= profile->input_units;
                debit = current.wallet;
                credit = state_.supplier_wallet;
                charge = profile->input_price;
                reason = "Business supply receipt";
            }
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
            if (current.activity == BusinessActivity::Retail) {
                // Shelf stock is the received merchandise. Stocking transfers the
                // same units to the sales floor without creating new goods.
                next.outputs = profile->output_units;
            }
            next.ready_at = *ready;
            next.next_action = BusinessAction::Finish;
            break;
        }
        case BusinessAction::Finish:
            if (now < current.ready_at) return {BusinessError::Busy, current.revision};
            if (current.activity == BusinessActivity::Retail) {
                if (current.outputs != profile->output_units) return {BusinessError::Invalid};
            } else {
                if (current.outputs != 0) return {BusinessError::Invalid};
                next.outputs = profile->output_units;
            }
            if (current.activity == BusinessActivity::Laundry) {
                const auto dry_at = now.checked_advance(8);
                if (!dry_at) return {BusinessError::Invalid};
                next.ready_at = *dry_at;
            }
            next.next_action = BusinessAction::Settle;
            break;
        case BusinessAction::Settle: {
            if (now < current.ready_at) return {BusinessError::Busy, current.revision};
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

    ++next.revision;
    const BusinessResult result{BusinessError::None, next.revision};
    const auto receipt = state_.receipts.emplace(command.id, BusinessReceipt{command, result}).first;
    if (reason) {
        const auto payment = bank_.transfer(command.id, command.actor, debit, credit, charge, reason, now);
        if (payment.error != BankError::None || payment.tx_id.is_nil()) {
            state_.receipts.erase(receipt);
            return {BusinessError::PaymentRejected};
        }
    }
    current = next;
    offered = next_offered;
    return result;
}

} // namespace county::sim
