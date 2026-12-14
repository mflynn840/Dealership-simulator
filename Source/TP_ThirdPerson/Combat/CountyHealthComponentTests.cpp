// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyHealthComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "Variant_Combat/Gameplay/CombatDummy.h"

#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyHealthComponentRulesTest,
	"EnterpriseCounty.Combat.Health.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyHealthComponentRulesTest::RunTest(const FString& Parameters)
{
	const ATP_ThirdPersonCharacter* PlayerDefaults = GetDefault<ATP_ThirdPersonCharacter>();
	TestNotNull(TEXT("The active player class has a health component"), PlayerDefaults ? PlayerDefaults->GetHealthComponent() : nullptr);
	TestFalse(TEXT("Player-versus-player damage is disabled by default"),
		PlayerDefaults && PlayerDefaults->GetHealthComponent()
			? PlayerDefaults->GetHealthComponent()->AllowsPlayerVersusPlayerDamage()
			: true);
	const ACombatDummy* DummyDefaults = GetDefault<ACombatDummy>();
	TestNotNull(TEXT("The existing combat target has the same health component"), DummyDefaults ? DummyDefaults->GetHealthComponent() : nullptr);

	AActor* Owner = NewObject<AActor>(GetTransientPackage(), NAME_None, RF_Transient);
	UCountyHealthComponent* Health = NewObject<UCountyHealthComponent>(Owner, NAME_None, RF_Transient);
	TestNotNull(TEXT("A transient test owner exists"), Owner);
	TestNotNull(TEXT("A reusable health component can be created"), Health);
	if (!Owner || !Health)
	{
		return false;
	}
	Owner->AddInstanceComponent(Health);

	TestEqual(TEXT("Health starts at the configured baseline"), Health->GetCurrentHealth(), 100);
	TestEqual(TEXT("Maximum health defaults to 100"), Health->GetMaximumHealth(), 100);
	TestEqual(TEXT("Normalized health starts full"), Health->GetNormalizedHealth(), 1.0f);

	FCountyDamageEvent Event;
	Event.DamageAmount = 35;
	Event.Category = ECountyDamageCategory::Projectile;
	Event.HitBone = TEXT("spine_02");
	TestTrue(TEXT("Positive authorized damage is accepted"), Health->ApplyDamage(Event));
	TestEqual(TEXT("Damage reduces current health"), Health->GetCurrentHealth(), 65);
	TestEqual(TEXT("Configured spine bones resolve to torso"), static_cast<uint8>(Health->ResolveHitRegion(TEXT("spine_02"))), static_cast<uint8>(ECountyCharacterHitRegion::Torso));
	TestEqual(TEXT("Head bones resolve to the head region"), static_cast<uint8>(Health->ResolveHitRegion(TEXT("head"))), static_cast<uint8>(ECountyCharacterHitRegion::Head));
	TestEqual(TEXT("Unknown bones safely resolve to torso"), static_cast<uint8>(Health->ResolveHitRegion(TEXT("unknown_bone"))), static_cast<uint8>(ECountyCharacterHitRegion::Torso));
	TestEqual(TEXT("Normalized health reflects damage"), Health->GetNormalizedHealth(), 0.65f);

	TestTrue(TEXT("Healing below maximum is accepted"), Health->ApplyHealing(20));
	TestEqual(TEXT("Healing restores the requested amount"), Health->GetCurrentHealth(), 85);
	TestTrue(TEXT("Healing clamps at maximum"), Health->ApplyHealing(100));
	TestEqual(TEXT("Health never exceeds maximum"), Health->GetCurrentHealth(), 100);
	TestFalse(TEXT("Healing at maximum produces no state change"), Health->ApplyHealing(1));

	Health->SetInvulnerable(true);
	TestFalse(TEXT("Invulnerability rejects damage"), Health->ApplyDamage(Event));
	TestEqual(TEXT("Rejected damage leaves health unchanged"), Health->GetCurrentHealth(), 100);
	Health->SetInvulnerable(false);

	Health->SetDamageResistance(ECountyDamageCategory::Projectile, 0.5f);
	TestTrue(TEXT("Configured resistance still permits damage"), Health->ApplyDamage(Event));
	TestEqual(TEXT("Projectile resistance scales and rounds integer damage"), Health->GetCurrentHealth(), 82);

	Event.DamageAmount = 1000;
	Event.HitBone = TEXT("head");
	TestTrue(TEXT("Lethal damage is accepted"), Health->ApplyDamage(Event));
	TestTrue(TEXT("Zero health is the dead state"), Health->IsDead());
	TestTrue(TEXT("The first fatal transition marks the death event fired"), Health->HasDeathEventFired());
	TestFalse(TEXT("Repeated damage cannot trigger another death transition"), Health->ApplyDamage(Event));
	TestEqual(TEXT("Health remains clamped at zero"), Health->GetCurrentHealth(), 0);
	TestFalse(TEXT("Healing does not revive a dead owner"), Health->ApplyHealing(100));

	TestTrue(TEXT("Reset starts a new life"), Health->ResetHealth());
	TestFalse(TEXT("Reset clears the dead state"), Health->IsDead());
	TestEqual(TEXT("Reset restores maximum health"), Health->GetCurrentHealth(), 100);
	return true;
}

#endif
