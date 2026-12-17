#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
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
    test_tutorial_route_evidence_is_idempotent();
    test_memory_world_store_round_trip();
    if (failures) {
        std::cerr << failures << " assertion(s) failed\n";
        return 1;
    }
    std::cout << "CountySimCore: 4 test groups passed\n";
    return 0;
}
