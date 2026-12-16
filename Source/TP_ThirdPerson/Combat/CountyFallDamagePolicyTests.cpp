// Copyright Epic Games, Inc. All Rights Reserved.

// Fall-damage policy and incident-seam regressions: safe/damaging/lethal
// boundaries, pure-policy determinism, training-range exclusion, and
// incident deduplication (Stage D + Stage F seams).

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyFallDamagePolicy.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyCombatTarget.h"
#include "Combat/CountyTrainingRange.h"
#include "Combat/CountyIncidentProbe.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "Misc/AutomationTest.h"

namespace
{
	UWorld* CreateTransientIncidentWorld(const FName WorldName)
	{
		FWorldInitializationValues WorldInitialization;
		WorldInitialization.AllowAudioPlayback(false).RequiresHitProxies(false)
			.CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false)
			.ShouldSimulatePhysics(false).CreateFXSystem(false);
		const ERHIFeatureLevel::Type ActiveFeatureLevel =
			(GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
			? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
			: ERHIFeatureLevel::SM5;
		UWorld* TestWorld = UWorld::CreateWorld(
			EWorldType::Game, false, WorldName,
			GetTransientPackage(), true, ActiveFeatureLevel, &WorldInitialization);
		if (TestWorld && GEngine)
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
			TestWorld->InitializeActorsForPlay(FURL());
		}
		return TestWorld;
	}
} // namespace


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFallDamagePolicyTest,
	"EnterpriseCounty.Combat.Health.FallDamagePolicy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFallDamagePolicyTest::RunTest(const FString& Parameters)
{
	const FCountyFallDamagePolicy Policy;

	// Safe band: no damage.
	float Damage = 0.0f;
	TestFalse(TEXT("Slow landing is safe"), Policy.ComputeDamage(400.0f, Damage));
	TestFalse(TEXT("Safe threshold is safe"), Policy.ComputeDamage(900.0f, Damage));

	// Just above the safe threshold: at least the minimum damage.
	TestTrue(TEXT("Just above safe threshold damages"),
		Policy.ComputeDamage(900.0f + 1.0f, Damage));
	TestTrue(TEXT("Threshold damage is positive"), Damage > 0.0f);
	TestTrue(TEXT("Threshold damage is small"), Damage < 30.0f);

	// Mid-span scaling is between the band endpoints.
	float MidDamage = 0.0f;
	const float MidSpeed = (900.0f + 2400.0f) / 2.0f;
	TestTrue(TEXT("Mid-span landing damages"), Policy.ComputeDamage(MidSpeed, MidDamage));
	TestTrue(TEXT("Mid-span damage exceeds minimum"), MidDamage > 15.0f);
	TestTrue(TEXT("Mid-span damage below lethal"), MidDamage < 100.0f);

	// Lethal boundary and beyond: clamped.
	TestTrue(TEXT("Lethal threshold damages"), Policy.ComputeDamage(2400.0f, Damage));
	TestEqual(TEXT("Lethal threshold damage"), Damage, 100.0f);
	TestTrue(TEXT("Above lethal still damages"), Policy.ComputeDamage(5000.0f, Damage));
	TestEqual(TEXT("Above lethal clamps"), Damage, 100.0f);

	// Determinism: identical inputs produce identical outputs.
	float First = 0.0f;
	float Second = 0.0f;
	Policy.ComputeDamage(1200.0f, First);
	Policy.ComputeDamage(1200.0f, Second);
	TestEqual(TEXT("Policy is deterministic"), First, Second);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyIncidentRangeExclusionTest,
	"EnterpriseCounty.Combat.Incidents.RangeExclusion",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyIncidentRangeExclusionTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreateTransientIncidentWorld(TEXT("CountyIncidentTestWorld"));
	TestNotNull(TEXT("A transient incident test world is available"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	UCountyCombatSubsystem* Combat = TestWorld->GetSubsystem<UCountyCombatSubsystem>();
	TestNotNull(TEXT("Combat subsystem exists"), Combat);
	if (!Combat)
	{
		return false;
	}

	UCountyDelegateProbe* Probe = NewObject<UCountyDelegateProbe>(TestWorld);
	Combat->OnIncidentReported.AddDynamic(Probe, &UCountyDelegateProbe::OnIncident);
	const auto Count = [&Probe]() { return Probe->Count; };

	// A plain actor victim produces exactly one incident for a source event.
	AActor* PlainVictim = TestWorld->SpawnActor<AActor>(AActor::StaticClass());
	TestNotNull(TEXT("Plain victim spawned"), PlainVictim);
	Combat->ReportInjuryIncident(PlainVictim, nullptr, FVector::ZeroVector, TEXT("evt-1"));
	TestEqual(TEXT("Plain victim produces one incident"), Count(), 1);
	Combat->ReportInjuryIncident(PlainVictim, nullptr, FVector::ZeroVector, TEXT("evt-1"));
	Combat->ReportInjuryIncident(PlainVictim, nullptr, FVector::ZeroVector, TEXT("evt-1"));
	TestEqual(TEXT("Repeated source events deduplicate"), Count(), 1);

	// A different source event id is a distinct incident.
	Combat->ReportInjuryIncident(PlainVictim, nullptr, FVector::ZeroVector, TEXT("evt-2"));
	TestEqual(TEXT("Distinct source events are distinct incidents"), Count(), 2);

	// A combat target (range fixture) never produces incidents.
	ACountyCombatTarget* RangeTarget = TestWorld->SpawnActor<ACountyCombatTarget>();
	TestNotNull(TEXT("Range target spawned"), RangeTarget);
	Combat->ReportInjuryIncident(RangeTarget, nullptr, FVector::ZeroVector, TEXT("evt-3"));
	TestEqual(TEXT("Range target produces no incident"), Count(), 2);

	// A missing victim never produces anything.
	Combat->ReportInjuryIncident(nullptr, nullptr, FVector::ZeroVector, TEXT("evt-4"));
	TestEqual(TEXT("Null victim ignored"), Count(), 2);

	TestWorld->EndPlay(EEndPlayReason::Quit);
	TestWorld->DestroyWorld(false);
	if (GEngine)
	{
		GEngine->DestroyWorldContext(TestWorld);
	}
	TestWorld->RemoveFromRoot();

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
