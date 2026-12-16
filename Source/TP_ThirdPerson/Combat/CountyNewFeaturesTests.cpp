// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyInteractable.h"
#include "Combat/CountyIntroSaveGame.h"
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Combat/CountyTownHall.h"
#include "Combat/CountyWeaponWheelWidget.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "Sound/SoundWave.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	UWorld* CreatePhysicsFeatureTestWorld(const FName WorldName)
	{
		FWorldInitializationValues WorldInit;
		WorldInit.AllowAudioPlayback(false).RequiresHitProxies(false)
			.CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false)
			.ShouldSimulatePhysics(true).CreateFXSystem(false);
		const ERHIFeatureLevel::Type FeatureLevel =
			(GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
			? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
			: ERHIFeatureLevel::SM5;
		UWorld* TestWorld = UWorld::CreateWorld(
			EWorldType::Game, false, WorldName,
			GetTransientPackage(), true, FeatureLevel, &WorldInit);
		if (TestWorld && GEngine)
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
			TestWorld->InitializeActorsForPlay(FURL());
			TestWorld->GetWorldSettings()->NotifyBeginPlay();
		}
		return TestWorld;
	}

	void CleanupFeatureTestWorld(UWorld* TestWorld)
	{
		if (!TestWorld)
		{
			return;
		}
		TestWorld->EndPlay(EEndPlayReason::Quit);
		TestWorld->DestroyWorld(false);
		if (GEngine)
		{
			GEngine->DestroyWorldContext(TestWorld);
		}
		TestWorld->RemoveFromRoot();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyNewFeaturesIntegrationTest,
	"EnterpriseCounty.Gameplay.NewFeaturesIntegration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyNewFeaturesIntegrationTest::RunTest(const FString& Parameters)
{
	// 1. Verify all 7 EC 98.7 FM voiceover + music assets are present in Content.
	const TCHAR* AudioPaths[7] = {
		TEXT("/Game/County/Audio/Radio/EC987_Seg01.EC987_Seg01"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg02.EC987_Seg02"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg03.EC987_Seg03"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg04.EC987_Seg04"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg05.EC987_Seg05"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg06.EC987_Seg06"),
		TEXT("/Game/County/Audio/Radio/EC987_MusicLoop.EC987_MusicLoop")
	};
	for (const TCHAR* Path : AudioPaths)
	{
		USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path);
		TestNotNull(Path, Wave);
		TestTrue(TEXT("Audio asset has non-zero duration"), Wave && Wave->Duration > 15.0f);
	}

	// Ensure deterministic clean intro save state before testing persistence.
	const FString SaveSlot(UCountyIntroSaveGame::DefaultSlotName);
	if (UGameplayStatics::DoesSaveGameExist(SaveSlot, UCountyIntroSaveGame::DefaultUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlot, UCountyIntroSaveGame::DefaultUserIndex);
	}

	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyNewFeaturesTestWorld"));
	if (!TestNotNull(TEXT("Feature test world created"), TestWorld))
	{
		return false;
	}

	// 2. Radio Broadcast, Objective Gating & Town Hall Registration
	UCountyRadioBroadcastSubsystem* Radio = TestWorld->GetSubsystem<UCountyRadioBroadcastSubsystem>();
	TestNotNull(TEXT("Radio broadcast subsystem active"), Radio);
	if (Radio)
	{
		TestEqual(TEXT("Intro starts pending county boundary"),
			static_cast<uint8>(Radio->GetBroadcastState()),
			static_cast<uint8>(ECountyIntroBroadcastState::PendingBoundary));

		FText ObjText;
		FText RadioText;
		bool bTitle = false;
		float TitleOp = 0.0f;
		bool bCinematicBars = false;
		Radio->GetHUDDisplayState(ObjText, RadioText, bTitle, TitleOp, bCinematicBars);
		TestTrue(TEXT("Objective remains hidden before broadcast finishes or skips"), ObjText.IsEmpty());

		Radio->SkipIntroBroadcast();
		Radio->GetHUDDisplayState(ObjText, RadioText, bTitle, TitleOp, bCinematicBars);
		TestFalse(TEXT("Objective appears immediately after skip/finish"), ObjText.IsEmpty());
		TestTrue(TEXT("Objective instructs visiting Town Hall"),
			ObjText.ToString().Contains(TEXT("Town Hall")));
		TestTrue(TEXT("Intro completion saved persistently"),
			UGameplayStatics::DoesSaveGameExist(SaveSlot, UCountyIntroSaveGame::DefaultUserIndex));

		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACountyTownHall* TownHall = TestWorld->SpawnActor<ACountyTownHall>(
			ACountyTownHall::StaticClass(), UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation(),
			FRotator::ZeroRotator, SpawnParams);
		TestNotNull(TEXT("Town Hall reception spawned"), TownHall);
		if (TownHall)
		{
			TestFalse(TEXT("Resident not yet registered"), TownHall->IsResidentRegistered());
			const bool bRegOk = ICountyInteractable::Execute_Interact(TownHall, TownHall);
			TestTrue(TEXT("Town Hall interaction succeeds"), bRegOk);
			TestTrue(TEXT("Resident registration updates Town Hall"), TownHall->IsResidentRegistered());
			TestTrue(TEXT("Subsystem records registration"), Radio->IsResidentRegistered());
			TownHall->Destroy();
		}
	}

	// 3. Death Ragdoll & Police Dispatch Escalation on Non-Range Victim
	if (USkeletalMesh* HumanMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/SkeletalMeshes/SK_CountyHuman.SK_CountyHuman")))
	{
		UPhysicsAsset* PA = HumanMesh->GetPhysicsAsset();
		TestTrue(TEXT("SK_CountyHuman has articulated physics bodies for ragdoll"),
			PA && PA->SkeletalBodySetups.Num() > 0);
	}

	UCountyPoliceDispatchSubsystem* Police = TestWorld->GetSubsystem<UCountyPoliceDispatchSubsystem>();
	TestNotNull(TEXT("Police dispatch subsystem active"), Police);
	if (UClass* CharClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C")))
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATP_ThirdPersonCharacter* Citizen = TestWorld->SpawnActor<ATP_ThirdPersonCharacter>(
			CharClass, FVector(-23000.0f, 0.0f, 680.0f), FRotator::ZeroRotator, SpawnParams);
		ATP_ThirdPersonCharacter* Suspect = TestWorld->SpawnActor<ATP_ThirdPersonCharacter>(
			CharClass, FVector(-22600.0f, 0.0f, 680.0f), FRotator::ZeroRotator, SpawnParams);
		if (TestNotNull(TEXT("Citizen spawned"), Citizen) && TestNotNull(TEXT("Suspect spawned"), Suspect))
		{
			Citizen->DispatchBeginPlay();
			Suspect->DispatchBeginPlay();
			FCountyDamageEvent FatalHit;
			FatalHit.DamageAmount = 500;
			FatalHit.DamageInstigator = Suspect;
			Citizen->GetHealthComponent()->ApplyDamage(FatalHit);

			TestTrue(TEXT("Citizen died cleanly"), Citizen->GetHealthComponent()->IsDead());
			if (UCountyCharacterAppearanceComponent* AppComp = Citizen->GetAppearanceComponent())
			{
				if (USkeletalMeshComponent* VisMesh = AppComp->GetPresentationMesh())
				{
					TestTrue(TEXT("Killed citizen enters ragdoll physics simulation"),
						VisMesh->bPauseAnims && VisMesh->IsSimulatingPhysics());
				}
			}
			TestTrue(TEXT("Police dispatch raised wanted level on non-range kill"),
				Police && Police->GetWantedLevel() >= 1);
			TestTrue(TEXT("Police dispatch updated wanted HUD status text"),
				Police && Police->GetWantedStatusText().ToString().Contains(TEXT("SHERIFF")));

			Suspect->Destroy();
			Citizen->Destroy();
		}
	}

	// Clean up test save slot so the user still experiences the opening radio broadcast live!
	if (UGameplayStatics::DoesSaveGameExist(SaveSlot, UCountyIntroSaveGame::DefaultUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlot, UCountyIntroSaveGame::DefaultUserIndex);
	}

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

#endif
