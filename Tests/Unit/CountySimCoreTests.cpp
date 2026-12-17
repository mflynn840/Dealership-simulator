#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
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
    TutorialTourController tour(TutorialRoute::short_route());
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
}

int main() {
    test_checked_values_and_ids();
    test_bank_authority_and_idempotency();
    test_dealership_settles_each_vehicle_once();
    test_tutorial_route_evidence_is_idempotent();
    test_memory_world_store_round_trip();
    test_business_stock_settlement_payroll_and_restore();
    test_each_business_activity_respects_finite_supplier_capacity();
    if (failures) {
        std::cerr << failures << " assertion(s) failed\n";
        return 1;
    }
    std::cout << "CountySimCore: 5 test groups passed\n";
    return 0;
}
