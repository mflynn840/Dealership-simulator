#include "CountySimCore/RuntimeContracts.h"
#include "CountySimCore/Types.h"

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <string_view>
#include <vector>

namespace {

using namespace county::sim;

int failures = 0;

void expect(bool condition, std::string_view expression, int line) {
    if (condition) return;
    std::cerr << "FAIL line " << line << ": " << expression << '\n';
    ++failures;
}

#define EXPECT(expression) expect(static_cast<bool>(expression), #expression, __LINE__)

EntityId id(std::string_view text) {
    const auto parsed = EntityId::parse(text);
    if (!parsed) std::abort();
    return *parsed;
}

void test_money_and_quantity() {
    const auto cent_amount = Money::from_minor_units(101);
    const auto tax = Money::tax_half_up(cent_amount, 500);
    EXPECT(tax && tax->minor_units() == 5);
    EXPECT(!Money::tax_half_up(Money::from_minor_units(-1), 500));
    EXPECT(!Money::tax_half_up(cent_amount, 10'001));
    EXPECT(!Money::checked_add(
        Money::from_minor_units(std::numeric_limits<std::int64_t>::max()),
        Money::from_minor_units(1)));
    EXPECT(!Money::checked_multiply(Money::from_minor_units(std::numeric_limits<std::int64_t>::min()), -1));

    const auto five = Quantity::make(5);
    const auto three = Quantity::make(3);
    EXPECT(five && three);
    EXPECT(!Quantity::make(-1));
    EXPECT(Quantity::checked_subtract(*five, *three)->units() == 2);
    EXPECT(!Quantity::checked_subtract(*three, *five));
    EXPECT(!Quantity::checked_add(
        *Quantity::make(std::numeric_limits<std::int64_t>::max()), *Quantity::make(1)));
}

void test_stable_ids_and_definitions() {
    constexpr std::string_view canonical = "8c2a5f0e-53c7-4f7e-9a21-0bcfda765432";
    const auto parsed = EntityId::parse(canonical);
    EXPECT(parsed && parsed->to_string() == canonical);
    EXPECT(!EntityId::parse("not-a-uuid"));
    EXPECT(!EntityId::parse("00000000-0000-0000-0000-000000000000-"));
    EXPECT(DefinitionId::parse("item.lumber").has_value());
    EXPECT(!DefinitionId::parse("Item.lumber"));
    EXPECT(!DefinitionId::parse("item..lumber"));
    EXPECT(!DefinitionId::parse("item"));
}

void test_command_idempotency() {
    CommandReceiptRegistry receipts;
    const auto command = id("11111111-1111-4111-8111-111111111111");
    const auto actor = id("22222222-2222-4222-8222-222222222222");
    PayloadFingerprint first{};
    first[0] = 0x7f;
    auto changed = first;
    changed[1] = 0x01;

    EXPECT(receipts.classify(command, actor, first) == ReceiptDecision::NewCommand);
    EXPECT(receipts.record({command, actor, first, 42}));
    for (int retry = 0; retry < 100; ++retry) {
        EXPECT(receipts.classify(command, actor, first) == ReceiptDecision::ReplayOriginal);
    }
    EXPECT(receipts.classify(command, actor, changed) == ReceiptDecision::IdempotencyConflict);
    EXPECT(receipts.classify(command, id("33333333-3333-4333-8333-333333333333"), first) ==
           ReceiptDecision::IdempotencyConflict);
    EXPECT(receipts.find(command)->committed_sequence == 42);
    EXPECT(receipts.classify(EntityId{}, actor, first) == ReceiptDecision::InvalidCommandId);
}

void test_expected_revisions() {
    const auto first = id("11111111-1111-4111-8111-111111111111");
    const auto second = id("22222222-2222-4222-8222-222222222222");
    const std::map<EntityId, Revision> current{{first, 4}, {second, 9}};
    EXPECT(revisions_match(current, {{first, 4}, {second, 9}}));
    EXPECT(!revisions_match(current, {{first, 3}}));
    EXPECT(!revisions_match(current, {{first, 4}, {second, 8}}));
    EXPECT(!revisions_match(current, {{second, 9}, {first, 4}}));
    EXPECT(!revisions_match(current, {{EntityId{}, 0}}));
}

void test_fake_clock_and_deterministic_schedule() {
    const auto zero = *SimTime::make(0);
    FakeClock clock(zero);
    EXPECT(clock.now().seconds() == 0);
    EXPECT(clock.advance_by(5));
    EXPECT(clock.now().seconds() == 5);
    EXPECT(!clock.advance_to(zero));
    EXPECT(!clock.advance_by(-1));

    const auto entity_a = id("11111111-1111-4111-8111-111111111111");
    const auto entity_b = id("22222222-2222-4222-8222-222222222222");
    const auto task_a = id("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
    const auto task_b = id("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb");
    const auto due = *SimTime::make(10);
    DeterministicScheduler scheduler;
    EXPECT(scheduler.schedule({due, 2, entity_a, task_a, 1}));
    EXPECT(scheduler.schedule({due, 1, entity_b, task_b, 1}));
    EXPECT(!scheduler.schedule({due, 0, entity_b, task_b, 2}));
    EXPECT(scheduler.take_due(*SimTime::make(9), 10).empty());
    const auto ready = scheduler.take_due(*SimTime::make(10), 1);
    EXPECT(ready.size() == 1 && ready.front().task_id == task_b);
    EXPECT(scheduler.take_due(*SimTime::make(10), 10).front().task_id == task_a);
    EXPECT(scheduler.size() == 0);
}

} // namespace

int main() {
    test_money_and_quantity();
    test_stable_ids_and_definitions();
    test_command_idempotency();
    test_expected_revisions();
    test_fake_clock_and_deterministic_schedule();
    if (failures != 0) {
        std::cerr << failures << " assertion(s) failed\n";
        return 1;
    }
    std::cout << "CountySimCore: 5 test groups passed\n";
    return 0;
}
