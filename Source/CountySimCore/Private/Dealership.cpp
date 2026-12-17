#include "CountySimCore/Dealership.h"

#include <algorithm>
#include <limits>

namespace county::sim {

bool Dealership::authorized(EntityId actor) const {
    const auto account = bank_.wallet(wallet_);
    return !actor.is_nil() && actor == operator_id_ && account && account->owner_id == title_owner_;
}

const DealerVehicle* Dealership::vehicle(EntityId id) const {
    const auto found = inventory_.find(id);
    return found == inventory_.end() ? nullptr : &found->second;
}

const DealerSaleRecord* Dealership::sale_record(EntityId command_id) const {
    const auto found = sales_.find(command_id);
    return found == sales_.end() ? nullptr : &found->second;
}

DealerError Dealership::order(const DealerOrder& order, SimTime now) {
    if (!authorized(order.actor)) return DealerError::Unauthorized;
    if (const auto previous = orders_.find(order.command_id); previous != orders_.end()) {
        return previous->second == order ? DealerError::None : DealerError::CommandConflict;
    }
    if (sales_.contains(order.command_id)) return DealerError::CommandConflict;
    if (order.command_id.is_nil() || order.vehicle_id.is_nil() || order.acquisition_cost.minor_units() <= 0 ||
        order.asking_price.minor_units() <= 0 || order.condition_percent > 100 || order.odometer_meters < 0) {
        return DealerError::InvalidInput;
    }
    if (inventory_.contains(order.vehicle_id)) return DealerError::Unavailable;

    // Construct records before posting the ledger entry. Roll them back if the bank rejects payment.
    const auto stock = inventory_.emplace(order.vehicle_id, DealerVehicle{
        order.vehicle_id, order.model, title_owner_, order.acquisition_cost, order.asking_price,
        order.odometer_meters, order.condition_percent}).first;
    const auto receipt = orders_.emplace(order.command_id, order).first;
    const auto payment = bank_.transfer(order.command_id, order.actor, wallet_, order.supplier_wallet,
        order.acquisition_cost.minor_units(), "Dealership stock purchase", now);
    if (payment.error != BankError::None || payment.tx_id.is_nil()) {
        inventory_.erase(stock);
        orders_.erase(receipt);
        return (payment.error == BankError::IdempotencyConflict || payment.error == BankError::None)
            ? DealerError::CommandConflict : DealerError::PaymentFailed;
    }
    return DealerError::None;
}

DealerError Dealership::revise(
    EntityId actor, EntityId id, Revision expected, DealerStockStatus next, Money asking) {
    if (!authorized(actor)) return DealerError::Unauthorized;
    const auto found = inventory_.find(id);
    if (found == inventory_.end()) return DealerError::InvalidVehicle;
    auto& stock = found->second;
    if (stock.revision != expected) return DealerError::StaleRevision;
    if (stock.revision == std::numeric_limits<Revision>::max()) return DealerError::Unavailable;
    if (next == DealerStockStatus::Delivered) {
        if (stock.status != DealerStockStatus::Ordered) return DealerError::Unavailable;
    } else {
        if (stock.status != DealerStockStatus::Delivered && stock.status != DealerStockStatus::Listed) {
            return DealerError::Unavailable;
        }
        if (asking.minor_units() <= 0) return DealerError::InvalidInput;
        stock.asking_price = asking;
    }
    stock.status = next;
    ++stock.revision;
    return DealerError::None;
}

DealerError Dealership::receive(EntityId actor, EntityId vehicle, Revision expected) {
    return revise(actor, vehicle, expected, DealerStockStatus::Delivered, {});
}

DealerError Dealership::list(EntityId actor, EntityId vehicle, Revision expected, Money asking) {
    return revise(actor, vehicle, expected, DealerStockStatus::Listed, asking);
}

DealerOffer Dealership::negotiate(
    EntityId actor, EntityId id, const DealerCustomer& customer, Money offer, std::uint8_t round) const {
    const auto* stock = vehicle(id);
    const auto buyer_wallet = bank_.wallet(customer.wallet);
    if (!authorized(actor) || !stock || stock->status != DealerStockStatus::Listed ||
        customer.owner.is_nil() || customer.owner == title_owner_ || !buyer_wallet ||
        buyer_wallet->owner_id != customer.owner || customer.budget.minor_units() <= 0 ||
        customer.market_value.minor_units() <= 0 || customer.preference_match > 100 ||
        customer.price_sensitivity > 100 || offer.minor_units() <= 0) {
        return {};
    }
    if (round >= customer.patience || customer.preference_match == 0) return {OfferDecision::WalkedAway, {}};

    // Multiply in basis points using Money so unusual catalog prices cannot overflow.
    const auto value_factor = static_cast<std::uint16_t>(
        2500 + 30 * stock->condition_percent + 30 * customer.preference_match + 15 * (100 - customer.price_sensitivity));
    const auto valuation = Money::tax_half_up(customer.market_value, value_factor);
    if (!valuation) return {};
    const auto limit = std::min({customer.budget, *valuation, Money::from_minor_units(buyer_wallet->balance_minor_units)});
    if (limit.minor_units() <= 0) return {OfferDecision::WalkedAway, {}};
    if (offer <= limit) return {OfferDecision::Accepted, offer};
    return {OfferDecision::Counteroffer, limit};
}

DealerError Dealership::accept_offer(
    EntityId actor, EntityId quote_id, EntityId id, Revision expected, const DealerCustomer& customer,
    Money offer, std::uint8_t round, SimTime now) {
    if (!authorized(actor)) return DealerError::Unauthorized;
    if (quote_id.is_nil()) return DealerError::InvalidInput;
    const auto* stock = vehicle(id);
    if (!stock) return DealerError::InvalidVehicle;
    if (stock->revision != expected) return DealerError::StaleRevision;
    const auto expires_at = now.checked_advance(120);
    if (!expires_at || negotiate(actor, id, customer, offer, round).decision != OfferDecision::Accepted) {
        return DealerError::InvalidQuote;
    }
    const auto [quote, inserted] = quotes_.emplace(quote_id,
        DealerQuote{quote_id, id, expected, customer.owner, customer.wallet, offer, *expires_at});
    if (inserted) return DealerError::None;
    const auto& previous = quote->second;
    if (previous.vehicle_id != id || previous.vehicle_revision != expected || previous.buyer != customer.owner ||
        previous.buyer_wallet != customer.wallet || previous.price != offer) return DealerError::CommandConflict;
    return now < previous.expires_at ? DealerError::None : DealerError::InvalidQuote;
}

DealerError Dealership::sell(const DealerSale& sale, SimTime now) {
    if (!authorized(sale.actor)) return DealerError::Unauthorized;
    if (const auto* previous = sale_record(sale.command_id)) {
        return previous->command == sale ? DealerError::None : DealerError::CommandConflict;
    }
    if (orders_.contains(sale.command_id)) return DealerError::CommandConflict;
    if (sale.command_id.is_nil()) return DealerError::InvalidInput;
    const auto accepted = quotes_.find(sale.quote_id);
    if (accepted == quotes_.end() || now >= accepted->second.expires_at) return DealerError::InvalidQuote;
    const auto& quote = accepted->second;
    auto& stock = inventory_.at(quote.vehicle_id);
    if (stock.status != DealerStockStatus::Listed || stock.revision != quote.vehicle_revision ||
        stock.revision == std::numeric_limits<Revision>::max()) {
        return DealerError::StaleRevision;
    }
    const auto profit = Money::checked_subtract(quote.price, stock.acquisition_cost);
    if (!profit) return DealerError::InvalidInput;
    auto receipt = sales_.emplace(sale.command_id, DealerSaleRecord{sale, quote, *profit, now, 0}).first;
    const auto payment = bank_.transfer(sale.command_id, sale.actor, quote.buyer_wallet, wallet_,
        quote.price.minor_units(), "Dealership title sale", now);
    if (payment.error != BankError::None || payment.tx_id.is_nil()) {
        sales_.erase(receipt);
        return (payment.error == BankError::IdempotencyConflict || payment.error == BankError::None)
            ? DealerError::CommandConflict : DealerError::PaymentFailed;
    }
    receipt->second.ledger_sequence = payment.committed_sequence;
    stock.owner = quote.buyer;
    stock.status = DealerStockStatus::Sold;
    ++stock.revision;
    return DealerError::None;
}

} // namespace county::sim
