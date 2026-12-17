#pragma once

#include "CountySimCore/Bank.h"

namespace county::sim {

enum class DealerError {
    None, Unauthorized, InvalidInput, InvalidVehicle, Unavailable, StaleRevision,
    InvalidQuote, CommandConflict, PaymentFailed
};

enum class DealerStockStatus { Ordered, Delivered, Listed, Sold };
enum class OfferDecision { Rejected, Counteroffer, Accepted, WalkedAway };

struct DealerVehicle {
    EntityId id;
    DefinitionId model;
    EntityId owner;
    Money acquisition_cost;
    Money asking_price;
    std::int64_t odometer_meters;
    std::uint8_t condition_percent;
    DealerStockStatus status = DealerStockStatus::Ordered;
    Revision revision = 1;
};

struct DealerOrder {
    EntityId command_id;
    EntityId actor;
    EntityId vehicle_id;
    DefinitionId model;
    EntityId supplier_wallet;
    Money acquisition_cost;
    Money asking_price;
    std::int64_t odometer_meters = 0;
    std::uint8_t condition_percent = 100;
    bool operator==(const DealerOrder&) const = default;
};

struct DealerCustomer {
    EntityId owner;
    EntityId wallet;
    Money budget;
    Money market_value;
    std::uint8_t price_sensitivity = 50;
    std::uint8_t preference_match = 100;
    std::uint8_t patience = 3;
};

struct DealerOffer {
    OfferDecision decision = OfferDecision::Rejected;
    Money price;
};

struct DealerQuote {
    EntityId id;
    EntityId vehicle_id;
    Revision vehicle_revision;
    EntityId buyer;
    EntityId buyer_wallet;
    Money price;
    SimTime expires_at;
};

struct DealerSale {
    EntityId command_id;
    EntityId actor;
    EntityId quote_id;
    bool operator==(const DealerSale&) const = default;
};

struct DealerSaleRecord {
    DealerSale command;
    DealerQuote quote;
    Money gross_profit;
    SimTime posted_at;
    std::int64_t ledger_sequence;
};

// Single-writer inventory and title owner. The authority adapter supplies the
// authenticated actor, server time, catalog data and funded customer profile.
class COUNTYSIMCORE_API Dealership {
public:
    Dealership(Bank& bank, EntityId operator_id, EntityId title_owner, EntityId wallet)
        : bank_(bank), operator_id_(operator_id), title_owner_(title_owner), wallet_(wallet) {}

    [[nodiscard]] DealerError order(const DealerOrder& order, SimTime now);
    [[nodiscard]] DealerError receive(EntityId actor, EntityId vehicle, Revision expected);
    [[nodiscard]] DealerError list(EntityId actor, EntityId vehicle, Revision expected, Money asking);
    [[nodiscard]] DealerOffer negotiate(
        EntityId actor, EntityId vehicle, const DealerCustomer& customer, Money offer, std::uint8_t round) const;
    [[nodiscard]] DealerError accept_offer(
        EntityId actor, EntityId quote_id, EntityId vehicle, Revision expected,
        const DealerCustomer& customer, Money offer, std::uint8_t round, SimTime now);
    [[nodiscard]] DealerError sell(const DealerSale& sale, SimTime now);

    [[nodiscard]] const DealerVehicle* vehicle(EntityId id) const;
    [[nodiscard]] const DealerSaleRecord* sale_record(EntityId command_id) const;

private:
    [[nodiscard]] bool authorized(EntityId actor) const;
    [[nodiscard]] DealerError revise(
        EntityId actor, EntityId vehicle, Revision expected, DealerStockStatus next, Money asking);

    Bank& bank_;
    EntityId operator_id_;
    EntityId title_owner_;
    EntityId wallet_;
    std::map<EntityId, DealerVehicle> inventory_;
    std::map<EntityId, DealerOrder> orders_;
    std::map<EntityId, DealerQuote> quotes_;
    std::map<EntityId, DealerSaleRecord> sales_;
};

} // namespace county::sim
