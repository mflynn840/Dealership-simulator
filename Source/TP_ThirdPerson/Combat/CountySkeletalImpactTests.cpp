// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyPoliceController.h"
#include "Combat/CountyProjectile.h"
#include "Components/SkeletalMeshComponent.h"
#include "Construction/CountyBusinessActors.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	void FireAtBody(UWorld& World, USkeletalMeshComponent& Body, const FVector& Direction, int32 Damage)
	{
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags = RF_Transient;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector Pelvis = Body.GetSocketLocation(TEXT("pelvis"));
		ACountyProjectile* Shot = World.SpawnActor<ACountyProjectile>(ACountyProjectile::StaticClass(),
			Pelvis - Direction * 250.0, Direction.Rotation(), Spawn);
		if (Shot)
		{
			Shot->InitializeProjectile(nullptr, nullptr, nullptr, Damage, 5000.0f, 0.35f, 0.0f, 2.0f,
				30000.0f, Direction);
			if (UProjectileMovementComponent* Movement = Shot->FindComponentByClass<UProjectileMovementComponent>())
			{
				Movement->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
				Movement->TickComponent(1.0f / 60.0f, LEVELTICK_All, nullptr);
			}
		}
	}

	void CheckFatalContact(FAutomationTestBase& Test, const UCountyHealthComponent& Health,
		const USkeletalMeshComponent& Body, const FVector& Direction)
	{
		Test.TestTrue(TEXT("A swept hit kills the victim through shared health"), Health.IsDead());
		const FCountyDamageEvent& Contact = Health.GetLastDeathEvent();
		Test.TestTrue(TEXT("Fatal damage identifies the visible collision body"), Contact.HitComponent == &Body);
		Test.TestTrue(TEXT("Fatal damage carries an authored body bone"), Body.GetBoneIndex(Contact.HitBone) != INDEX_NONE);
		Test.TestEqual(TEXT("The projectile retains its incoming direction"), Contact.HitDirection, Direction);
		Test.TestEqual(TEXT("The resolved surface is the character"), Contact.ImpactSurface, ECountyImpactSurface::Character);
		const double ImpactOffset = FVector::Distance(Contact.HitLocation, Body.GetSocketLocation(Contact.HitBone));
		Test.TestTrue(TEXT("The contact lands within the body near its resolved bone"), ImpactOffset <= 55.0);
		Test.TestTrue(TEXT("The same mesh immediately enters ragdoll physics"), Body.IsSimulatingPhysics());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountySkeletalImpactTest, "EnterpriseCounty.Combat.SkeletalImpact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountySkeletalImpactTest::RunTest(const FString& Parameters)
{
	FWorldInitializationValues Init;
	Init.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(true).CreateFXSystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("CountySkeletalImpactWorld"),
		GetTransientPackage(), true, ERHIFeatureLevel::SM5, &Init);
	if (!TestNotNull(TEXT("Isolated physics world"), World))
	{
		return false;
	}
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->GetWorldSettings()->NotifyBeginPlay();

	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags = RF_Transient;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Start(0.0, 0.0, 5000.0);
	ACountyCustomerNPC* Civilian = World->SpawnActor<ACountyCustomerNPC>(
		ACountyCustomerNPC::StaticClass(), Start, FRotator::ZeroRotator, Spawn);
	if (TestNotNull(TEXT("The civilian body is spawned"), Civilian))
	{
		USkeletalMeshComponent* Body = UCountyCombatLifeComponent::FindBodyMesh(Civilian);
		UCountyHealthComponent* Health = Civilian->GetHealthComponent();
		if (TestNotNull(TEXT("Civilian has a skeletal body"), Body) && TestNotNull(TEXT("Civilian has shared health"), Health))
		{
			FireAtBody(*World, *Body, FVector::ForwardVector, 20);
			const int32 Damage = Health->GetMaximumHealth() - Health->GetCurrentHealth();
			TestTrue(TEXT("One stationary impact applies one bounded damage event"), Damage > 0 && Damage <= 20);

			const FVector MovingStart = Civilian->GetActorLocation();
			Civilian->ConfigureCustomer(TEXT("Combat fixture"), TEXT("TestPlot"), MovingStart + FVector(600.0, 0.0, 0.0),
				MovingStart + FVector(0.0, 600.0, 0.0), 10000);
			World->Tick(LEVELTICK_All, 1.0f / 30.0f);
			TestTrue(TEXT("The civilian moved before the side impact"), Civilian->GetActorLocation() != MovingStart);
			FireAtBody(*World, *Body, FVector::RightVector, 1000);
			CheckFatalContact(*this, *Health, *Body, FVector::RightVector);
			TestTrue(TEXT("Civilian stops its business interactions"), Civilian->IsDeceased());
			TestFalse(TEXT("Civilian cannot take another damage event after death"),
				Health->ApplyDamage(Health->GetLastDeathEvent()));
		}
	}

	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	ATP_ThirdPersonCharacter* Officer = CharacterClass
		? World->SpawnActor<ATP_ThirdPersonCharacter>(CharacterClass, Start + FVector(0.0, 1000.0, 100.0),
			FRotator::ZeroRotator, Spawn)
		: nullptr;
	ACountyPoliceController* Police = World->SpawnActor<ACountyPoliceController>(
		ACountyPoliceController::StaticClass(), Start, FRotator::ZeroRotator, Spawn);
	if (TestNotNull(TEXT("The officer character is available"), Officer)
		&& TestNotNull(TEXT("The officer uses the county police controller"), Police))
	{
		Police->Possess(Officer);
		if (USkeletalMeshComponent* Body = UCountyCombatLifeComponent::FindBodyMesh(Officer))
		{
			FireAtBody(*World, *Body, FVector::ForwardVector, 1000);
			CheckFatalContact(*this, *Officer->GetHealthComponent(), *Body, FVector::ForwardVector);
			TestFalse(TEXT("Police decision updates stop on death"), Police->IsActorTickEnabled());
			TestEqual(TEXT("Officer movement stops on death"),
				Officer->GetCharacterMovement()->MovementMode, MOVE_None);
		}
		else
		{
			AddError(TEXT("Officer has no visible collision body."));
		}
	}

	UCountyCombatSubsystem* Combat = World->GetSubsystem<UCountyCombatSubsystem>();
	if (TestNotNull(TEXT("Combat subsystem persists identified NPC deaths"), Combat))
	{
		const FName SavedId(TEXT("employee.EMP-TEST-SAVED"));
		Combat->RestoreDeceasedNpcIds({SavedId, SavedId, NAME_None});
		TArray<FName> Identifiers;
		Combat->CaptureDeceasedNpcIds(Identifiers);
		TestEqual(TEXT("Dead NPC snapshots include each stable ID once"), Identifiers.Num(), 1);
		TestTrue(TEXT("The saved employee ID survives a checkpoint roundtrip"), Identifiers.Contains(SavedId));

		ACountyEmployeeCharacter* Employee = World->SpawnActor<ACountyEmployeeCharacter>(
			ACountyEmployeeCharacter::StaticClass(), Start + FVector(0.0, 1500.0, 0.0), FRotator::ZeroRotator, Spawn);
		if (TestNotNull(TEXT("Persistent employee is reconstructed after checkpoint load"), Employee))
		{
			FCountyEmployeeRecord Record;
			Record.EmployeeId = TEXT("EMP-TEST-SAVED");
			Employee->ConfigureEmployee(Record, Employee->GetActorLocation(), Employee->GetActorLocation());
			TestTrue(TEXT("A reconstructed employee restores the recorded dead state"), Employee->IsDeceased());
			const FCountyDamageEvent& Restored = Employee->GetHealthComponent()->GetLastDeathEvent();
			TestTrue(TEXT("Checkpoint restoration is distinguishable from a new damage event"), Restored.bRestoredFromSave);
			TestEqual(TEXT("Checkpoint restoration applies no new damage event"), Restored.AppliedDamage, 0);
		}
	}

	World->EndPlay(EEndPlayReason::Quit);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	World->RemoveFromRoot();
	return !HasAnyErrors();
}

#endif
