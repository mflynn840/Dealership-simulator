#pragma once

#include "CountySimCore/Bank.h"
#include "CountySimCore/Types.h"

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace county::sim {

enum class DomainError : std::uint8_t {
    None,
    InvalidInput,
    NotFound,
    Unauthorized,
    StaleRevision,
    Busy,
    InsufficientStock,
    CapacityFull,
    PaymentFailed,
    PolicyBlocked,
    Conflict,
    PreconditionFailed
};

// ---------------------------------------------------------------------------
// BUS-04: Gas Station (Bulk Tanks, Pump Escrow, Dispense, Partial Refund)
// ---------------------------------------------------------------------------
struct FuelStationState {
    EntityId station_id;
    EntityId owner;
    EntityId wallet;
    EntityId escrow_wallet;
    std::int64_t capacity_ml = 2000000;   // 2,000 L
    std::int64_t stock_ml = 0;
    std::int64_t reserve_ml = 50000;      // 50 L essential reserve
    std::int64_t price_per_liter_cents = 150;
    std::int64_t revenue_cents = 0;
    std::int64_t expenses_cents = 0;
    Revision revision = 1;
};

struct FuelPumpSession {
    EntityId pump_id;
    EntityId station_id;
    EntityId driver;
    EntityId driver_wallet;
    EntityId vehicle_id;
    std::int64_t reserved_ml = 0;
    std::int64_t dispensed_ml = 0;
    std::int64_t escrowed_cents = 0;
    std::int64_t price_per_liter_cents = 0;
    bool active = false;
};

// ---------------------------------------------------------------------------
// BUS-20 / BUS-01: Repair Shop & Warranty Service Bays
// ---------------------------------------------------------------------------
enum class RepairServiceKind : std::uint8_t {
    Diagnostic, OilChange, Tires, Brakes, Battery, Suspension, WarrantyService
};

struct RepairShopState {
    EntityId shop_id;
    EntityId owner;
    EntityId wallet;
    EntityId warranty_wallet;
    std::int64_t parts_stock = 0;
    std::array<EntityId, 4> bays{}; // active order_id per bay (nil = free)
    std::int64_t revenue_cents = 0;
    Revision revision = 1;
};

struct RepairWorkOrder {
    EntityId order_id;
    EntityId shop_id;
    EntityId vehicle_id;
    EntityId customer;
    EntityId customer_wallet;
    RepairServiceKind kind = RepairServiceKind::OilChange;
    std::int64_t parts_needed = 1;
    std::int64_t parts_reserved = 0;
    std::int64_t estimated_cents = 18000;
    std::int32_t bay_index = -1;
    bool warranty_covered = false;
    bool diagnosed = false;
    bool approved = false;
    bool repaired = false;
    bool inspected = false;
    bool settled = false;
};

// ---------------------------------------------------------------------------
// BUS-05 & BUS-18: Landlord Rentals & Real Estate Brokerage
// ---------------------------------------------------------------------------
struct LeaseState {
    EntityId lease_id;
    EntityId tenant;
    EntityId tenant_wallet;
    EntityId deposit_escrow_wallet;
    std::int64_t deposit_cents = 0;
    std::int64_t monthly_rent_cents = 0;
    std::int64_t last_billed_period = -1;
    std::int32_t unpaid_periods = 0;
    std::int64_t notice_issued_day = -1;
    std::int32_t grace_days = 7;
    std::int32_t open_maintenance = 0;
    bool active = false;
};

struct PropertyRecord {
    EntityId property_id;
    EntityId deed_owner;
    EntityId owner_wallet;
    std::int64_t valuation_cents = 1500000;
    std::int32_t condition_bps = 9000; // [0..10000]
    bool furnished = false;
    bool listed_for_sale = false;
    std::int64_t asking_price_cents = 0;
    EntityId broker;
    EntityId broker_wallet;
    std::int32_t commission_bps = 500; // 5%
    EntityId escrow_buyer;
    EntityId escrow_buyer_wallet;
    EntityId escrow_wallet;
    std::int64_t escrow_cents = 0;
    LeaseState lease;
    Revision revision = 1;
};

// ---------------------------------------------------------------------------
// BUS-06: Contractor / Builder
// ---------------------------------------------------------------------------
struct ConstructionContract {
    EntityId contract_id;
    EntityId contractor;
    EntityId contractor_wallet;
    EntityId client;
    EntityId client_wallet;
    EntityId escrow_wallet;
    EntityId parcel_id;
    std::string plan_id;
    std::int64_t required_material_units = 20;
    std::int64_t delivered_material_units = 0;
    std::int32_t total_milestones = 3;
    std::int32_t completed_milestones = 0;
    std::int32_t settled_milestones = 0;
    std::int64_t milestone_payout_cents = 40000;
    std::int32_t defects = 0;
    bool inspection_passed = false;
    bool accepted = false;
};

// ---------------------------------------------------------------------------
// BUS-19: Doctor's Office (Clinic Appointments & Triage)
// ---------------------------------------------------------------------------
struct ClinicState {
    EntityId clinic_id;
    EntityId owner;
    EntityId wallet;
    EntityId public_coverage_wallet;
    std::int64_t supply_kits = 0;
    std::array<EntityId, 4> rooms{};
    std::int64_t revenue_cents = 0;
};

struct ClinicAppointment {
    EntityId appt_id;
    EntityId clinic_id;
    EntityId patient;
    EntityId patient_wallet;
    std::int32_t room_index = -1;
    std::int32_t patient_health_before = 70;
    std::int32_t patient_health_after = 70;
    std::int64_t fee_cents = 15000;
    bool consent_granted = false;
    bool use_public_coverage = false;
    bool completed = false;
    bool billed = false;
};

// ---------------------------------------------------------------------------
// BUS-20: Warehousing & Distribution
// ---------------------------------------------------------------------------
struct WarehouseState {
    EntityId warehouse_id;
    EntityId owner;
    EntityId wallet;
    std::int64_t capacity_units = 500;
    std::map<std::string, std::int64_t> bins;
};

struct ShipmentManifest {
    EntityId manifest_id;
    EntityId warehouse_id;
    EntityId buyer;
    EntityId buyer_wallet;
    EntityId destination_site;
    std::string item_id;
    std::int64_t qty = 0;
    std::int64_t freight_fee_cents = 5000;
    bool picked = false;
    bool dispatched = false;
    bool delivered = false;
};

// ---------------------------------------------------------------------------
// BUS-09..15 & BUS-20 (Policy, Public Service, Scenarios, Bank Loans)
// ---------------------------------------------------------------------------
struct WorldPolicyConfig {
    bool allow_restricted_lab = false; // Lawful-only default
    bool botanical_licensed = true;
    bool allow_opt_in_scenarios = true;
};

enum class PublicAgencyKind : std::uint8_t { Police, FBI, IRS };
enum class CaseStatus : std::uint8_t { Open, Submitted, Approved, Returned, Appealed };

struct AgencyCaseRecord {
    EntityId case_id;
    PublicAgencyKind agency = PublicAgencyKind::Police;
    EntityId assigned_officer;
    EntityId reviewer;
    EntityId subject_firm_id;
    std::int32_t tax_period = 0;
    std::int64_t discrepancy_cents = 0;
    std::int32_t evidence_count = 0;
    bool referred = false;
    bool permit_audit_passed = true;
    CaseStatus status = CaseStatus::Open;
};

struct ScenarioSession {
    EntityId session_id;
    EntityId participant;
    EntityId participant_wallet;
    EntityId reserve_wallet;
    bool is_crisis_response = true;
    bool opted_in = false;
    bool completed = false;
    bool aborted = false;
    std::int64_t reward_cents = 0;
    SimTime cooldown_until;
};

struct BankLoanRecord {
    EntityId loan_id;
    EntityId borrower;
    EntityId borrower_wallet;
    EntityId lender_wallet;
    std::int64_t principal_cents = 0;
    std::int64_t remaining_cents = 0;
    std::int32_t rate_bps = 500;
    std::int32_t missed_payments = 0;
    bool restructured = false;
    bool active = true;
};

struct CountyDomainsSnapshot {
    WorldPolicyConfig policy;
    std::map<EntityId, FuelStationState> fuel_stations;
    std::map<EntityId, FuelPumpSession> pump_sessions;
    std::map<EntityId, RepairShopState> repair_shops;
    std::map<EntityId, RepairWorkOrder> repair_orders;
    std::map<EntityId, PropertyRecord> properties;
    std::map<EntityId, ConstructionContract> contracts;
    std::map<EntityId, ClinicState> clinics;
    std::map<EntityId, ClinicAppointment> appointments;
    std::map<EntityId, WarehouseState> warehouses;
    std::map<EntityId, ShipmentManifest> manifests;
    std::map<EntityId, AgencyCaseRecord> agency_cases;
    std::map<EntityId, ScenarioSession> scenarios;
    std::map<EntityId, BankLoanRecord> loans;
    std::map<EntityId, std::int64_t> restricted_tokens;
};

class COUNTYSIMCORE_API CountyDomains {
public:
    CountyDomains(Bank& bank, CountyDomainsSnapshot initial = {});

    [[nodiscard]] const CountyDomainsSnapshot& snapshot() const noexcept { return state_; }
    void set_policy(const WorldPolicyConfig& policy) noexcept { state_.policy = policy; }
    [[nodiscard]] const WorldPolicyConfig& policy() const noexcept { return state_.policy; }

    // Gas station (BUS-04)
    [[nodiscard]] DomainError register_fuel_station(EntityId station_id, EntityId owner, EntityId wallet,
                                                      EntityId escrow_wallet, std::int64_t capacity_ml,
                                                      std::int64_t reserve_ml, std::int64_t price_per_liter_cents);
    [[nodiscard]] DomainError deliver_fuel(EntityId cmd, EntityId actor, EntityId station_id, EntityId supplier_wallet,
                                             std::int64_t liters, std::int64_t wholesale_cents, SimTime now);
    [[nodiscard]] DomainError start_pump(EntityId cmd, EntityId pump_id, EntityId station_id, EntityId driver,
                                           EntityId driver_wallet, EntityId vehicle_id, std::int64_t max_liters, SimTime now);
    [[nodiscard]] std::int64_t dispense_pump(EntityId pump_id, std::int64_t requested_ml);
    [[nodiscard]] DomainError settle_pump(EntityId cmd, EntityId actor, EntityId pump_id, SimTime now);
    [[nodiscard]] const FuelStationState* fuel_station(EntityId id) const;
    [[nodiscard]] const FuelPumpSession* pump_session(EntityId id) const;

    // Repair shop + Dealership warranty (BUS-20 / BUS-01)
    [[nodiscard]] DomainError register_repair_shop(EntityId shop_id, EntityId owner, EntityId wallet, EntityId warranty_wallet);
    [[nodiscard]] DomainError restock_repair_parts(EntityId cmd, EntityId actor, EntityId shop_id, EntityId supplier_wallet,
                                                     std::int64_t qty, std::int64_t cost_cents, SimTime now);
    [[nodiscard]] DomainError create_repair_order(EntityId order_id, EntityId shop_id, EntityId vehicle_id,
                                                    EntityId customer, EntityId customer_wallet, RepairServiceKind kind,
                                                    std::int64_t parts_needed, std::int64_t estimated_cents, bool warranty_covered);
    [[nodiscard]] DomainError approve_and_assign_bay(EntityId actor, EntityId order_id, std::int32_t bay_index);
    [[nodiscard]] DomainError complete_repair_and_invoice(EntityId cmd, EntityId actor, EntityId order_id, SimTime now);
    [[nodiscard]] const RepairShopState* repair_shop(EntityId id) const;
    [[nodiscard]] const RepairWorkOrder* repair_order(EntityId id) const;

    // Landlord & Real Estate Brokerage (BUS-05 / BUS-18)
    [[nodiscard]] DomainError register_property(EntityId prop_id, EntityId owner, EntityId wallet,
                                                  std::int64_t valuation_cents, bool furnished);
    [[nodiscard]] DomainError sign_lease(EntityId cmd, EntityId prop_id, EntityId lease_id, EntityId tenant,
                                           EntityId tenant_wallet, EntityId deposit_escrow_wallet,
                                           std::int64_t rent_cents, std::int64_t deposit_cents, SimTime now);
    [[nodiscard]] DomainError collect_rent(EntityId cmd, EntityId actor, EntityId prop_id, std::int64_t period_index, SimTime now);
    [[nodiscard]] DomainError close_lease(EntityId cmd, EntityId actor, EntityId prop_id, std::int64_t repair_deduction_cents, SimTime now);
    [[nodiscard]] DomainError list_property_for_sale(EntityId actor, EntityId prop_id, Revision expected_rev,
                                                     EntityId broker, EntityId broker_wallet,
                                                     std::int64_t asking_cents, std::int32_t commission_bps);
    [[nodiscard]] DomainError submit_property_escrow(EntityId cmd, EntityId prop_id, EntityId buyer,
                                                     EntityId buyer_wallet, EntityId escrow_wallet,
                                                     std::int64_t offer_cents, SimTime now);
    [[nodiscard]] DomainError close_property_sale(EntityId cmd, EntityId actor, EntityId prop_id, Revision expected_rev, SimTime now);
    [[nodiscard]] const PropertyRecord* property(EntityId id) const;

    // Contractor / Builder (BUS-06)
    [[nodiscard]] DomainError accept_contractor_bid(EntityId cmd, EntityId contract_id, EntityId contractor,
                                                      EntityId contractor_wallet, EntityId client, EntityId client_wallet,
                                                      EntityId escrow_wallet, EntityId parcel_id, std::string plan_id,
                                                      std::int64_t required_materials, std::int32_t milestones,
                                                      std::int64_t milestone_payout_cents, SimTime now);
    [[nodiscard]] DomainError deliver_contract_materials(EntityId actor, EntityId contract_id, std::int64_t units);
    [[nodiscard]] DomainError advance_contract_phase(EntityId actor, EntityId contract_id);
    [[nodiscard]] DomainError inspect_contract_work(EntityId inspector, EntityId contract_id, bool passed, std::int32_t defects);
    [[nodiscard]] DomainError settle_contract_milestone(EntityId cmd, EntityId actor, EntityId contract_id, SimTime now);
    [[nodiscard]] const ConstructionContract* contract(EntityId id) const;

    // Doctor's Office (BUS-19)
    [[nodiscard]] DomainError register_clinic(EntityId clinic_id, EntityId owner, EntityId wallet,
                                                EntityId public_coverage_wallet, std::int64_t supply_kits);
    [[nodiscard]] DomainError check_in_patient(EntityId appt_id, EntityId clinic_id, EntityId patient,
                                               EntityId patient_wallet, std::int32_t room_index,
                                               std::int32_t current_health, std::int64_t fee_cents,
                                               bool consent, bool use_public_coverage);
    [[nodiscard]] DomainError complete_and_bill_visit(EntityId cmd, EntityId clinician, EntityId appt_id, SimTime now);
    [[nodiscard]] const ClinicState* clinic(EntityId id) const;
    [[nodiscard]] const ClinicAppointment* appointment(EntityId id) const;

    // Warehousing & Freight (BUS-20)
    [[nodiscard]] DomainError register_warehouse(EntityId wh_id, EntityId owner, EntityId wallet, std::int64_t capacity);
    [[nodiscard]] DomainError warehouse_receive(EntityId actor, EntityId wh_id, const std::string& item_id, std::int64_t qty);
    [[nodiscard]] DomainError dispatch_warehouse_manifest(EntityId cmd, EntityId actor, EntityId manifest_id,
                                                          EntityId wh_id, EntityId buyer, EntityId buyer_wallet,
                                                          EntityId dest_site, const std::string& item_id,
                                                          std::int64_t qty, std::int64_t freight_fee_cents, SimTime now);
    [[nodiscard]] const WarehouseState* warehouse(EntityId id) const;
    [[nodiscard]] const ShipmentManifest* manifest(EntityId id) const;

    // Restricted Ops, Public Service, Scenarios, Bank Loans (BUS-09..15, BUS-20)
    [[nodiscard]] DomainError run_restricted_production(EntityId site_id, bool is_synthesis_lab, bool has_air_scrubber,
                                                        std::int64_t units);
    [[nodiscard]] std::int64_t restricted_token_balance(EntityId site_id) const;
    [[nodiscard]] DomainError open_agency_case(EntityId case_id, PublicAgencyKind agency, EntityId officer,
                                               EntityId subject_firm, std::int32_t tax_period,
                                               std::int64_t discrepancy_cents, bool referred);
    [[nodiscard]] DomainError review_agency_case(EntityId reviewer, EntityId case_id, bool approved);
    [[nodiscard]] const AgencyCaseRecord* agency_case(EntityId id) const;
    [[nodiscard]] DomainError complete_scenario(EntityId cmd, EntityId session_id, EntityId participant,
                                                EntityId participant_wallet, EntityId reserve_wallet,
                                                bool is_crisis, bool opted_in, std::int64_t reward_cents,
                                                SimTime now, std::int64_t cooldown_seconds);
    [[nodiscard]] DomainError originate_loan(EntityId cmd, EntityId loan_id, EntityId borrower,
                                             EntityId borrower_wallet, EntityId lender_wallet,
                                             std::int64_t principal_cents, std::int32_t rate_bps, SimTime now);
    [[nodiscard]] DomainError repay_loan(EntityId cmd, EntityId actor, EntityId loan_id, std::int64_t amount_cents, SimTime now);
    [[nodiscard]] const BankLoanRecord* loan(EntityId id) const;

private:
    Bank& bank_;
    CountyDomainsSnapshot state_;
};

} // namespace county::sim
