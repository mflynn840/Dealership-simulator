#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
#include "CountySimCore/CountyPopulation.h"
#include "CountySimCore/Dealership.h"
#include "CountySimCore/TutorialGraph.h"
#include "CountySimCore/Types.h"
#include "CountySimCore/WorldStore.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>

namespace {
using namespace county::sim;
int failures = 0;
void expect(bool condition, std::string_view expression, int line) {
    if (condition) return;
    std::cerr << "FAIL line " << line << ": " << expression << '\n';
    ++failures;
}
#define EXPECT(expression) expect(static_cast<bool>(expression), #expression, __LINE__)
EntityId id(std::string_view value) {
    const auto parsed = EntityId::parse(value);
    if (!parsed) std::abort();
    return *parsed;
}

void test_checked_values_and_ids() {
    const auto amount = Money::from_minor_units(101);
    EXPECT(Money::tax_half_up(amount, 500)->minor_units() == 5);
    EXPECT(!Money::checked_add(Money::from_minor_units(std::numeric_limits<std::int64_t>::max()), Money::from_minor_units(1)));
    EXPECT(!Quantity::make(-1));
    EXPECT(Quantity::checked_subtract(*Quantity::make(5), *Quantity::make(3))->units() == 2);
    constexpr std::string_view uuid = "8c2a5f0e-53c7-4f7e-9a21-0bcfda765432";
    EXPECT(EntityId::parse(uuid)->to_string() == uuid);
    EXPECT(!EntityId::parse("not-a-uuid"));
    EXPECT(DefinitionId::parse("item.lumber").has_value());
    EXPECT(!DefinitionId::parse("Item.lumber"));
}

void test_population_is_bounded_deterministic_and_persistent() {
    PopulationConfig config;
    config.seed = 42;
    config.limit = 5;
    config.homes = {{id("a0000000-0000-4000-8000-000000000001"), 4},
                    {id("a0000000-0000-4000-8000-000000000002"), 4}};
    config.workplaces = {{id("b0000000-0000-4000-8000-000000000001"), 2, 480, 480, 0x1f}};
    config.shopping_sites = {id("c0000000-0000-4000-8000-000000000001")};

    CountyPopulation first;
    CountyPopulation second;
    EXPECT(first.generate(config, 420));
    EXPECT(second.generate(config, 420));
    EXPECT(first.capture() == second.capture());
    EXPECT(first.residents().size() == 5);
    EXPECT(first.advance_to(540));
    EXPECT(first.residents() != second.residents());

    const EntityId resident = first.residents().front().id;
    EXPECT(first.set_health(resident, 67));
    EXPECT(!first.set_health(resident, 101));
    EXPECT(first.mark_dead(resident));
    EXPECT(!first.set_health(resident, 100));

    const auto checkpoint = first.encode_checkpoint();
    CountyPopulation restored;
    EXPECT(restored.restore_checkpoint(checkpoint));
    EXPECT(restored.capture() == first.capture());
    auto corrupted = checkpoint;
    if (!corrupted.empty()) corrupted.front() ^= 0x40;
    const auto before_bad_restore = restored.capture();
    EXPECT(!restored.restore_checkpoint(corrupted));
    EXPECT(restored.capture() == before_bad_restore);

    EXPECT(!first.generate(PopulationConfig{.limit = CountyPopulation::max_residents + 1}, 0));
}

void test_bank_authority_and_idempotency() {
    Bank bank;
    const auto owner = id("11111111-1111-4111-8111-111111111111");
    const auto player = id("22222222-2222-4222-8222-222222222222");
    const auto wallet_a = id("33333333-3333-4333-8333-333333333333");
    const auto wallet_b = id("44444444-4444-4444-8444-444444444444");
    const auto seed = id("55555555-5555-4555-8555-555555555555");
    const auto transfer = id("66666666-6666-4666-8666-666666666666");
    const auto now = *SimTime::make(0);
    EXPECT(bank.open_wallet(wallet_a, owner, "personal"));
    EXPECT(bank.open_wallet(wallet_b, owner, "escrow"));
    EXPECT(bank.opening_balance(seed, player, wallet_a, 5000, "test seed", now).error == BankError::None);
    const auto first = bank.transfer(transfer, player, wallet_a, wallet_b, 1250, "test transfer", now);
    EXPECT(first.error == BankError::None);
    EXPECT(bank.wallet(wallet_a)->balance_minor_units == 3750);
    EXPECT(bank.wallet(wallet_b)->balance_minor_units == 1250);
    const auto retry = bank.transfer(transfer, player, wallet_a, wallet_b, 1250, "test transfer", now);
    EXPECT(retry.error == BankError::None);
    EXPECT(bank.wallet(wallet_a)->balance_minor_units == 3750);
    EXPECT(bank.transfer(id("77777777-7777-4777-8777-777777777777"), player, wallet_a, wallet_b, 5000, "overdraw", now).error == BankError::InsufficientFunds);
}

void test_dealership_settles_each_vehicle_once() {
    const auto dealer = id("10000000-0000-4000-8000-000000000001");
    const auto dealer_wallet = id("10000000-0000-4000-8000-000000000002");
    const auto supplier = id("10000000-0000-4000-8000-000000000003");
    const auto buyer = id("10000000-0000-4000-8000-000000000004");
    const auto buyer_wallet = id("10000000-0000-4000-8000-000000000005");
    const auto vin = id("10000000-0000-4000-8000-000000000006");
    const auto quote = id("10000000-0000-4000-8000-000000000007");
    const auto sale_command = id("10000000-0000-4000-8000-000000000008");
    const auto competing_quote = id("10000000-0000-4000-8000-000000000009");
    const auto competing_sale = id("10000000-0000-4000-8000-000000000010");
    const auto now = *SimTime::make(25);
    const auto cost = Money::from_minor_units(350000);
    const auto ask = Money::from_minor_units(540000);
    const auto offer = Money::from_minor_units(470000);

    Bank bank;
    EXPECT(bank.open_wallet(dealer_wallet, dealer, "company"));
    EXPECT(bank.open_wallet(supplier, supplier, "supplier"));
    EXPECT(bank.open_wallet(buyer_wallet, buyer, "personal"));
    EXPECT(bank.opening_balance(dealer, dealer, dealer_wallet, 400000, "dealer funds", now).error == BankError::None);
    EXPECT(bank.opening_balance(buyer, buyer, buyer_wallet, 500000, "buyer funds", now).error == BankError::None);

    Dealership lot(bank, dealer, dealer, dealer_wallet);
    DealerOrder order{vin, dealer, vin, *DefinitionId::parse("vehicle.trail_buggy"), supplier, cost, ask, 24000, 90};
    auto unaffordable = order;
    unaffordable.acquisition_cost = Money::from_minor_units(450000);
    EXPECT(lot.order(unaffordable, now) == DealerError::PaymentFailed);
    EXPECT(!lot.vehicle(vin));
    EXPECT(lot.order(order, now) == DealerError::None);
    EXPECT(lot.order(order, now) == DealerError::None);
    EXPECT(lot.order(unaffordable, now) == DealerError::CommandConflict);
    EXPECT(bank.wallet(dealer_wallet)->balance_minor_units == 50000);
    EXPECT(lot.receive(buyer, vin, 1) == DealerError::Unauthorized);
    EXPECT(lot.receive(dealer, vin, 1) == DealerError::None);
    EXPECT(lot.list(dealer, vin, 1, ask) == DealerError::StaleRevision);
    EXPECT(lot.list(dealer, vin, 2, ask) == DealerError::None);

    const DealerCustomer customer{buyer, buyer_wallet, Money::from_minor_units(475000), ask};
    EXPECT(lot.negotiate(dealer, vin, customer, ask, 0).decision == OfferDecision::Counteroffer);
    EXPECT(lot.negotiate(dealer, vin, customer, ask, 3).decision == OfferDecision::WalkedAway);
    EXPECT(lot.accept_offer(dealer, quote, vin, 3, customer, offer, 0, now) == DealerError::None);
    EXPECT(lot.list(dealer, vin, 3, ask) == DealerError::None);
    const DealerSale sale{sale_command, dealer, quote};
    EXPECT(lot.sell(sale, now) == DealerError::StaleRevision);
    EXPECT(lot.accept_offer(dealer, quote, vin, 4, customer, offer, 0, now) == DealerError::CommandConflict);
    EXPECT(lot.accept_offer(dealer, competing_quote, vin, 4, customer, offer, 0, now) == DealerError::None);

    const DealerSale current_sale{sale_command, dealer, competing_quote};
    EXPECT(lot.sell(current_sale, *now.checked_advance(120)) == DealerError::InvalidQuote);
    EXPECT(bank.transfer(supplier, buyer, buyer_wallet, supplier, 40000, "prior purchase", now).error == BankError::None);
    EXPECT(lot.sell(current_sale, now) == DealerError::PaymentFailed);
    EXPECT(lot.vehicle(vin)->owner == dealer);
    EXPECT(!lot.sale_record(sale_command));
    EXPECT(bank.transfer(competing_sale, supplier, supplier, buyer_wallet, 40000, "refund", now).error == BankError::None);
    EXPECT(lot.sell(current_sale, now) == DealerError::None);
    EXPECT(lot.sell(current_sale, now) == DealerError::None);
    EXPECT(lot.sell({competing_sale, dealer, competing_quote}, now) == DealerError::StaleRevision);
    EXPECT(lot.vehicle(vin)->owner == buyer);
    EXPECT(lot.vehicle(vin)->status == DealerStockStatus::Sold);
    EXPECT(lot.sale_record(sale_command)->gross_profit.minor_units() == 120000);
    EXPECT(bank.wallet(dealer_wallet)->balance_minor_units == 520000);
    EXPECT(bank.wallet(buyer_wallet)->balance_minor_units == 30000);
    EXPECT(bank.journal_balances_wallets());
}

void test_tutorial_route_evidence_is_idempotent() {
    const auto short_route = TutorialRoute::short_route();
    const auto full_route = TutorialRoute::full_route();
    EXPECT(static_cast<std::uint8_t>(TutorialStopId::Retail) == 4);
    EXPECT(static_cast<std::uint8_t>(TutorialStopId::Departure) == 6);
    EXPECT(static_cast<std::uint8_t>(TutorialStopId::Fuel) == 7);
    EXPECT(short_route.stops().size() == 7);
    EXPECT(full_route.stops().size() == 8);
    EXPECT(full_route.stops()[3].stop == TutorialStopId::Transport);
    EXPECT(full_route.stops()[4].stop == TutorialStopId::Fuel);
    EXPECT(full_route.stops()[4].interactive);
    EXPECT(full_route.stops()[4].objective == TutorialObjective::FuelIncreaseAndApprovedTransaction);
    EXPECT(full_route.find(TutorialStopId::Fuel)->anchor == DefinitionId::parse("anchor.fuel_pump").value());

    TutorialTourController tour(short_route);
    EXPECT(!tour.is_completed());
    const auto evidence = id("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
    EXPECT(tour.complete_stop(TutorialStopId::Arrival, evidence, 1));
    EXPECT(!tour.complete_stop(TutorialStopId::Arrival, evidence, 1));
    EXPECT(tour.active_stop() == TutorialStopId::Controls);
    tour.register_tour_pause(true);
    EXPECT(tour.is_paused());
    EXPECT(!tour.complete_stop(TutorialStopId::Controls, id("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb"), 1));
    tour.register_tour_pause(false);
    EXPECT(tour.complete_stop(TutorialStopId::Controls, id("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb"), 1));
}

void test_business_stock_settlement_payroll_and_restore() {
    auto make_id = [](std::uint8_t marker) {
        EntityId::Bytes bytes{};
        bytes[15] = marker;
        return EntityId(bytes);
    };
    Bank bank;
    const auto owner = make_id(1);
    const auto site_id = make_id(2);
    const auto wallet = make_id(3);
    const auto buyer = make_id(4);
    const auto supplier = make_id(5);
    const auto worker = make_id(6);
    const auto now = *SimTime::make(0);
    EXPECT(bank.open_wallet(wallet, owner, "company"));
    EXPECT(bank.open_wallet(buyer, make_id(15), "market"));
    EXPECT(bank.open_wallet(supplier, make_id(16), "supplier"));
    EXPECT(bank.opening_balance(make_id(7), owner, wallet, 50000, "working capital", now).error == BankError::None);
    EXPECT(bank.opening_balance(make_id(8), owner, buyer, 10000, "customer funds", now).error == BankError::None);

    BusinessSnapshot market;
    market.supplier_wallet = supplier;
    market.buyer_wallet = buyer;
    market.supplier_stock.fill(100);
    BusinessOperations operations(bank, market);
    EXPECT(operations.register_site(site_id, owner, wallet, BusinessActivity::Factory));
    EXPECT(!operations.register_site(make_id(17), make_id(18), wallet, BusinessActivity::Retail));
    EXPECT(operations.hire(worker, owner, wallet, site_id));
    EXPECT(!operations.hire(worker, owner, wallet, site_id));
    EXPECT(operations.pay_worker(make_id(9), make_id(15), worker, 1250, now).error == BankError::InvalidWallet);
    EXPECT(operations.pay_worker(make_id(9), owner, worker, 1250, now).error == BankError::None);
    EXPECT(bank.wallet(worker)->balance_minor_units == 1250);

    const BusinessCommand receive{make_id(10), owner, site_id, 1, BusinessAction::Receive};
    EXPECT(operations.execute(receive, now).error == BusinessError::None);
    EXPECT(operations.execute(receive, now).revision == 2);
    auto conflict = receive;
    conflict.price_basis_points = 11000;
    EXPECT(operations.execute(conflict, now).error == BusinessError::Conflict);
    EXPECT(bank.wallet(supplier)->balance_minor_units == 18000);
    EXPECT(operations.site(site_id)->inputs == 8);
    EXPECT(!operations.change_activity(site_id, owner, BusinessActivity::Farm));
    EXPECT(operations.execute({make_id(11), worker, site_id, 2, BusinessAction::Start}, now).error == BusinessError::Denied);
    EXPECT(operations.execute({make_id(11), owner, site_id, 1, BusinessAction::Start}, now).error == BusinessError::Stale);
    EXPECT(operations.execute({make_id(11), owner, site_id, 2, BusinessAction::Start}, now).error == BusinessError::None);
    const BusinessCommand finish{make_id(12), owner, site_id, 3, BusinessAction::Finish};
    EXPECT(operations.execute(finish, *now.checked_advance(7)).error == BusinessError::Busy);

    ConstructionRegistry construction(bank);
    MemoryWorldStore store;
    EXPECT(store.commit_world(capture_world(bank, construction, now, 4, &operations)));
    auto restored = restore_world(*store.load());
    EXPECT(restored.businesses != nullptr);
    if (!restored.businesses) return;
    EXPECT(restored.bank->wallet(wallet)->owner_id == owner);
    EXPECT(restored.businesses->execute(receive, now).revision == 2);
    EXPECT(restored.businesses->site(site_id)->inputs == 0);
    EXPECT(restored.businesses->execute(finish, *now.checked_advance(8)).error == BusinessError::None);
    EXPECT(restored.businesses->site(site_id)->outputs == 2);

    const BusinessCommand settle{make_id(13), owner, site_id, 4, BusinessAction::Settle};
    const auto ready = *now.checked_advance(8);
    EXPECT(restored.businesses->execute(settle, ready).error == BusinessError::PaymentRejected);
    EXPECT(restored.businesses->site(site_id)->outputs == 2);
    EXPECT(restored.businesses->site(site_id)->revision == 4);
    EXPECT(restored.bank->opening_balance(make_id(14), owner, buyer, 50000, "fund buyers", now).error == BankError::None);
    EXPECT(restored.businesses->execute(settle, ready).error == BusinessError::None);
    EXPECT(restored.businesses->execute(settle, ready).revision == 5);
    EXPECT(restored.businesses->site(site_id)->cycles == 1);
    EXPECT(restored.businesses->site(site_id)->outputs == 0);
    EXPECT(restored.bank->wallet(wallet)->balance_minor_units == 78750);
    EXPECT(restored.bank->journal_balances_wallets());
    EXPECT(restored.businesses->terminate(worker, owner));
    EXPECT(restored.businesses->pay_worker(make_id(9), owner, worker, 1250, now).error == BankError::None);
    EXPECT(restored.bank->wallet(worker)->balance_minor_units == 1250);
    EXPECT(restored.businesses->pay_worker(make_id(19), owner, worker, 1250, now).error == BankError::InvalidWallet);

    const auto supplier_stock_before = restored.businesses->snapshot().supplier_stock;
    EXPECT(!restored.businesses->supply_inputs(make_id(20), make_id(16), supplier,
        site_id, "item.raw_food", 8, ready));
    EXPECT(restored.businesses->supply_inputs(make_id(20), make_id(16), supplier,
        site_id, "item.lumber", 8, ready));
    EXPECT(!restored.businesses->supply_inputs(make_id(20), make_id(16), supplier,
        site_id, "item.lumber", 8, ready));
    const BusinessCommand receive_local{make_id(21), owner, site_id, 6, BusinessAction::Receive};
    EXPECT(restored.businesses->execute(receive_local, ready).error == BusinessError::None);
    EXPECT(restored.businesses->snapshot().supplier_stock == supplier_stock_before);
    EXPECT(restored.businesses->site(site_id)->prepaid_inputs == 0);
    EXPECT(restored.businesses->site(site_id)->inputs == 8);
    EXPECT(restored.bank->wallet(supplier)->balance_minor_units == 36000);
}

void test_each_business_activity_respects_finite_supplier_capacity() {
    Bank bank;
    const auto owner = id("11111111-1111-4111-8111-111111111111");
    const auto wallet = id("22222222-2222-4222-8222-222222222222");
    const auto supplier = id("33333333-3333-4333-8333-333333333333");
    const auto buyer = id("44444444-4444-4444-8444-444444444444");
    const auto now = *SimTime::make(10);
    EXPECT(bank.open_wallet(wallet, owner, "company"));
    EXPECT(bank.open_wallet(supplier, supplier, "supplier"));
    EXPECT(bank.open_wallet(buyer, buyer, "market"));
    EXPECT(bank.opening_balance(owner, owner, wallet, 1000000, "company capital", now).error == BankError::None);
    EXPECT(bank.opening_balance(buyer, buyer, buyer, 1000000, "customer funds", now).error == BankError::None);
    BusinessSnapshot market;
    market.supplier_wallet = supplier;
    market.buyer_wallet = buyer;
    for (std::size_t index = 0; index < market.supplier_stock.size(); ++index) {
        const auto* profile = business_profile(static_cast<BusinessActivity>(index));
        EXPECT(profile && profile->input_units > 0 && profile->output_units > 0);
        market.supplier_stock[index] = profile->input_units;
    }
    BusinessOperations operations(bank, market);
    std::uint8_t marker = 1;
    auto next_id = [&marker]() {
        EntityId::Bytes bytes{};
        bytes[15] = marker++;
        return EntityId(bytes);
    };
    for (std::size_t index = 0; index < market.supplier_stock.size(); ++index) {
        const auto activity = static_cast<BusinessActivity>(index);
        const auto* profile = business_profile(activity);
        const auto site = next_id();
        EXPECT(operations.register_site(site, owner, wallet, activity));
        EXPECT(operations.execute({next_id(), owner, site, 1, BusinessAction::Settle}, now).error == BusinessError::WrongAction);
        EXPECT(operations.execute({next_id(), owner, site, 1, BusinessAction::Receive}, now).error == BusinessError::None);
        EXPECT(operations.execute({next_id(), owner, site, 2, BusinessAction::Start}, now).error == BusinessError::None);
        EXPECT(operations.execute({next_id(), owner, site, 3, BusinessAction::Finish},
                                  *now.checked_advance(profile->duration_seconds)).error == BusinessError::None);
        EXPECT(operations.site(site)->outputs == profile->output_units);
        const auto ready = *now.checked_advance(profile->duration_seconds);
        if (activity == BusinessActivity::Laundry) {
            EXPECT(operations.execute({next_id(), owner, site, 4, BusinessAction::Settle}, ready).error == BusinessError::Busy);
        }
        const auto settlement_time = *ready.checked_advance(activity == BusinessActivity::Laundry ? 8 : 0);
        EXPECT(operations.execute({next_id(), owner, site, 4, BusinessAction::Settle}, settlement_time).error == BusinessError::None);
        EXPECT(operations.site(site)->revenue == profile->sale_price);
        EXPECT(operations.execute({next_id(), owner, site, 5, BusinessAction::Receive}, now).error == BusinessError::StockExhausted);
    }
    EXPECT(bank.journal_balances_wallets());
}

void test_memory_world_store_round_trip() {
    MemoryWorldStore store;
    EXPECT(!store.load().has_value());
    WorldSnapshot snapshot;
    snapshot.last_sequence = 7;
    snapshot.sim_time = *SimTime::make(123);
    EXPECT(store.commit_world(snapshot));
    const auto loaded = store.load();
    EXPECT(loaded.has_value());
    EXPECT(loaded->last_sequence == 7);
    EXPECT(loaded->sim_time.seconds() == 123);
}

void test_company_roles_withdraw_and_station_leases() {
    auto mk = [](std::uint8_t m) {
        EntityId::Bytes b{};
        b[14] = 0xAA;
        b[15] = m;
        return EntityId(b);
    };
    Bank bank;
    const auto owner = mk(1), owner_personal = mk(2), company_wallet = mk(3), site = mk(4), worker = mk(5),
               supplier = mk(6), buyer = mk(7), station = mk(8), other_worker = mk(9);
    const auto now = *SimTime::make(100);
    EXPECT(bank.open_wallet(owner_personal, owner, "personal"));
    EXPECT(bank.open_wallet(company_wallet, owner, "company"));
    EXPECT(bank.open_wallet(supplier, supplier, "supplier"));
    EXPECT(bank.open_wallet(buyer, buyer, "market"));
    EXPECT(bank.opening_balance(mk(10), owner, company_wallet, 100000, "cap", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(11), buyer, buyer, 100000, "mkt", now).error == BankError::None);

    BusinessSnapshot snap;
    snap.supplier_wallet = supplier;
    snap.buyer_wallet = buyer;
    snap.supplier_stock.fill(100);
    BusinessOperations ops(bank, snap);
    EXPECT(ops.register_site(site, owner, company_wallet, BusinessActivity::Laundry));
    EXPECT(ops.hire(worker, owner, company_wallet, site, CompanyRole::Employee));
    EXPECT(ops.hire(other_worker, owner, company_wallet, site, CompanyRole::Employee));

    // Employee cannot withdraw company funds or execute manager ops
    EXPECT(ops.owner_withdraw(mk(12), worker, site, owner_personal, 1000, now).error == BankError::InvalidWallet);
    EXPECT(ops.execute({mk(13), worker, site, 1, BusinessAction::Receive}, now).error == BusinessError::Denied);

    // Promote to Manager -> can execute Receive, still cannot withdraw owner draw
    EXPECT(ops.set_worker_role(worker, owner, CompanyRole::Manager));
    EXPECT(ops.owner_withdraw(mk(14), worker, site, owner_personal, 1000, now).error == BankError::InvalidWallet);
    EXPECT(ops.execute({mk(15), worker, site, 1, BusinessAction::Receive}, now).error == BusinessError::None);
    EXPECT(ops.owner_withdraw(mk(16), owner, site, owner_personal, 5000, now).error == BankError::None);
    EXPECT(bank.wallet(owner_personal)->balance_minor_units == 5000);

    // Exclusive station lease prevents two workers claiming same washer simultaneously
    EXPECT(ops.claim_station(station, site, worker, now, 30));
    EXPECT(!ops.claim_station(station, site, other_worker, *now.checked_advance(10), 30));
    EXPECT(ops.release_station(station, worker));
    EXPECT(ops.claim_station(station, site, other_worker, *now.checked_advance(10), 30));
    EXPECT(bank.journal_balances_wallets());
}

void test_specialized_county_domains_and_restore() {
    auto mk = [](std::uint8_t hi, std::uint8_t lo) {
        EntityId::Bytes b{};
        b[13] = hi;
        b[15] = lo;
        return EntityId(b);
    };
    Bank bank;
    const auto now = *SimTime::make(200);
    const auto owner = mk(1, 1), driver = mk(1, 2), supplier = mk(1, 3), tenant = mk(1, 4),
               buyer = mk(1, 5), broker = mk(1, 6), client = mk(1, 7), officer = mk(1, 8), reviewer = mk(1, 9);
    const auto w_owner = mk(2, 1), w_driver = mk(2, 2), w_supplier = mk(2, 3), w_tenant = mk(2, 4),
               w_buyer = mk(2, 5), w_broker = mk(2, 6), w_client = mk(2, 7), w_escrow = mk(2, 8),
               w_warranty = mk(2, 9), w_public = mk(2, 10), w_lender = mk(2, 11);
    EXPECT(bank.open_wallet(w_owner, owner, "company"));
    EXPECT(bank.open_wallet(w_driver, driver, "personal"));
    EXPECT(bank.open_wallet(w_supplier, supplier, "supplier"));
    EXPECT(bank.open_wallet(w_tenant, tenant, "personal"));
    EXPECT(bank.open_wallet(w_buyer, buyer, "personal"));
    EXPECT(bank.open_wallet(w_broker, broker, "company"));
    EXPECT(bank.open_wallet(w_client, client, "personal"));
    EXPECT(bank.open_wallet(w_escrow, owner, "escrow"));
    EXPECT(bank.open_wallet(w_warranty, owner, "escrow"));
    EXPECT(bank.open_wallet(w_public, owner, "treasury"));
    EXPECT(bank.open_wallet(w_lender, owner, "treasury"));

    EXPECT(bank.opening_balance(mk(3, 1), owner, w_owner, 500000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 2), driver, w_driver, 50000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 3), tenant, w_tenant, 100000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 4), buyer, w_buyer, 2500000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 5), client, w_client, 500000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 6), owner, w_warranty, 200000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 7), owner, w_public, 200000, "seed", now).error == BankError::None);
    EXPECT(bank.opening_balance(mk(3, 8), owner, w_lender, 1000000, "seed", now).error == BankError::None);

    CountyDomains dom(bank);

    // 1. Gas Station partial fill & unused escrow refund
    const auto st = mk(4, 1), pump = mk(4, 2), veh = mk(4, 3);
    EXPECT(dom.register_fuel_station(st, owner, w_owner, w_escrow, 1000000, 10000, 200) == DomainError::None);
    EXPECT(dom.deliver_fuel(mk(5, 1), owner, st, w_supplier, 100, 10000, now) == DomainError::None);
    EXPECT(dom.start_pump(mk(5, 2), pump, st, driver, w_driver, veh, 20, now) == DomainError::None);
    EXPECT(dom.start_pump(mk(5, 3), pump, st, driver, w_driver, veh, 10, now) == DomainError::Busy);
    EXPECT(dom.dispense_pump(pump, 12500) == 12500); // 12.5 L out of 20 L
    EXPECT(dom.settle_pump(mk(5, 4), driver, pump, now) == DomainError::None);
    // 12.5 L * 200 cents = 2500 cents charged; 1500 refunded from 4000 escrow
    EXPECT(bank.wallet(w_driver)->balance_minor_units == 47500);
    EXPECT(dom.fuel_station(st)->stock_ml == 87500);

    // 2. Repair Shop + Warranty
    const auto shop = mk(6, 1), wo1 = mk(6, 2);
    EXPECT(dom.register_repair_shop(shop, owner, w_owner, w_warranty) == DomainError::None);
    EXPECT(dom.create_repair_order(wo1, shop, veh, driver, w_driver, RepairServiceKind::Brakes, 2, 24000, true) == DomainError::None);
    EXPECT(dom.approve_and_assign_bay(owner, wo1, 0) == DomainError::InsufficientStock);
    EXPECT(dom.restock_repair_parts(mk(6, 3), owner, shop, w_supplier, 5, 5000, now) == DomainError::None);
    EXPECT(dom.approve_and_assign_bay(owner, wo1, 0) == DomainError::None);
    EXPECT(dom.complete_repair_and_invoice(mk(6, 4), owner, wo1, now) == DomainError::None);
    EXPECT(dom.repair_order(wo1)->settled);
    EXPECT(bank.wallet(w_warranty)->balance_minor_units == 176000);

    // 3. Landlord + Real Estate (once-per-period rent, stale title rejected, lease preserved across sale)
    const auto prop = mk(7, 1), lease = mk(7, 2);
    EXPECT(dom.register_property(prop, owner, w_owner, 1500000, true) == DomainError::None);
    EXPECT(dom.sign_lease(mk(7, 3), prop, lease, tenant, w_tenant, w_escrow, 40000, 40000, now) == DomainError::None);
    EXPECT(dom.collect_rent(mk(7, 4), owner, prop, 1, now) == DomainError::None);
    EXPECT(dom.collect_rent(mk(7, 5), owner, prop, 1, now) == DomainError::Conflict);
    EXPECT(dom.list_property_for_sale(owner, prop, 3, broker, w_broker, 1500000, 500) == DomainError::None);
    EXPECT(dom.submit_property_escrow(mk(7, 6), prop, buyer, w_buyer, w_escrow, 1500000, now) == DomainError::None);
    EXPECT(dom.close_property_sale(mk(7, 7), broker, prop, 4, now) == DomainError::StaleRevision);
    EXPECT(dom.close_property_sale(mk(7, 7), broker, prop, 5, now) == DomainError::None);
    EXPECT(dom.property(prop)->deed_owner == buyer);
    EXPECT(dom.property(prop)->lease.active);
    EXPECT(bank.wallet(w_broker)->balance_minor_units == 75000);

    // 4. Contractor (failed inspection blocks milestone payout)
    const auto con = mk(8, 1), parcel = mk(8, 2);
    EXPECT(dom.accept_contractor_bid(mk(8, 3), con, owner, w_owner, client, w_client, w_escrow,
                                     parcel, "TPL_RetailStore", 10, 2, 50000, now) == DomainError::None);
    EXPECT(dom.advance_contract_phase(owner, con) == DomainError::InsufficientStock);
    EXPECT(dom.deliver_contract_materials(owner, con, 10) == DomainError::None);
    EXPECT(dom.advance_contract_phase(owner, con) == DomainError::None);
    EXPECT(dom.inspect_contract_work(reviewer, con, false, 2) == DomainError::None);
    EXPECT(dom.settle_contract_milestone(mk(8, 4), owner, con, now) == DomainError::PreconditionFailed);
    EXPECT(dom.inspect_contract_work(reviewer, con, true, 0) == DomainError::None);
    EXPECT(dom.settle_contract_milestone(mk(8, 4), owner, con, now) == DomainError::None);

    // 5. Clinic (consent + supply + no duplicate billing)
    const auto clinic = mk(9, 1), appt = mk(9, 2);
    EXPECT(dom.register_clinic(clinic, owner, w_owner, w_public, 2) == DomainError::None);
    EXPECT(dom.check_in_patient(appt, clinic, driver, w_driver, 0, 55, 10000, true, true) == DomainError::None);
    EXPECT(dom.complete_and_bill_visit(mk(9, 3), owner, appt, now) == DomainError::None);
    EXPECT(dom.appointment(appt)->patient_health_after == 85);
    EXPECT(dom.complete_and_bill_visit(mk(9, 4), owner, appt, now) == DomainError::Conflict);

    // 6. Warehouse + Policy + Agency Cases + Bank Loans + WorldStore Snapshot Restore
    const auto wh = mk(10, 1), man = mk(10, 2);
    EXPECT(dom.register_warehouse(wh, owner, w_owner, 100) == DomainError::None);
    EXPECT(dom.warehouse_receive(owner, wh, "item.lumber", 25) == DomainError::None);
    EXPECT(dom.dispatch_warehouse_manifest(mk(10, 3), owner, man, wh, client, w_client, parcel, "item.lumber", 10, 5000, now) == DomainError::None);
    EXPECT(dom.warehouse(wh)->bins.at("item.lumber") == 15);

    EXPECT(dom.run_restricted_production(parcel, true, true, 1) == DomainError::PolicyBlocked);
    dom.set_policy(WorldPolicyConfig{true, true, true});
    EXPECT(dom.run_restricted_production(parcel, true, false, 1) == DomainError::PreconditionFailed);
    EXPECT(dom.run_restricted_production(parcel, true, true, 3) == DomainError::None);
    EXPECT(dom.restricted_token_balance(parcel) == 3);

    const auto c_fbi = mk(11, 1), c_irs1 = mk(11, 2), c_irs2 = mk(11, 3);
    EXPECT(dom.open_agency_case(c_fbi, PublicAgencyKind::FBI, officer, shop, 0, 0, false) == DomainError::Unauthorized);
    EXPECT(dom.open_agency_case(c_fbi, PublicAgencyKind::FBI, officer, shop, 0, 0, true) == DomainError::None);
    EXPECT(dom.review_agency_case(officer, c_fbi, true) == DomainError::Unauthorized);
    EXPECT(dom.review_agency_case(reviewer, c_fbi, true) == DomainError::None);
    EXPECT(dom.open_agency_case(c_irs1, PublicAgencyKind::IRS, officer, shop, 2026, 4000, true) == DomainError::None);
    EXPECT(dom.open_agency_case(c_irs2, PublicAgencyKind::IRS, officer, shop, 2026, 4000, true) == DomainError::Conflict);

    const auto loan = mk(12, 1);
    EXPECT(dom.originate_loan(mk(12, 2), loan, owner, w_owner, w_lender, 100000, 1000, now) == DomainError::None);
    EXPECT(dom.loan(loan)->remaining_cents == 110000);
    EXPECT(dom.repay_loan(mk(12, 3), owner, loan, 110000, now) == DomainError::None);
    EXPECT(!dom.loan(loan)->active);

    ConstructionRegistry construction(bank);
    MemoryWorldStore store;
    EXPECT(store.commit_world(capture_world(bank, construction, now, 10, nullptr, &dom)));
    auto restored = restore_world(*store.load());
    EXPECT(restored.domains != nullptr);
    if (restored.domains) {
        EXPECT(restored.domains->property(prop)->deed_owner == buyer);
        EXPECT(restored.domains->restricted_token_balance(parcel) == 3);
        EXPECT(restored.domains->warehouse(wh)->bins.at("item.lumber") == 15);
    }
    EXPECT(bank.journal_balances_wallets());
}
}

int main() {
    test_checked_values_and_ids();
    test_population_is_bounded_deterministic_and_persistent();
    test_bank_authority_and_idempotency();
    test_dealership_settles_each_vehicle_once();
    test_tutorial_route_evidence_is_idempotent();
    test_memory_world_store_round_trip();
    test_business_stock_settlement_payroll_and_restore();
    test_each_business_activity_respects_finite_supplier_capacity();
    test_company_roles_withdraw_and_station_leases();
    test_specialized_county_domains_and_restore();
    if (failures) {
        std::cerr << failures << " assertion(s) failed\n";
        return 1;
    }
    std::cout << "CountySimCore: 10 test groups passed\n";
    return 0;
}
