#pragma once

#include "CountySimCore/Bank.h"

#include <array>

namespace county::sim {

enum class BusinessActivity : std::uint8_t { Retail, Restaurant, Factory, Farm, Laundry, Arcade, Count };
enum class BusinessAction : std::uint8_t { Receive, Start, Finish, Settle };
enum class CompanyRole : std::uint8_t { None, Employee, Manager, Owner };
enum class BusinessError : std::uint8_t {
    None, Invalid, Denied, Stale, WrongAction, Busy, StockExhausted, PaymentRejected, Conflict
};

struct BusinessProfile {
    std::string_view input_id;
    std::string_view input;
    std::string_view output;
    std::int64_t input_units;
    std::int64_t output_units;
    std::int64_t input_price;
    std::int64_t sale_price;
    std::int64_t duration_seconds;
};

[[nodiscard]] COUNTYSIMCORE_API const BusinessProfile* business_profile(BusinessActivity activity);

struct BusinessSite {
    EntityId owner;
    EntityId wallet;
    BusinessActivity activity;
    Revision revision = 1;
    BusinessAction next_action = BusinessAction::Receive;
    std::int64_t inputs = 0;
    std::int64_t prepaid_inputs = 0;
    std::int64_t outputs = 0;
    std::int64_t quoted_price = 0;
    std::int64_t cycles = 0;
    std::int64_t expenses = 0;
    std::int64_t revenue = 0;
    SimTime ready_at;
};

struct BusinessCommand {
    EntityId id;
    EntityId actor;
    EntityId site;
    Revision expected_revision;
    BusinessAction action;
    // Price is frozen at receipt. The authority adapter supplies checked site pricing.
    std::int64_t price_basis_points = 10000;

    bool operator==(const BusinessCommand&) const = default;
};

struct BusinessResult {
    BusinessError error = BusinessError::None;
    Revision revision = 0;
};

struct BusinessReceipt {
    BusinessCommand command;
    BusinessResult result;
};

struct BusinessEmployment {
    EntityId employer;
    EntityId pay_from;
    EntityId wallet;
    EntityId site;
    CompanyRole role = CompanyRole::Employee;
    bool active = true;
};

struct StationLease {
    EntityId station_id;
    EntityId site_id;
    EntityId holder_id;
    std::uint64_t epoch = 1;
    SimTime expires_at;
};

struct BusinessSnapshot {
    EntityId supplier_wallet;
    EntityId buyer_wallet;
    std::array<std::int64_t, static_cast<std::size_t>(BusinessActivity::Count)> supplier_stock{};
    std::map<EntityId, BusinessSite> sites;
    std::map<EntityId, BusinessReceipt> receipts;
    std::map<EntityId, BusinessEmployment> roster;
    std::map<EntityId, StationLease> station_leases;
};

// The authority is a single writer. It supplies the authenticated actor and authoritative time.
// Each accepted action changes one working order and at most one balanced ledger transfer.
class COUNTYSIMCORE_API BusinessOperations {
public:
    BusinessOperations(Bank& bank, BusinessSnapshot initial);

    [[nodiscard]] const BusinessSite* site(EntityId id) const;
    [[nodiscard]] bool register_site(EntityId id, EntityId owner, EntityId wallet, BusinessActivity activity);
    [[nodiscard]] bool change_activity(EntityId id, EntityId owner, BusinessActivity activity);
    [[nodiscard]] BusinessResult execute(const BusinessCommand& command, SimTime now);
    [[nodiscard]] bool supply_inputs(EntityId command, EntityId seller, EntityId seller_wallet,
                                     EntityId buyer_site, std::string_view item_id, std::int64_t units, SimTime now);
    [[nodiscard]] bool hire(EntityId worker, EntityId employer, EntityId pay_from, EntityId site,
                            CompanyRole role = CompanyRole::Employee);
    [[nodiscard]] bool set_worker_role(EntityId worker, EntityId employer, CompanyRole role);
    [[nodiscard]] CompanyRole actor_role_for_site(EntityId actor, EntityId site_id) const;
    [[nodiscard]] TransferResult owner_withdraw(EntityId command, EntityId actor, EntityId site_id,
                                                EntityId destination_wallet, std::int64_t amount, SimTime now);
    [[nodiscard]] bool claim_station(EntityId station_id, EntityId site_id, EntityId actor,
                                     SimTime now, std::int64_t lease_seconds);
    [[nodiscard]] bool release_station(EntityId station_id, EntityId actor);
    [[nodiscard]] const StationLease* station_lease(EntityId station_id) const;
    [[nodiscard]] bool terminate(EntityId worker, EntityId employer);
    [[nodiscard]] TransferResult pay_worker(EntityId command, EntityId employer, EntityId worker,
                                            std::int64_t amount, SimTime now);
    [[nodiscard]] const BusinessSnapshot& snapshot() const noexcept { return state_; }

private:
    Bank& bank_;
    BusinessSnapshot state_;
};

} // namespace county::sim
