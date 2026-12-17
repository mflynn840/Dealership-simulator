// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatTarget.h"
#include "Combat/CountyProjectile.h"
#include "TP_ThirdPersonCharacter.h"
#include "Variant_Combat/Gameplay/CombatDummy.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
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
	TestFalse(TEXT("Restoring a checkpoint cannot revive an existing dead actor"), Health->RestoreSavedHealth(60));

	TestTrue(TEXT("Reset starts a new life"), Health->ResetHealth());
	TestFalse(TEXT("Reset clears the dead state"), Health->IsDead());
	TestEqual(TEXT("Reset restores maximum health"), Health->GetCurrentHealth(), 100);
	TestTrue(TEXT("Checkpoint restores exact living health"), Health->RestoreSavedHealth(60));
	TestEqual(TEXT("Checkpoint did not restore full health by default"), Health->GetCurrentHealth(), 60);
	TestFalse(TEXT("Checkpoint rejects a dead snapshot"), Health->RestoreSavedHealth(0));

	FWorldInitializationValues WorldInitialization;
	WorldInitialization.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(true).CreateFXSystem(false);
	const ERHIFeatureLevel::Type ActiveFeatureLevel =
		(GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
		? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
		: ERHIFeatureLevel::SM5;
	UWorld* TestWorld = UWorld::CreateWorld(
		EWorldType::Game, false, FName(TEXT("CountyCombatHealthRulesWorld")), GetTransientPackage(), true,
		ActiveFeatureLevel, &WorldInitialization);
	TestNotNull(TEXT("A game-type physics world is available for projectile collision regressions"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
	TestWorld->InitializeActorsForPlay(FURL());
	TestWorld->GetWorldSettings()->NotifyBeginPlay();

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyCombatTarget* Target = TestWorld->SpawnActor<ACountyCombatTarget>(
		ACountyCombatTarget::StaticClass(), FVector(0.0f, 0.0f, 45000.0f), FRotator::ZeroRotator, SpawnParameters);
	TestNotNull(TEXT("A real range target spawns in the physics world"), Target);
	if (Target)
	{
		UCountyHealthComponent* TargetHealth = Target->GetHealthComponent();
		UStaticMeshComponent* TargetCollision = Target->FindComponentByClass<UStaticMeshComponent>();
		TestNotNull(TEXT("The range target has its normal health component"), TargetHealth);
		TestNotNull(TEXT("The range target has a collision mesh for projectile impact"), TargetCollision);
		ACountyProjectile* TargetShot = TestWorld->SpawnActor<ACountyProjectile>(
			ACountyProjectile::StaticClass(), FVector(-500.0f, 0.0f, 45145.0f), FRotator::ZeroRotator, SpawnParameters);
		TestNotNull(TEXT("A standard projectile spawns for the range target"), TargetShot);
		if (TargetHealth && TargetCollision && TargetShot)
		{
			TargetShot->InitializeProjectile(
				nullptr, nullptr, nullptr, 35, 5000.0f, 0.35f, 0.0f, 2.0f, 30000.0f, FVector::ForwardVector);
			UProjectileMovementComponent* ProjectileMovement = TargetShot->FindComponentByClass<UProjectileMovementComponent>();
			USphereComponent* ProjectileCollision = TargetShot->FindComponentByClass<USphereComponent>();
			TestNotNull(TEXT("The shot uses Unreal's projectile movement component"), ProjectileMovement);
			TestNotNull(TEXT("The shot uses its swept sphere collision"), ProjectileCollision);
			TestTrue(TEXT("A standard projectile blocks the configured projectile channel"),
				ProjectileCollision && ProjectileCollision->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block);
			TestTrue(TEXT("The range target blocks the configured projectile channel"),
				TargetCollision->GetCollisionEnabled() != ECollisionEnabled::NoCollision
					&& TargetCollision->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block);
			if (ProjectileMovement)
			{
				ProjectileMovement->TickComponent(0.02f, LEVELTICK_All, nullptr);
			}
			TestEqual(TEXT("A swept projectile hit damages the range target"), TargetHealth->GetCurrentHealth(), 65);
		}
	}

	UClass* PlayerClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	TestNotNull(TEXT("The active player Blueprint is available for the lethal player regression"), PlayerClass);
	if (PlayerClass)
	{
		ATP_ThirdPersonCharacter* Player = TestWorld->SpawnActor<ATP_ThirdPersonCharacter>(
			PlayerClass, FVector(0.0f, 1000.0f, 50000.0f), FRotator::ZeroRotator, SpawnParameters);
		TestNotNull(TEXT("The active player Blueprint spawns for a death regression"), Player);
		if (Player)
		{
			Player->DispatchBeginPlay();
			UCountyCharacterAppearanceComponent* Appearance = Player->GetAppearanceComponent();
			UCountyHealthComponent* PlayerHealth = Player->GetHealthComponent();
			UCountyCombatLifeComponent* PlayerLife = Player->FindComponentByClass<UCountyCombatLifeComponent>();
			UCapsuleComponent* PlayerCapsule = Player->GetCapsuleComponent();
			TestNotNull(TEXT("The spawned player has its visible body presentation owner"), Appearance);
			if (Appearance)
			{
				TestTrue(TEXT("The player body and its runtime collision are initialized"), Appearance->ApplyPresetIndices(0, 0, 0, false));
				USkeletalMeshComponent* PresentationMesh = Appearance->GetPresentationMesh();
				TestNotNull(TEXT("The runtime player body mesh exists"), PresentationMesh);
				if (PresentationMesh)
				{
					TestEqual(TEXT("The skinned body blocks projectiles when asset hit bodies are available"),
						PresentationMesh->GetCollisionResponseToChannel(ECC_GameTraceChannel1), ECR_Block);
				}
			}
			TestEqual(TEXT("The movement capsule does not block projectiles"),
				PlayerCapsule ? PlayerCapsule->GetCollisionResponseToChannel(ECC_GameTraceChannel1) : ECR_Block, ECR_Ignore);
			TestNotNull(TEXT("The spawned player has its authoritative health component"), PlayerHealth);
			TestNotNull(TEXT("The spawned player has its death presentation component"), PlayerLife);
			if (PlayerHealth && PlayerLife)
			{
				PlayerLife->SetDevelopmentAutoRespawn(false);
				USkeletalMeshComponent* Body = UCountyCombatLifeComponent::FindBodyMesh(Player);
				const FVector Pelvis = Body ? Body->GetSocketLocation(TEXT("pelvis")) : Player->GetActorLocation();
				ACountyProjectile* PlayerShot = TestWorld->SpawnActor<ACountyProjectile>(
					ACountyProjectile::StaticClass(), Pelvis - FVector(300.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParameters);
				TestNotNull(TEXT("A lethal firearm projectile spawns for the player"), PlayerShot);
				if (PlayerShot)
				{
					PlayerShot->InitializeProjectile(
						nullptr, nullptr, nullptr, 1000, 5000.0f, 0.35f, 0.0f, 2.0f, 30000.0f, FVector::ForwardVector);
					if (UProjectileMovementComponent* ProjectileMovement = PlayerShot->FindComponentByClass<UProjectileMovementComponent>())
					{
						ProjectileMovement->TickComponent(0.02f, LEVELTICK_All, nullptr);
					}
				}
				TestTrue(TEXT("A swept lethal projectile impact kills the player"), PlayerHealth->IsDead());
				TestEqual(TEXT("Lethal damage enters the player death state"),
					static_cast<uint8>(PlayerLife->GetLifeState()), static_cast<uint8>(ECountyCombatLifeState::Dead));
				TestEqual(TEXT("Death disables player movement"), Player->GetCharacterMovement()->MovementMode, MOVE_None);
				TestEqual(TEXT("Death disables capsule collision"), Player->GetCapsuleComponent()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
			}
			Player->Destroy();
		}
	}
	TestWorld->EndPlay(EEndPlayReason::Quit);
	TestWorld->DestroyWorld(false);
	GEngine->DestroyWorldContext(TestWorld);
	TestWorld->RemoveFromRoot();
	return true;
}

#endif
