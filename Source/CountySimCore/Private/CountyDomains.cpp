#include "CountySimCore/CountyDomains.h"

#include <algorithm>
#include <limits>

namespace county::sim {

namespace {
std::optional<std::int64_t> checked_add_i64(std::int64_t a, std::int64_t b) {
    const auto res = Money::checked_add(Money::from_minor_units(a), Money::from_minor_units(b));
    return res ? std::optional<std::int64_t>(res->minor_units()) : std::nullopt;
}
} // namespace

CountyDomains::CountyDomains(Bank& bank, CountyDomainsSnapshot initial)
    : bank_(bank), state_(std::move(initial)) {}

// ---------------------------------------------------------------------------
// BUS-04: Gas Station
// ---------------------------------------------------------------------------
DomainError CountyDomains::register_fuel_station(EntityId station_id, EntityId owner, EntityId wallet,
                                                 EntityId escrow_wallet, std::int64_t capacity_ml,
                                                 std::int64_t reserve_ml, std::int64_t price_per_liter_cents) {
    if (station_id.is_nil() || owner.is_nil() || capacity_ml <= 0 || reserve_ml < 0 ||
        reserve_ml >= capacity_ml || price_per_liter_cents <= 0) {
        return DomainError::InvalidInput;
    }
    const auto w = bank_.wallet(wallet);
    const auto ew = bank_.wallet(escrow_wallet);
    if (!w || !ew || w->owner_id != owner) return DomainError::Unauthorized;
    if (state_.fuel_stations.count(station_id) != 0) return DomainError::Conflict;

    FuelStationState s;
    s.station_id = station_id;
    s.owner = owner;
    s.wallet = wallet;
    s.escrow_wallet = escrow_wallet;
    s.capacity_ml = capacity_ml;
    s.reserve_ml = reserve_ml;
    s.price_per_liter_cents = price_per_liter_cents;
    state_.fuel_stations.emplace(station_id, s);
    return DomainError::None;
}

DomainError CountyDomains::deliver_fuel(EntityId cmd, EntityId actor, EntityId station_id, EntityId supplier_wallet,
                                        std::int64_t liters, std::int64_t wholesale_cents, SimTime now) {
    auto found = state_.fuel_stations.find(station_id);
    if (found == state_.fuel_stations.end()) return DomainError::NotFound;
    auto& st = found->second;
    if (st.owner != actor) return DomainError::Unauthorized;
    if (liters <= 0 || wholesale_cents <= 0) return DomainError::InvalidInput;
    const std::int64_t add_ml = liters * 1000;
    const auto next_stock = checked_add_i64(st.stock_ml, add_ml);
    if (!next_stock || *next_stock > st.capacity_ml) return DomainError::CapacityFull;
    const auto next_exp = checked_add_i64(st.expenses_cents, wholesale_cents);
    if (!next_exp) return DomainError::InvalidInput;
    const auto tx = bank_.transfer(cmd, actor, st.wallet, supplier_wallet, wholesale_cents, "Fuel tanker delivery", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;
    st.stock_ml = *next_stock;
    st.expenses_cents = *next_exp;
    ++st.revision;
    return DomainError::None;
}

DomainError CountyDomains::start_pump(EntityId cmd, EntityId pump_id, EntityId station_id, EntityId driver,
                                      EntityId driver_wallet, EntityId vehicle_id, std::int64_t max_liters, SimTime now) {
    if (pump_id.is_nil() || driver.is_nil() || max_liters <= 0) return DomainError::InvalidInput;
    auto found = state_.fuel_stations.find(station_id);
    if (found == state_.fuel_stations.end()) return DomainError::NotFound;
    if (auto existing = state_.pump_sessions.find(pump_id);
        existing != state_.pump_sessions.end() && existing->second.active) {
        return DomainError::Busy;
    }
    auto& st = found->second;
    const std::int64_t req_ml = max_liters * 1000;
    if (st.stock_ml - st.reserve_ml < req_ml) return DomainError::InsufficientStock;
    const auto escrow_cost = Money::checked_multiply(Money::from_minor_units(st.price_per_liter_cents), max_liters);
    if (!escrow_cost || escrow_cost->minor_units() <= 0) return DomainError::InvalidInput;

    const auto tx = bank_.transfer(cmd, driver, driver_wallet, st.escrow_wallet,
                                   escrow_cost->minor_units(), "Fuel pump preauthorization", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;

    st.stock_ml -= req_ml;
    ++st.revision;

    FuelPumpSession sess;
    sess.pump_id = pump_id;
    sess.station_id = station_id;
    sess.driver = driver;
    sess.driver_wallet = driver_wallet;
    sess.vehicle_id = vehicle_id;
    sess.reserved_ml = req_ml;
    sess.dispensed_ml = 0;
    sess.escrowed_cents = escrow_cost->minor_units();
    sess.price_per_liter_cents = st.price_per_liter_cents;
    sess.active = true;
    state_.pump_sessions[pump_id] = sess;
    return DomainError::None;
}

std::int64_t CountyDomains::dispense_pump(EntityId pump_id, std::int64_t requested_ml) {
    if (requested_ml <= 0) return 0;
    auto found = state_.pump_sessions.find(pump_id);
    if (found == state_.pump_sessions.end() || !found->second.active) return 0;
    auto& sess = found->second;
    const std::int64_t remaining = std::max<std::int64_t>(0, sess.reserved_ml - sess.dispensed_ml);
    const std::int64_t delta = std::min(remaining, requested_ml);
    sess.dispensed_ml += delta;
    return delta;
}

DomainError CountyDomains::settle_pump(EntityId cmd, EntityId actor, EntityId pump_id, SimTime now) {
    auto found_sess = state_.pump_sessions.find(pump_id);
    if (found_sess == state_.pump_sessions.end() || !found_sess->second.active) return DomainError::NotFound;
    auto& sess = found_sess->second;
    auto found_st = state_.fuel_stations.find(sess.station_id);
    if (found_st == state_.fuel_stations.end()) return DomainError::NotFound;
    auto& st = found_st->second;
    if (actor != sess.driver && actor != st.owner) return DomainError::Unauthorized;

    // Integer half-up billing for actual dispensed ml
    const std::int64_t charged_cents = (sess.dispensed_ml * sess.price_per_liter_cents + 500) / 1000;
    const std::int64_t clamped_charge = std::min(sess.escrowed_cents, std::max<std::int64_t>(0, charged_cents));
    const std::int64_t refund_cents = sess.escrowed_cents - clamped_charge;
    const std::int64_t unused_ml = sess.reserved_ml - sess.dispensed_ml;

    if (clamped_charge > 0) {
        const auto pay_cmd = EntityId(cmd.bytes());
        const auto tx = bank_.transfer(pay_cmd, actor, st.escrow_wallet, st.wallet, clamped_charge,
                                       "Fuel pump settlement", now);
        if (tx.error != BankError::None) return DomainError::PaymentFailed;
        st.revenue_cents += clamped_charge;
    }
    if (refund_cents > 0) {
        EntityId::Bytes refund_bytes = cmd.bytes();
        refund_bytes[0] ^= 0x5A;
        const auto tx_ref = bank_.transfer(EntityId(refund_bytes), actor, st.escrow_wallet, sess.driver_wallet,
                                           refund_cents, "Fuel pump unused escrow refund", now);
        if (tx_ref.error != BankError::None) return DomainError::PaymentFailed;
    }
    st.stock_ml = std::min(st.capacity_ml, st.stock_ml + unused_ml);
    ++st.revision;
    sess.active = false;
    return DomainError::None;
}

const FuelStationState* CountyDomains::fuel_station(EntityId id) const {
    const auto it = state_.fuel_stations.find(id);
    return it == state_.fuel_stations.end() ? nullptr : &it->second;
}

const FuelPumpSession* CountyDomains::pump_session(EntityId id) const {
    const auto it = state_.pump_sessions.find(id);
    return it == state_.pump_sessions.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-20 / BUS-01: Repair Shop & Warranty Service Bays
// ---------------------------------------------------------------------------
DomainError CountyDomains::register_repair_shop(EntityId shop_id, EntityId owner, EntityId wallet, EntityId warranty_wallet) {
    if (shop_id.is_nil() || owner.is_nil()) return DomainError::InvalidInput;
    const auto w = bank_.wallet(wallet);
    if (!w || w->owner_id != owner || !bank_.has_wallet(warranty_wallet)) return DomainError::Unauthorized;
    if (state_.repair_shops.count(shop_id) != 0) return DomainError::Conflict;

    RepairShopState s;
    s.shop_id = shop_id;
    s.owner = owner;
    s.wallet = wallet;
    s.warranty_wallet = warranty_wallet;
    state_.repair_shops.emplace(shop_id, s);
    return DomainError::None;
}

DomainError CountyDomains::restock_repair_parts(EntityId cmd, EntityId actor, EntityId shop_id, EntityId supplier_wallet,
                                                std::int64_t qty, std::int64_t cost_cents, SimTime now) {
    auto it = state_.repair_shops.find(shop_id);
    if (it == state_.repair_shops.end()) return DomainError::NotFound;
    if (it->second.owner != actor) return DomainError::Unauthorized;
    if (qty <= 0 || cost_cents <= 0) return DomainError::InvalidInput;
    const auto tx = bank_.transfer(cmd, actor, it->second.wallet, supplier_wallet, cost_cents, "Auto parts stock", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;
    it->second.parts_stock += qty;
    ++it->second.revision;
    return DomainError::None;
}

DomainError CountyDomains::create_repair_order(EntityId order_id, EntityId shop_id, EntityId vehicle_id,
                                               EntityId customer, EntityId customer_wallet, RepairServiceKind kind,
                                               std::int64_t parts_needed, std::int64_t estimated_cents, bool warranty_covered) {
    if (order_id.is_nil() || parts_needed < 0 || estimated_cents <= 0) return DomainError::InvalidInput;
    if (state_.repair_shops.count(shop_id) == 0) return DomainError::NotFound;
    if (state_.repair_orders.count(order_id) != 0) return DomainError::Conflict;

    RepairWorkOrder wo;
    wo.order_id = order_id;
    wo.shop_id = shop_id;
    wo.vehicle_id = vehicle_id;
    wo.customer = customer;
    wo.customer_wallet = customer_wallet;
    wo.kind = kind;
    wo.parts_needed = parts_needed;
    wo.estimated_cents = estimated_cents;
    wo.warranty_covered = warranty_covered;
    wo.diagnosed = true;
    state_.repair_orders.emplace(order_id, wo);
    return DomainError::None;
}

DomainError CountyDomains::approve_and_assign_bay(EntityId actor, EntityId order_id, std::int32_t bay_index) {
    auto oit = state_.repair_orders.find(order_id);
    if (oit == state_.repair_orders.end()) return DomainError::NotFound;
    auto& wo = oit->second;
    auto sit = state_.repair_shops.find(wo.shop_id);
    if (sit == state_.repair_shops.end()) return DomainError::NotFound;
    auto& shop = sit->second;
    if (actor != shop.owner && actor != wo.customer) return DomainError::Unauthorized;
    if (bay_index < 0 || bay_index >= static_cast<std::int32_t>(shop.bays.size())) return DomainError::InvalidInput;
    if (!shop.bays[bay_index].is_nil()) return DomainError::Busy;
    if (shop.parts_stock < wo.parts_needed) return DomainError::InsufficientStock;

    shop.parts_stock -= wo.parts_needed;
    shop.bays[bay_index] = order_id;
    wo.parts_reserved = wo.parts_needed;
    wo.bay_index = bay_index;
    wo.approved = true;
    ++shop.revision;
    return DomainError::None;
}

DomainError CountyDomains::complete_repair_and_invoice(EntityId cmd, EntityId actor, EntityId order_id, SimTime now) {
    auto oit = state_.repair_orders.find(order_id);
    if (oit == state_.repair_orders.end()) return DomainError::NotFound;
    auto& wo = oit->second;
    if (wo.settled) return DomainError::Conflict;
    auto sit = state_.repair_shops.find(wo.shop_id);
    if (sit == state_.repair_shops.end()) return DomainError::NotFound;
    auto& shop = sit->second;
    if (actor != shop.owner) return DomainError::Unauthorized;
    if (!wo.approved || wo.bay_index < 0 || wo.parts_reserved < wo.parts_needed) {
        return DomainError::PreconditionFailed;
    }

    const EntityId payer_wallet = wo.warranty_covered ? shop.warranty_wallet : wo.customer_wallet;
    const EntityId payer_actor = wo.warranty_covered ? shop.owner : wo.customer;
    const auto tx = bank_.transfer(cmd, payer_actor, payer_wallet, shop.wallet, wo.estimated_cents,
                                   wo.warranty_covered ? "Warranty repair settlement" : "Repair invoice", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;

    shop.bays[wo.bay_index] = EntityId{};
    shop.revenue_cents += wo.estimated_cents;
    ++shop.revision;
    wo.repaired = true;
    wo.inspected = true;
    wo.settled = true;
    return DomainError::None;
}

const RepairShopState* CountyDomains::repair_shop(EntityId id) const {
    const auto it = state_.repair_shops.find(id);
    return it == state_.repair_shops.end() ? nullptr : &it->second;
}

const RepairWorkOrder* CountyDomains::repair_order(EntityId id) const {
    const auto it = state_.repair_orders.find(id);
    return it == state_.repair_orders.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-05 & BUS-18: Landlord & Real Estate Brokerage
// ---------------------------------------------------------------------------
DomainError CountyDomains::register_property(EntityId prop_id, EntityId owner, EntityId wallet,
                                             std::int64_t valuation_cents, bool furnished) {
    if (prop_id.is_nil() || owner.is_nil() || valuation_cents <= 0) return DomainError::InvalidInput;
    const auto w = bank_.wallet(wallet);
    if (!w || w->owner_id != owner) return DomainError::Unauthorized;
    if (state_.properties.count(prop_id) != 0) return DomainError::Conflict;

    PropertyRecord p;
    p.property_id = prop_id;
    p.deed_owner = owner;
    p.owner_wallet = wallet;
    p.valuation_cents = valuation_cents;
    p.furnished = furnished;
    state_.properties.emplace(prop_id, p);
    return DomainError::None;
}

DomainError CountyDomains::sign_lease(EntityId cmd, EntityId prop_id, EntityId lease_id, EntityId tenant,
                                      EntityId tenant_wallet, EntityId deposit_escrow_wallet,
                                      std::int64_t rent_cents, std::int64_t deposit_cents, SimTime now) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (p.lease.active) return DomainError::Busy;
    if (rent_cents <= 0 || deposit_cents < 0) return DomainError::InvalidInput;
    if (deposit_cents > 0) {
        const auto tx = bank_.transfer(cmd, tenant, tenant_wallet, deposit_escrow_wallet, deposit_cents,
                                       "Lease security deposit", now);
        if (tx.error != BankError::None) return DomainError::PaymentFailed;
    }
    p.lease = LeaseState{};
    p.lease.lease_id = lease_id;
    p.lease.tenant = tenant;
    p.lease.tenant_wallet = tenant_wallet;
    p.lease.deposit_escrow_wallet = deposit_escrow_wallet;
    p.lease.deposit_cents = deposit_cents;
    p.lease.monthly_rent_cents = rent_cents;
    p.lease.active = true;
    ++p.revision;
    return DomainError::None;
}

DomainError CountyDomains::collect_rent(EntityId cmd, EntityId actor, EntityId prop_id, std::int64_t period_index, SimTime now) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (p.deed_owner != actor) return DomainError::Unauthorized;
    if (!p.lease.active || period_index < 0) return DomainError::PreconditionFailed;
    if (period_index <= p.lease.last_billed_period) return DomainError::Conflict;

    const auto tx = bank_.transfer(cmd, p.lease.tenant, p.lease.tenant_wallet, p.owner_wallet,
                                   p.lease.monthly_rent_cents, "Rental period payment", now);
    if (tx.error != BankError::None) {
        ++p.lease.unpaid_periods;
        return DomainError::PaymentFailed;
    }
    p.lease.last_billed_period = period_index;
    p.lease.unpaid_periods = 0;
    ++p.revision;
    return DomainError::None;
}

DomainError CountyDomains::close_lease(EntityId cmd, EntityId actor, EntityId prop_id, std::int64_t repair_deduction_cents, SimTime now) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (!p.lease.active) return DomainError::PreconditionFailed;
    if (actor != p.deed_owner && actor != p.lease.tenant) return DomainError::Unauthorized;
    if (repair_deduction_cents < 0 || repair_deduction_cents > p.lease.deposit_cents) return DomainError::InvalidInput;

    const std::int64_t refund = p.lease.deposit_cents - repair_deduction_cents;
    if (repair_deduction_cents > 0) {
        const auto tx_rep = bank_.transfer(cmd, actor, p.lease.deposit_escrow_wallet, p.owner_wallet,
                                           repair_deduction_cents, "Lease repair deduction", now);
        if (tx_rep.error != BankError::None) return DomainError::PaymentFailed;
    }
    if (refund > 0) {
        EntityId::Bytes rb = cmd.bytes();
        rb[0] ^= 0x33;
        const auto tx_ref = bank_.transfer(EntityId(rb), actor, p.lease.deposit_escrow_wallet, p.lease.tenant_wallet,
                                           refund, "Lease deposit return", now);
        if (tx_ref.error != BankError::None) return DomainError::PaymentFailed;
    }
    p.lease.active = false;
    ++p.revision;
    return DomainError::None;
}

DomainError CountyDomains::list_property_for_sale(EntityId actor, EntityId prop_id, Revision expected_rev,
                                                  EntityId broker, EntityId broker_wallet,
                                                  std::int64_t asking_cents, std::int32_t commission_bps) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (p.deed_owner != actor) return DomainError::Unauthorized;
    if (p.revision != expected_rev) return DomainError::StaleRevision;
    if (asking_cents <= 0 || commission_bps < 0 || commission_bps > 2500 || !bank_.has_wallet(broker_wallet)) {
        return DomainError::InvalidInput;
    }
    p.listed_for_sale = true;
    p.asking_price_cents = asking_cents;
    p.broker = broker;
    p.broker_wallet = broker_wallet;
    p.commission_bps = commission_bps;
    ++p.revision;
    return DomainError::None;
}

DomainError CountyDomains::submit_property_escrow(EntityId cmd, EntityId prop_id, EntityId buyer,
                                                  EntityId buyer_wallet, EntityId escrow_wallet,
                                                  std::int64_t offer_cents, SimTime now) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (!p.listed_for_sale || buyer == p.deed_owner) return DomainError::PreconditionFailed;
    if (!p.escrow_buyer.is_nil()) return DomainError::Busy;
    if (offer_cents < p.asking_price_cents) return DomainError::PaymentFailed;
    const auto tx = bank_.transfer(cmd, buyer, buyer_wallet, escrow_wallet, offer_cents, "Real estate purchase escrow", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;
    p.escrow_buyer = buyer;
    p.escrow_buyer_wallet = buyer_wallet;
    p.escrow_wallet = escrow_wallet;
    p.escrow_cents = offer_cents;
    ++p.revision;
    return DomainError::None;
}

DomainError CountyDomains::close_property_sale(EntityId cmd, EntityId actor, EntityId prop_id, Revision expected_rev, SimTime now) {
    auto it = state_.properties.find(prop_id);
    if (it == state_.properties.end()) return DomainError::NotFound;
    auto& p = it->second;
    if (p.revision != expected_rev) return DomainError::StaleRevision;
    if (!p.listed_for_sale || p.escrow_buyer.is_nil() || p.escrow_cents <= 0) return DomainError::PreconditionFailed;
    if (actor != p.deed_owner && actor != p.broker) return DomainError::Unauthorized;

    const std::int64_t commission = (p.escrow_cents * p.commission_bps + 5000) / 10000;
    const std::int64_t seller_proceeds = p.escrow_cents - commission;

    if (commission > 0) {
        const auto tx_comm = bank_.transfer(cmd, actor, p.escrow_wallet, p.broker_wallet, commission,
                                            "Real estate broker commission", now);
        if (tx_comm.error != BankError::None) return DomainError::PaymentFailed;
    }
    if (seller_proceeds > 0) {
        EntityId::Bytes sb = cmd.bytes();
        sb[0] ^= 0x77;
        const auto tx_sell = bank_.transfer(EntityId(sb), actor, p.escrow_wallet, p.owner_wallet, seller_proceeds,
                                            "Property deed closing proceeds", now);
        if (tx_sell.error != BankError::None) return DomainError::PaymentFailed;
    }

    // Active lease is preserved across deed transfer (BUS-05 / BUS-18)
    p.deed_owner = p.escrow_buyer;
    p.owner_wallet = p.escrow_buyer_wallet;
    p.listed_for_sale = false;
    p.asking_price_cents = 0;
    p.escrow_buyer = EntityId{};
    p.escrow_buyer_wallet = EntityId{};
    p.escrow_wallet = EntityId{};
    p.escrow_cents = 0;
    ++p.revision;
    return DomainError::None;
}

const PropertyRecord* CountyDomains::property(EntityId id) const {
    const auto it = state_.properties.find(id);
    return it == state_.properties.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-06: Contractor / Builder
// ---------------------------------------------------------------------------
DomainError CountyDomains::accept_contractor_bid(EntityId cmd, EntityId contract_id, EntityId contractor,
                                                 EntityId contractor_wallet, EntityId client, EntityId client_wallet,
                                                 EntityId escrow_wallet, EntityId parcel_id, std::string plan_id,
                                                 std::int64_t required_materials, std::int32_t milestones,
                                                 std::int64_t milestone_payout_cents, SimTime now) {
    if (contract_id.is_nil() || milestones <= 0 || milestone_payout_cents <= 0 || required_materials <= 0) {
        return DomainError::InvalidInput;
    }
    if (state_.contracts.count(contract_id) != 0) return DomainError::Conflict;
    const auto total = Money::checked_multiply(Money::from_minor_units(milestone_payout_cents), milestones);
    if (!total) return DomainError::InvalidInput;
    const auto tx = bank_.transfer(cmd, client, client_wallet, escrow_wallet, total->minor_units(),
                                   "Contractor milestone escrow", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;

    ConstructionContract c;
    c.contract_id = contract_id;
    c.contractor = contractor;
    c.contractor_wallet = contractor_wallet;
    c.client = client;
    c.client_wallet = client_wallet;
    c.escrow_wallet = escrow_wallet;
    c.parcel_id = parcel_id;
    c.plan_id = std::move(plan_id);
    c.required_material_units = required_materials;
    c.total_milestones = milestones;
    c.milestone_payout_cents = milestone_payout_cents;
    c.accepted = true;
    state_.contracts.emplace(contract_id, std::move(c));
    return DomainError::None;
}

DomainError CountyDomains::deliver_contract_materials(EntityId actor, EntityId contract_id, std::int64_t units) {
    auto it = state_.contracts.find(contract_id);
    if (it == state_.contracts.end()) return DomainError::NotFound;
    if (it->second.contractor != actor) return DomainError::Unauthorized;
    if (units <= 0) return DomainError::InvalidInput;
    it->second.delivered_material_units += units;
    return DomainError::None;
}

DomainError CountyDomains::advance_contract_phase(EntityId actor, EntityId contract_id) {
    auto it = state_.contracts.find(contract_id);
    if (it == state_.contracts.end()) return DomainError::NotFound;
    auto& c = it->second;
    if (c.contractor != actor) return DomainError::Unauthorized;
    if (c.delivered_material_units < c.required_material_units) return DomainError::InsufficientStock;
    if (c.completed_milestones >= c.total_milestones) return DomainError::Conflict;
    ++c.completed_milestones;
    c.inspection_passed = false;
    return DomainError::None;
}

DomainError CountyDomains::inspect_contract_work(EntityId inspector, EntityId contract_id, bool passed, std::int32_t defects) {
    auto it = state_.contracts.find(contract_id);
    if (it == state_.contracts.end()) return DomainError::NotFound;
    auto& c = it->second;
    if (inspector == c.contractor) return DomainError::Unauthorized;
    c.defects = passed ? 0 : std::max<std::int32_t>(1, defects);
    c.inspection_passed = passed && c.defects == 0;
    return DomainError::None;
}

DomainError CountyDomains::settle_contract_milestone(EntityId cmd, EntityId actor, EntityId contract_id, SimTime now) {
    auto it = state_.contracts.find(contract_id);
    if (it == state_.contracts.end()) return DomainError::NotFound;
    auto& c = it->second;
    if (actor != c.contractor && actor != c.client) return DomainError::Unauthorized;
    if (c.settled_milestones >= c.completed_milestones) return DomainError::PreconditionFailed;
    if (!c.inspection_passed || c.defects > 0) return DomainError::PreconditionFailed;

    const auto tx = bank_.transfer(cmd, actor, c.escrow_wallet, c.contractor_wallet, c.milestone_payout_cents,
                                   "Contractor milestone settlement", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;
    ++c.settled_milestones;
    return DomainError::None;
}

const ConstructionContract* CountyDomains::contract(EntityId id) const {
    const auto it = state_.contracts.find(id);
    return it == state_.contracts.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-19: Doctor's Office
// ---------------------------------------------------------------------------
DomainError CountyDomains::register_clinic(EntityId clinic_id, EntityId owner, EntityId wallet,
                                           EntityId public_coverage_wallet, std::int64_t supply_kits) {
    if (clinic_id.is_nil() || owner.is_nil() || supply_kits < 0) return DomainError::InvalidInput;
    const auto w = bank_.wallet(wallet);
    if (!w || w->owner_id != owner || !bank_.has_wallet(public_coverage_wallet)) return DomainError::Unauthorized;
    if (state_.clinics.count(clinic_id) != 0) return DomainError::Conflict;

    ClinicState c;
    c.clinic_id = clinic_id;
    c.owner = owner;
    c.wallet = wallet;
    c.public_coverage_wallet = public_coverage_wallet;
    c.supply_kits = supply_kits;
    state_.clinics.emplace(clinic_id, c);
    return DomainError::None;
}

DomainError CountyDomains::check_in_patient(EntityId appt_id, EntityId clinic_id, EntityId patient,
                                          EntityId patient_wallet, std::int32_t room_index,
                                          std::int32_t current_health, std::int64_t fee_cents,
                                          bool consent, bool use_public_coverage) {
    if (appt_id.is_nil() || fee_cents <= 0) return DomainError::InvalidInput;
    auto cit = state_.clinics.find(clinic_id);
    if (cit == state_.clinics.end()) return DomainError::NotFound;
    if (state_.appointments.count(appt_id) != 0) return DomainError::Conflict;
    if (room_index < 0 || room_index >= static_cast<std::int32_t>(cit->second.rooms.size())) return DomainError::InvalidInput;
    if (!cit->second.rooms[room_index].is_nil()) return DomainError::Busy;

    cit->second.rooms[room_index] = appt_id;
    ClinicAppointment a;
    a.appt_id = appt_id;
    a.clinic_id = clinic_id;
    a.patient = patient;
    a.patient_wallet = patient_wallet;
    a.room_index = room_index;
    a.patient_health_before = std::clamp(current_health, 0, 100);
    a.patient_health_after = a.patient_health_before;
    a.fee_cents = fee_cents;
    a.consent_granted = consent;
    a.use_public_coverage = use_public_coverage;
    state_.appointments.emplace(appt_id, a);
    return DomainError::None;
}

DomainError CountyDomains::complete_and_bill_visit(EntityId cmd, EntityId clinician, EntityId appt_id, SimTime now) {
    auto ait = state_.appointments.find(appt_id);
    if (ait == state_.appointments.end()) return DomainError::NotFound;
    auto& a = ait->second;
    if (a.completed || a.billed) return DomainError::Conflict;
    auto cit = state_.clinics.find(a.clinic_id);
    if (cit == state_.clinics.end()) return DomainError::NotFound;
    auto& clinic = cit->second;
    if (clinician != clinic.owner) return DomainError::Unauthorized;
    if (!a.consent_granted) return DomainError::PreconditionFailed;
    if (clinic.supply_kits <= 0) return DomainError::InsufficientStock;

    const EntityId payer = a.use_public_coverage ? clinic.public_coverage_wallet : a.patient_wallet;
    const EntityId payer_actor = a.use_public_coverage ? clinic.owner : a.patient;
    const auto tx = bank_.transfer(cmd, payer_actor, payer, clinic.wallet, a.fee_cents, "Clinic visit settlement", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;

    --clinic.supply_kits;
    clinic.revenue_cents += a.fee_cents;
    if (a.room_index >= 0 && a.room_index < static_cast<std::int32_t>(clinic.rooms.size())) {
        clinic.rooms[a.room_index] = EntityId{};
    }
    a.patient_health_after = std::min(100, a.patient_health_before + 30);
    a.completed = true;
    a.billed = true;
    return DomainError::None;
}

const ClinicState* CountyDomains::clinic(EntityId id) const {
    const auto it = state_.clinics.find(id);
    return it == state_.clinics.end() ? nullptr : &it->second;
}

const ClinicAppointment* CountyDomains::appointment(EntityId id) const {
    const auto it = state_.appointments.find(id);
    return it == state_.appointments.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-20: Warehousing & Freight
// ---------------------------------------------------------------------------
DomainError CountyDomains::register_warehouse(EntityId wh_id, EntityId owner, EntityId wallet, std::int64_t capacity) {
    if (wh_id.is_nil() || owner.is_nil() || capacity <= 0) return DomainError::InvalidInput;
    const auto w = bank_.wallet(wallet);
    if (!w || w->owner_id != owner) return DomainError::Unauthorized;
    if (state_.warehouses.count(wh_id) != 0) return DomainError::Conflict;
    WarehouseState ws;
    ws.warehouse_id = wh_id;
    ws.owner = owner;
    ws.wallet = wallet;
    ws.capacity_units = capacity;
    state_.warehouses.emplace(wh_id, std::move(ws));
    return DomainError::None;
}

DomainError CountyDomains::warehouse_receive(EntityId actor, EntityId wh_id, const std::string& item_id, std::int64_t qty) {
    auto it = state_.warehouses.find(wh_id);
    if (it == state_.warehouses.end()) return DomainError::NotFound;
    if (it->second.owner != actor) return DomainError::Unauthorized;
    if (item_id.empty() || qty <= 0) return DomainError::InvalidInput;
    std::int64_t current_total = 0;
    for (const auto& [k, v] : it->second.bins) {
        (void)k;
        current_total += v;
    }
    if (current_total + qty > it->second.capacity_units) return DomainError::CapacityFull;
    it->second.bins[item_id] += qty;
    return DomainError::None;
}

DomainError CountyDomains::dispatch_warehouse_manifest(EntityId cmd, EntityId actor, EntityId manifest_id,
                                                       EntityId wh_id, EntityId buyer, EntityId buyer_wallet,
                                                       EntityId dest_site, const std::string& item_id,
                                                       std::int64_t qty, std::int64_t freight_fee_cents, SimTime now) {
    auto it = state_.warehouses.find(wh_id);
    if (it == state_.warehouses.end()) return DomainError::NotFound;
    if (it->second.owner != actor) return DomainError::Unauthorized;
    if (manifest_id.is_nil() || qty <= 0 || freight_fee_cents <= 0) return DomainError::InvalidInput;
    if (state_.manifests.count(manifest_id) != 0) return DomainError::Conflict;
    auto bin_it = it->second.bins.find(item_id);
    if (bin_it == it->second.bins.end() || bin_it->second < qty) return DomainError::InsufficientStock;

    const auto tx = bank_.transfer(cmd, buyer, buyer_wallet, it->second.wallet, freight_fee_cents,
                                   "Warehouse pick & freight dispatch", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;

    bin_it->second -= qty;
    ShipmentManifest m;
    m.manifest_id = manifest_id;
    m.warehouse_id = wh_id;
    m.buyer = buyer;
    m.buyer_wallet = buyer_wallet;
    m.destination_site = dest_site;
    m.item_id = item_id;
    m.qty = qty;
    m.freight_fee_cents = freight_fee_cents;
    m.picked = true;
    m.dispatched = true;
    m.delivered = true;
    state_.manifests.emplace(manifest_id, std::move(m));
    return DomainError::None;
}

const WarehouseState* CountyDomains::warehouse(EntityId id) const {
    const auto it = state_.warehouses.find(id);
    return it == state_.warehouses.end() ? nullptr : &it->second;
}

const ShipmentManifest* CountyDomains::manifest(EntityId id) const {
    const auto it = state_.manifests.find(id);
    return it == state_.manifests.end() ? nullptr : &it->second;
}

// ---------------------------------------------------------------------------
// BUS-09..15 & BUS-20: Policy, Public Service, Scenarios, Bank Loans
// ---------------------------------------------------------------------------
DomainError CountyDomains::run_restricted_production(EntityId site_id, bool is_synthesis_lab,
                                                     bool has_air_scrubber, std::int64_t units) {
    if (site_id.is_nil() || units <= 0) return DomainError::InvalidInput;
    if (is_synthesis_lab) {
        if (!state_.policy.allow_restricted_lab) return DomainError::PolicyBlocked;
        if (!has_air_scrubber) return DomainError::PreconditionFailed;
    } else {
        if (!state_.policy.botanical_licensed) return DomainError::PolicyBlocked;
    }
    state_.restricted_tokens[site_id] += units;
    return DomainError::None;
}

std::int64_t CountyDomains::restricted_token_balance(EntityId site_id) const {
    const auto it = state_.restricted_tokens.find(site_id);
    return it == state_.restricted_tokens.end() ? 0 : it->second;
}

DomainError CountyDomains::open_agency_case(EntityId case_id, PublicAgencyKind agency, EntityId officer,
                                            EntityId subject_firm, std::int32_t tax_period,
                                            std::int64_t discrepancy_cents, bool referred) {
    if (case_id.is_nil() || officer.is_nil()) return DomainError::InvalidInput;
    if (state_.agency_cases.count(case_id) != 0) return DomainError::Conflict;
    if (agency == PublicAgencyKind::FBI && !referred) return DomainError::Unauthorized;
    if (agency == PublicAgencyKind::IRS) {
        for (const auto& [id, rec] : state_.agency_cases) {
            (void)id;
            if (rec.agency == PublicAgencyKind::IRS && rec.subject_firm_id == subject_firm &&
                rec.tax_period == tax_period) {
                return DomainError::Conflict; // Reject duplicate assessment
            }
        }
    }
    AgencyCaseRecord r;
    r.case_id = case_id;
    r.agency = agency;
    r.assigned_officer = officer;
    r.subject_firm_id = subject_firm;
    r.tax_period = tax_period;
    r.discrepancy_cents = discrepancy_cents;
    r.referred = referred;
    r.status = CaseStatus::Submitted;
    state_.agency_cases.emplace(case_id, r);
    return DomainError::None;
}

DomainError CountyDomains::review_agency_case(EntityId reviewer, EntityId case_id, bool approved) {
    auto it = state_.agency_cases.find(case_id);
    if (it == state_.agency_cases.end()) return DomainError::NotFound;
    auto& r = it->second;
    if (reviewer.is_nil() || reviewer == r.assigned_officer) return DomainError::Unauthorized; // Independent review
    r.reviewer = reviewer;
    r.status = approved ? CaseStatus::Approved : CaseStatus::Returned;
    return DomainError::None;
}

const AgencyCaseRecord* CountyDomains::agency_case(EntityId id) const {
    const auto it = state_.agency_cases.find(id);
    return it == state_.agency_cases.end() ? nullptr : &it->second;
}

DomainError CountyDomains::complete_scenario(EntityId cmd, EntityId session_id, EntityId participant,
                                             EntityId participant_wallet, EntityId reserve_wallet,
                                             bool is_crisis, bool opted_in, std::int64_t reward_cents,
                                             SimTime now, std::int64_t cooldown_seconds) {
    if (!state_.policy.allow_opt_in_scenarios || !opted_in) return DomainError::PolicyBlocked;
    if (session_id.is_nil() || participant.is_nil() || reward_cents < 0) return DomainError::InvalidInput;
    if (const auto existing = state_.scenarios.find(session_id); existing != state_.scenarios.end()) {
        if (existing->second.completed || now < existing->second.cooldown_until) return DomainError::Conflict;
    }
    if (reward_cents > 0) {
        const auto tx = bank_.transfer(cmd, participant, reserve_wallet, participant_wallet, reward_cents,
                                       is_crisis ? "Crisis responder allowance" : "Opt-in scenario reward", now);
        if (tx.error != BankError::None) return DomainError::PaymentFailed;
    }
    ScenarioSession s;
    s.session_id = session_id;
    s.participant = participant;
    s.participant_wallet = participant_wallet;
    s.reserve_wallet = reserve_wallet;
    s.is_crisis_response = is_crisis;
    s.opted_in = opted_in;
    s.completed = true;
    s.reward_cents = reward_cents;
    s.cooldown_until = now.checked_advance(std::max<std::int64_t>(0, cooldown_seconds)).value_or(now);
    state_.scenarios[session_id] = s;
    return DomainError::None;
}

DomainError CountyDomains::originate_loan(EntityId cmd, EntityId loan_id, EntityId borrower,
                                          EntityId borrower_wallet, EntityId lender_wallet,
                                          std::int64_t principal_cents, std::int32_t rate_bps, SimTime now) {
    if (loan_id.is_nil() || principal_cents <= 0 || rate_bps < 0 || rate_bps > 5000) return DomainError::InvalidInput;
    if (state_.loans.count(loan_id) != 0) return DomainError::Conflict;
    const auto tx = bank_.transfer(cmd, borrower, lender_wallet, borrower_wallet, principal_cents,
                                   "County business loan origination", now);
    if (tx.error != BankError::None) return DomainError::PaymentFailed;
    const std::int64_t interest = (principal_cents * rate_bps + 5000) / 10000;
    BankLoanRecord rec;
    rec.loan_id = loan_id;
    rec.borrower = borrower;
    rec.borrower_wallet = borrower_wallet;
    rec.lender_wallet = lender_wallet;
    rec.principal_cents = principal_cents;
    rec.remaining_cents = principal_cents + interest;
    rec.rate_bps = rate_bps;
    rec.active = true;
    state_.loans.emplace(loan_id, rec);
    return DomainError::None;
}

DomainError CountyDomains::repay_loan(EntityId cmd, EntityId actor, EntityId loan_id, std::int64_t amount_cents, SimTime now) {
    auto it = state_.loans.find(loan_id);
    if (it == state_.loans.end()) return DomainError::NotFound;
    auto& rec = it->second;
    if (!rec.active) return DomainError::Conflict;
    if (actor != rec.borrower) return DomainError::Unauthorized;
    if (amount_cents <= 0) return DomainError::InvalidInput;
    const std::int64_t pay = std::min(amount_cents, rec.remaining_cents);
    const auto tx = bank_.transfer(cmd, actor, rec.borrower_wallet, rec.lender_wallet, pay,
                                   "Business loan repayment", now);
    if (tx.error != BankError::None) {
        ++rec.missed_payments;
        return DomainError::PaymentFailed;
    }
    rec.remaining_cents -= pay;
    if (rec.remaining_cents <= 0) {
        rec.remaining_cents = 0;
        rec.active = false;
    }
    return DomainError::None;
}

const BankLoanRecord* CountyDomains::loan(EntityId id) const {
    const auto it = state_.loans.find(id);
    return it == state_.loans.end() ? nullptr : &it->second;
}

} // namespace county::sim
