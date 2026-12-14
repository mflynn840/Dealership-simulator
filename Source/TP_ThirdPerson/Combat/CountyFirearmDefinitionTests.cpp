// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyFirearmDefinition.h"

#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyFirearmDefinitionsTest,
	"EnterpriseCounty.Combat.Firearm.Definitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyFirearmDefinitionsTest::RunTest(const FString& Parameters)
{
	static const TCHAR* AssetPaths[] = {
		TEXT("/Game/County/Combat/Weapons/DA_TrainingHandgun.DA_TrainingHandgun"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingShotgun.DA_TrainingShotgun"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingRifle.DA_TrainingRifle"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingScopedRifle.DA_TrainingScopedRifle"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingAutomaticRifle.DA_TrainingAutomaticRifle")};
	static const ECountyFirearmCategory ExpectedCategories[] = {
		ECountyFirearmCategory::Handgun,
		ECountyFirearmCategory::Shotgun,
		ECountyFirearmCategory::Rifle,
		ECountyFirearmCategory::ScopedRifle,
		ECountyFirearmCategory::AutomaticRifle};

	TSet<FName> DefinitionIds;
	TSet<uint8> Categories;
	TArray<UCountyFirearmDefinition*> Definitions;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(AssetPaths); ++Index)
	{
		UCountyFirearmDefinition* Definition = LoadObject<UCountyFirearmDefinition>(nullptr, AssetPaths[Index]);
		TestNotNull(FString::Printf(TEXT("Training firearm asset %d loads"), Index), Definition);
		if (!Definition)
		{
			continue;
		}

		Definitions.Add(Definition);
		TestTrue(FString::Printf(TEXT("Training firearm %s has a valid definition"), *Definition->GetName()),
			Definition->IsDefinitionValid());
		TestNotNull(FString::Printf(TEXT("Training firearm %s has a pickup mesh"), *Definition->GetName()), Definition->WorldMesh.Get());
		TestNotNull(FString::Printf(TEXT("Training firearm %s has an equipped mesh"), *Definition->GetName()), Definition->EquippedMesh.Get());
		TestTrue(FString::Printf(TEXT("Training firearm %s has valid pickup, aim and grip presentation"), *Definition->GetName()),
			Definition->HasValidPresentation());
		if (Definition->WorldMesh)
		{
			const FBox MeshBounds = Definition->WorldMesh->GetBoundingBox();
			TestTrue(FString::Printf(TEXT("Training firearm %s muzzle is on the forward-facing mesh"), *Definition->GetName()),
				Definition->MuzzleTransform.GetLocation().X > 0.0f
					&& MeshBounds.IsInsideOrOn(Definition->MuzzleTransform.GetLocation()));
			TestTrue(FString::Printf(TEXT("Training firearm %s hand contacts are on the mesh"), *Definition->GetName()),
				MeshBounds.IsInsideOrOn(Definition->RightHandGripTransform.GetLocation())
				&& (!Definition->bUseSupportHand || MeshBounds.IsInsideOrOn(Definition->LeftHandGripTransform.GetLocation())));
		}
		TestEqual(FString::Printf(TEXT("Training firearm %s has the intended category"), *Definition->GetName()),
			static_cast<uint8>(Definition->Category), static_cast<uint8>(ExpectedCategories[Index]));
		TestFalse(FString::Printf(TEXT("Training firearm %s has an identity"), *Definition->GetName()), Definition->DefinitionId.IsNone());
		TestTrue(FString::Printf(TEXT("Training firearm %s has positive capacity and damage"), *Definition->GetName()),
			Definition->MagazineCapacity > 0 && Definition->BaseDamage > 0);
		TestTrue(FString::Printf(TEXT("Training firearm %s uses simulated projectiles"), *Definition->GetName()),
			Definition->ProjectileSpeedCmPerSecond > 0.0f && Definition->ProjectileLifetimeSeconds > 0.0f);
		TestTrue(FString::Printf(TEXT("Training firearm %s can still damage past practical range"), *Definition->GetName()),
			Definition->GetDamageAtDistance(Definition->EffectiveRangeCm * 2.0f) > 0);
		TestTrue(FString::Printf(TEXT("Training firearm %s has finite surface feedback tuning"), *Definition->GetName()),
			Definition->SurfaceImpactEffects.Num() >= 8);
		TestTrue(FString::Printf(TEXT("Training firearm %s keeps its first-person grip within natural arm reach"), *Definition->GetName()),
			Definition->FirstPersonHipGripOffset.X >= 20.0f && Definition->FirstPersonHipGripOffset.X <= 50.0f
				&& Definition->FirstPersonHipGripOffset.Y > 0.0f
				&& Definition->FirstPersonHipGripOffset.Z < 0.0f);
		TestTrue(FString::Printf(TEXT("Training firearm %s aligns its first-person sight at a usable eye distance"), *Definition->GetName()),
			Definition->FirstPersonSightDistanceCm >= 40.0f && Definition->FirstPersonSightDistanceCm <= 150.0f);
		TestFalse(FString::Printf(TEXT("Training firearm %s has a unique id"), *Definition->GetName()),
			DefinitionIds.Contains(Definition->DefinitionId));
		DefinitionIds.Add(Definition->DefinitionId);
		Categories.Add(static_cast<uint8>(Definition->Category));
	}

	TestEqual(TEXT("All five fictional firearm categories have definitions"), Definitions.Num(), 5);
	TestEqual(TEXT("All five definitions use distinct categories"), Categories.Num(), 5);
	if (Definitions.Num() == 5)
	{
		const UCountyFirearmDefinition* Handgun = Definitions[0];
		const UCountyFirearmDefinition* Shotgun = Definitions[1];
		const UCountyFirearmDefinition* Rifle = Definitions[2];
		const UCountyFirearmDefinition* ScopedRifle = Definitions[3];
		const UCountyFirearmDefinition* AutomaticRifle = Definitions[4];
		TestEqual(TEXT("Shotgun tuning produces eight pellets"), Shotgun->ProjectilesPerShot, 8);
		TestTrue(TEXT("Shotgun has wider base spread than the rifle"), Shotgun->BaseSpreadDegrees > Rifle->BaseSpreadDegrees);
		TestTrue(TEXT("Scoped rifle magnifies its aimed view"), ScopedRifle->ScopeMagnification > 1.0f);
		TestTrue(TEXT("Scoped rifle fires at a deliberate cadence"), ScopedRifle->FireIntervalSeconds > Rifle->FireIntervalSeconds);
		TestTrue(TEXT("Automatic rifle supports more than one fire mode"), AutomaticRifle->AvailableFireModes.Num() > 1);
		TestTrue(TEXT("Aiming reduces handgun spread"),
			Handgun->GetSpreadDegrees(true, false, 0) < Handgun->GetSpreadDegrees(false, false, 0));
		TestTrue(TEXT("Sustained automatic fire increases spread"),
			AutomaticRifle->GetSpreadDegrees(false, false, 8) > AutomaticRifle->GetSpreadDegrees(false, false, 0));
	}

	return true;
}

#endif
