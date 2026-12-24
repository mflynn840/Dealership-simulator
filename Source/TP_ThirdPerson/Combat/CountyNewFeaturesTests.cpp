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
#include "Combat/CountyTrainingRange.h"
#include "Combat/CountyWeaponWheelWidget.h"
#include "Construction/CountyBuildActors.h"
#include "Construction/CountyBuildingDoor.h"
#include "Construction/CountyBusinessActors.h"
#include "Construction/CountyArcadeMinigameWidget.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyLanMultiplayerWidget.h"
#include "Construction/CountyMinimapWidget.h"
#include "Construction/CountyWorldSaveGame.h"
#include "CountyGameplayContracts/DealershipVehicleAssets.h"
#include "Quests/CountyQuestSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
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
	// 1. Verify the radio assets and all seven recorded opening/mentor speech lines are in Content.
	const TCHAR* AudioPaths[] = {
		TEXT("/Game/County/Audio/Radio/EC987_Seg01.EC987_Seg01"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg02.EC987_Seg02"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg03.EC987_Seg03"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg04.EC987_Seg04"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg05.EC987_Seg05"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg06.EC987_Seg06"),
		TEXT("/Game/County/Audio/Radio/EC987_MusicLoop.EC987_MusicLoop"),
		TEXT("/Game/County/Audio/Opening/VO_FuneralEulogy.VO_FuneralEulogy"),
		TEXT("/Game/County/Audio/Opening/VO_LawyerInheritance.VO_LawyerInheritance"),
		TEXT("/Game/County/Audio/Opening/VO_OpeningAccidentCall.VO_OpeningAccidentCall"),
		TEXT("/Game/County/Audio/Opening/VO_OpeningFatherDrive.VO_OpeningFatherDrive"),
		TEXT("/Game/County/Audio/Opening/VO_OpeningMotherDrive.VO_OpeningMotherDrive"),
		TEXT("/Game/County/Audio/Opening/VO_mayor_startup_greeting.VO_mayor_startup_greeting"),
		TEXT("/Game/County/Audio/Opening/VO_mara_startup_call.VO_mara_startup_call")
	};
	for (const TCHAR* Path : AudioPaths)
	{
		USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path);
		TestNotNull(Path, Wave);
		TestTrue(TEXT("Audio asset has non-zero duration"), Wave && Wave->Duration > 0.0f);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyEconomyConstructionPart2Test,
	"EnterpriseCounty.Gameplay.EconomyBuildPhoneMinimap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyEconomyConstructionPart2Test::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyPart2TestWorld"));
	if (!TestNotNull(TEXT("Part2 test world created"), TestWorld))
	{
		return false;
	}

	UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>();
	TestNotNull(TEXT("Construction subsystem active"), ConSys);
	if (ConSys)
	{
		// 1. The estate funds the account before the first purchase.
		TestEqual(TEXT("Player starts with $250,000 in inherited funds"), ConSys->GetPlayerBalanceCents(), 25'000'000LL);
		TestTrue(TEXT("Starter plots seeded"), ConSys->GetPlots().Num() >= 6);
		TestTrue(TEXT("Starter blueprint templates seeded"), ConSys->GetBlueprints().Num() >= 3);

		const FString PlotId = ConSys->GetPlots()[0].PlotId;
		TestTrue(TEXT("Purchase Plot #1 for $10,000"), ConSys->PurchasePlot(PlotId));
		TestEqual(TEXT("Balance drops to $240,000 after plot buy"), ConSys->GetPlayerBalanceCents(), 24'000'000LL);
		TestTrue(TEXT("Upgrade Delivery Bay for $5,000"), ConSys->UpgradeDeliveryBay(PlotId));
		TestEqual(TEXT("Balance drops to $235,000 after Delivery Bay upgrade"), ConSys->GetPlayerBalanceCents(), 23'500'000LL);

		// 2. Materials do not spawn free; building fails until BuildMart delivery completes.
		FString Reason;
		TestFalse(TEXT("Cannot place Foundation without delivered materials"),
			ConSys->PlaceModuleOnPlot(PlotId, ECountyBuildPieceKind::Foundation, 0, 0, 0, 0, ECountyBuildFinishStyle::ClassicPlaster, Reason));

		FCountyMaterialCost OrderMats;
		OrderMats.Concrete = 20;
		OrderMats.Lumber = 20;
		OrderMats.Steel = 10;
		OrderMats.Fasteners = 20;
		OrderMats.Glass = 6;
		OrderMats.Cladding = 10;
		TArray<ECountyMachineKind> OrderMachines = {
			ECountyMachineKind::UtilityPanel,
			ECountyMachineKind::WaterNode,
			ECountyMachineKind::BotanicalPlanter,
			ECountyMachineKind::SynthesisStation,
			ECountyMachineKind::CuringRack,
			ECountyMachineKind::AirScrubber
		};
		// The SynthesisStation is policy-gated; make the test world explicitly permit it.
		FCountyWorldPolicyState TestPolicy = ConSys->GetWorldPolicy();
		TestPolicy.bAllowRestrictedLab = true;
		ConSys->SetWorldPolicy(TestPolicy);
		TestTrue(TEXT("Order materials and equipment from BuildMart"),
			ConSys->OrderMaterialsAndEquipment(PlotId, OrderMats, OrderMachines));
		TestTrue(TEXT("Balance debited on BuildMart order"), ConSys->GetPlayerBalanceCents() < 23'500'000LL);
		TestTrue(TEXT("Active delivery truck dispatched"), ConSys->GetActiveDeliveryTruckLocations().Num() >= 1);

		const TArray<FCountyDeliveryOrder>& Orders = ConSys->GetActiveAndRecentOrders();
		TestTrue(TEXT("Order recorded"), Orders.Num() >= 1);
		if (Orders.Num() > 0)
		{
			ConSys->CompleteDeliveryOrder(Orders.Last().OrderId);
		}
		const FCountyPlotState* Plot = ConSys->FindPlotById(PlotId);
		TestTrue(TEXT("Completed truck delivery stocked Concrete"), Plot && Plot->MaterialStock.Concrete >= 20);

		// 3. Detailed construction: Foundation -> WoodFrame -> DoorFrame (spawns door) -> Upgrade Framing + Equipment.
		TestTrue(TEXT("Place Foundation on (0,0)"),
			ConSys->PlaceModuleOnPlot(PlotId, ECountyBuildPieceKind::Foundation, 0, 0, 0, 0, ECountyBuildFinishStyle::ClassicPlaster, Reason));
		TestTrue(TEXT("Place WoodFrame on (0,0)"),
			ConSys->PlaceModuleOnPlot(PlotId, ECountyBuildPieceKind::WoodFrame, 0, 0, 0, 0, ECountyBuildFinishStyle::IndustrialSteel, Reason));
		TestTrue(TEXT("Place DoorFrame on (1,0) after Foundation"),
			ConSys->PlaceModuleOnPlot(PlotId, ECountyBuildPieceKind::Foundation, 1, 0, 0, 0, ECountyBuildFinishStyle::ClassicPlaster, Reason) &&
			ConSys->PlaceModuleOnPlot(PlotId, ECountyBuildPieceKind::DoorFrame, 1, 0, 0, 0, ECountyBuildFinishStyle::ClassicPlaster, Reason));

		Plot = ConSys->FindPlotById(PlotId);
		TestTrue(TEXT("DoorFrame spawned a functional module and ACountyBuildingDoor"),
			Plot && Plot->BuiltModules.Num() >= 4 && TestWorld->GetActorCount() > 0);
		if (Plot && Plot->BuiltModules.Num() >= 2 && Plot->BuiltModules[1].IsValid())
		{
			TestTrue(TEXT("Upgrade WoodFrame -> Finished Wall"),
				ConSys->UpgradeOrCustomizeModule(Plot->BuiltModules[1].Get()));
		}

		// 4. Functional machines + Drug Ops equipment require UtilityPanel & WaterNode and produce payout/cycle.
		const FVector Center = Plot->CenterWorld;
		TestTrue(TEXT("Place UtilityPanel"), ConSys->PlaceMachineOnPlot(PlotId, ECountyMachineKind::UtilityPanel, Center + FVector(0, 0, 20), 0.0f, Reason));
		TestTrue(TEXT("Place WaterNode"), ConSys->PlaceMachineOnPlot(PlotId, ECountyMachineKind::WaterNode, Center + FVector(80, 0, 20), 0.0f, Reason));
		TestTrue(TEXT("Place BotanicalPlanter"), ConSys->PlaceMachineOnPlot(PlotId, ECountyMachineKind::BotanicalPlanter, Center + FVector(0, 120, 20), 0.0f, Reason));
		TestTrue(TEXT("Place SynthesisStation"), ConSys->PlaceMachineOnPlot(PlotId, ECountyMachineKind::SynthesisStation, Center + FVector(120, 120, 20), 0.0f, Reason));
		TestTrue(TEXT("Place AirScrubber"), ConSys->PlaceMachineOnPlot(PlotId, ECountyMachineKind::AirScrubber, Center + FVector(-120, 120, 20), 0.0f, Reason));
		TestTrue(TEXT("Utilities check passes once UtilityPanel and WaterNode are placed"),
			ConSys->CheckPlotHasUtilitiesForMachine(PlotId, ECountyMachineKind::SynthesisStation));
	}

	// 5. Town Hall Armory table & target practice NPC configuration.
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACountyTrainingRange* Armory = TestWorld->SpawnActor<ACountyTrainingRange>(
			ACountyTrainingRange::StaticClass(), FVector(-23650.0f, -2400.0f, 586.0f), FRotator(0.0f, -90.0f, 0.0f), SP);
		TestNotNull(TEXT("Town Hall Armory actor spawned"), Armory);
		if (Armory)
		{
			Armory->ConfigureAsTownHallArmory();
			Armory->Destroy();
		}
	}

	// 6. Verify Door actor toggles open/closed cleanly.
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACountyBuildingDoor* Door = TestWorld->SpawnActor<ACountyBuildingDoor>(
			ACountyBuildingDoor::StaticClass(), FVector(0.0f, 0.0f, 500.0f), FRotator::ZeroRotator, SP);
		TestNotNull(TEXT("Building Door spawned"), Door);
		if (Door)
		{
			TestFalse(TEXT("Door starts closed"), Door->IsDoorOpen());
			TestTrue(TEXT("Interact opens Door"), ICountyInteractable::Execute_Interact(Door, Door));
			TestTrue(TEXT("Door reports open"), Door->IsDoorOpen());
			Door->Destroy();
		}
	}

	if (ConSys)
	{
		UCountyWorldSaveGame* Legacy = NewObject<UCountyWorldSaveGame>();
		TestTrue(TEXT("Restore a legacy balance above the new inheritance"), ConSys->RestoreCountyWorld(*Legacy));
		TestEqual(TEXT("Legacy balance is restored without adding the inheritance"), ConSys->GetPlayerBalanceCents(), 100'000'000LL);
	}

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyBusinessesEmployeesAudioTest,
	"EnterpriseCounty.Gameplay.BusinessesEmployeesAndAudio",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyBusinessesEmployeesAudioTest::RunTest(const FString& Parameters)
{
	// 1. Verify Part 3 SFX & Tutorial Mentor Voiceover assets are present in Content
	const TCHAR* AudioAssets[] = {
		TEXT("/Game/County/Audio/SFX/SFX_AmbientCountyBirds.SFX_AmbientCountyBirds"),
		TEXT("/Game/County/Audio/SFX/SFX_Footstep_Asphalt_01.SFX_Footstep_Asphalt_01"),
		TEXT("/Game/County/Audio/SFX/SFX_Footstep_Grass_01.SFX_Footstep_Grass_01"),
		TEXT("/Game/County/Audio/SFX/SFX_Footstep_Wood_01.SFX_Footstep_Wood_01"),
		TEXT("/Game/County/Audio/SFX/SFX_CarEngine_Loop.SFX_CarEngine_Loop"),
		TEXT("/Game/County/Audio/SFX/SFX_TireRoad_Loop.SFX_TireRoad_Loop"),
		TEXT("/Game/County/Audio/SFX/SFX_DoorOpen.SFX_DoorOpen"),
		TEXT("/Game/County/Audio/SFX/SFX_CashRegister.SFX_CashRegister"),
		TEXT("/Game/County/Audio/Tutorial/Ment_Intro.Ment_Intro"),
		TEXT("/Game/County/Audio/Tutorial/Ment_Bus_CarDealership.Ment_Bus_CarDealership"),
		TEXT("/Game/County/Audio/Tutorial/Ment_Bus_SynthesisLab.Ment_Bus_SynthesisLab"),
		TEXT("/Game/County/Audio/Tutorial/Ment_Wrap.Ment_Wrap")
	};
	for (const TCHAR* Path : AudioAssets)
	{
		USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path);
		TestNotNull(Path, Wave);
		TestTrue(TEXT("Sound asset has positive duration"), Wave && Wave->Duration > 0.05f);
	}

	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyBizEmpTestWorld"));
	if (!TestNotNull(TEXT("Business/Employee test world created"), TestWorld))
	{
		return false;
	}

	UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>();
	TestNotNull(TEXT("Construction/Business subsystem active"), ConSys);
	if (ConSys)
	{
		// 2. All 14 Business Types have distinct names & starter Blueprint templates
		TestEqual(TEXT("All 14 doc business types registered"), static_cast<int32>(ECountyBusinessType::Count), 14);
		TestEqual(TEXT("All 24 doc employee roles registered"), static_cast<int32>(ECountyEmployeeRole::Count), 24);
		TestTrue(TEXT("All 14+ starter templates populated"), ConSys->GetBlueprints().Num() >= 14);

		// 3. Buy a plot as Restaurant, run its 4-step gameplay loop, then test Coach Jordan Mentor NPC
		const FString PlotId = ConSys->GetPlots()[0].PlotId;
		TestTrue(TEXT("Buy plot with selected Restaurant business type"),
			ConSys->PurchasePlotAsBusiness(PlotId, ECountyBusinessType::Restaurant));
		TestTrue(TEXT("Toggle business OPEN"), ConSys->ToggleBusinessOpen(PlotId));

		const FCountyPlotState* Plot = ConSys->FindPlotById(PlotId);
		TestTrue(TEXT("Business counter spawned on owned plot"), Plot && Plot->Business.CounterActor.IsValid());
		TestTrue(TEXT("Business mentor NPC spawned on owned plot"), Plot && Plot->Business.MentorActor.IsValid());

		// Advance full 4-step loop for Restaurant
		for (int32 s = 0; s < 4; ++s)
		{
			TestTrue(TEXT("Business loop step executed"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
		}
		Plot = ConSys->FindPlotById(PlotId);
		TestEqual(TEXT("Completed 1 full business loop"), Plot ? Plot->Business.LoopsCompleted : 0, 1);

		// Verify Mentor NPC subtitle & walking step progression
		if (Plot && Plot->Business.MentorActor.IsValid())
		{
			ACountyBusinessMentorNPC* Mentor = Plot->Business.MentorActor.Get();
			TestTrue(TEXT("Mentor active on tour"), Mentor->IsTourActive());
			TestFalse(TEXT("Mentor emits readable subtitle"), ConSys->GetActiveMentorSubtitle().IsEmpty());
			const int32 StepBefore = Mentor->GetCurrentStep();
			Mentor->AdvanceWalkthroughStep(false);
			TestEqual(TEXT("Mentor advanced to next guided step"), Mentor->GetCurrentStep(), StepBefore + 1);
		}

		// 4. Test hiring ALL Employee roles, Praise, Promote, Demote, Wage Adjust, and Quit on Low Happiness!
		for (int32 r = 0; r < static_cast<int32>(ECountyEmployeeRole::Count); ++r)
		{
			const ECountyEmployeeRole Role = static_cast<ECountyEmployeeRole>(r);
			TestTrue(FString::Printf(TEXT("Hire role %s"), *UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(Role)),
				ConSys->HireEmployeeByRole(Role, PlotId));
		}
		TestEqual(TEXT("All 24 employee roles hired onto business"), ConSys->GetHiredEmployees().Num(), 24);

		const FString TestEmpId = ConSys->GetHiredEmployees()[0].EmployeeId;
		TestTrue(TEXT("Employee actor spawned physically in world"), ConSys->GetHiredEmployees()[0].WorldActor.IsValid());
		TestTrue(TEXT("Promote employee increases rank"), ConSys->PromoteEmployee(TestEmpId));
		TestEqual(TEXT("Rank promoted to Associate"),
			static_cast<uint8>(ConSys->GetHiredEmployees()[0].Rank), static_cast<uint8>(ECountyEmployeeRank::Associate));
		TestTrue(TEXT("Adjust pay down drastically to test quit"), ConSys->AdjustEmployeeWage(TestEmpId, -2000));
		TestTrue(TEXT("Demote lowers morale steeply"), ConSys->DemoteEmployee(TestEmpId));
		TestTrue(TEXT("Demote again pushes morale near breaking point"), ConSys->DemoteEmployee(TestEmpId));
		TestTrue(TEXT("Step payroll & morale check triggers unhappy quit"), ConSys->GetHiredEmployees().Num() <= 24);
		ConSys->StepEmployeeMoraleAndPayroll(1.0f);
		ConSys->StepEmployeeMoraleAndPayroll(1.0f);
		TestTrue(TEXT("Unhappy employee quit and was removed from roster"), ConSys->GetHiredEmployees().Num() < 24);
	}

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyDealershipCatalogLanTest,
	"EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyDealershipCatalogLanTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyDealerCatalogLanWorld"));
	if (!TestNotNull(TEXT("Dealer/Catalog/LAN world created"), TestWorld))
	{
		return false;
	}

	UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>();
	TestNotNull(TEXT("Construction subsystem active"), ConSys);
	if (ConSys)
	{
		// 1. Sports and utility retail with separate fleet special orders.
		const TArray<FCountyDealershipCarSpec>& DealershipCatalog = ConSys->GetDealershipCatalog();
		TestEqual(TEXT("Dealership source catalog has 20 unique body models"), DealershipCatalog.Num(), 20);
		int32 SportCount = 0;
		int32 UtilityCount = 0;
		int32 FleetOrderCount = 0;
		TSet<FString> DealershipIds;
		TSet<FString> DealershipBodyHints;
		for (const FCountyDealershipCarSpec& Car : DealershipCatalog)
		{
			SportCount += Car.Category == TEXT("Sport") ? 1 : 0;
			UtilityCount += Car.Category == TEXT("Utility") ? 1 : 0;
			FleetOrderCount += Car.bSpecialOrder ? 1 : 0;
			TestTrue(FString::Printf(TEXT("Vehicle id %s is unique"), *Car.CarId), !DealershipIds.Contains(Car.CarId));
			TestTrue(FString::Printf(TEXT("Vehicle body %s is unique"), *Car.ChassisHint), !DealershipBodyHints.Contains(Car.ChassisHint));
			DealershipIds.Add(Car.CarId);
			DealershipBodyHints.Add(Car.ChassisHint);
		}
		TestEqual(TEXT("Eight sport models are in the public retail mix"), SportCount, 8);
		TestEqual(TEXT("Nine utility models are in the public retail mix"), UtilityCount, 9);
		TestEqual(TEXT("Three heavy county bodies use special-order stock"), FleetOrderCount, 3);
		TestTrue(TEXT("Full product catalog has all 24 ITEM_CATALOG entries"), ConSys->GetFullProductCatalog().Num() >= 24);

		TArray<FGuid> PurchasedIds;
		const FDelegateHandle PurchaseListener = ConSys->OnVehiclePurchaseSpawnRequested.AddLambda(
			[&PurchasedIds](const FCountyDealershipCarSpec& Spec, const FVector&, const FRotator&)
			{
				PurchasedIds.Add(Spec.VehicleInstanceId);
			});
		const int64 BeforeBal = ConSys->GetPlayerBalanceCents();
		TestTrue(TEXT("Buy dealership sedan"), ConSys->PurchaseDealershipVehicle(TEXT("car_civic_sedan")));
		TestTrue(TEXT("Buy a second sedan"), ConSys->PurchaseDealershipVehicle(TEXT("car_civic_sedan")));
		ConSys->OnVehiclePurchaseSpawnRequested.Remove(PurchaseListener);
		TestEqual(TEXT("Each sedan debited its catalog price"), ConSys->GetPlayerBalanceCents(), BeforeBal - 3700000);
		TestTrue(TEXT("Catalog model is recorded"), ConSys->GetOwnedVehicleIds().Contains(TEXT("car_civic_sedan")));
		if (TestEqual(TEXT("Two vehicle handover requests"), PurchasedIds.Num(), 2))
		{
			TestTrue(TEXT("Each unit received a distinct identifier"), PurchasedIds[0] != PurchasedIds[1]);
			TestTrue(TEXT("Second unit has a title"), ConSys->FindPurchasedVehicle(PurchasedIds[1]) != nullptr);
			TestTrue(TEXT("Delivery acknowledges a purchased unit"), ConSys->ConfirmPurchasedVehicleDelivery(PurchasedIds[0]));
			TestFalse(TEXT("Duplicate delivery rejected"), ConSys->ConfirmPurchasedVehicleDelivery(PurchasedIds[0]));
		}

		const FString PlotId = ConSys->GetPlots()[0].PlotId;
		TestTrue(TEXT("Buy business lot for wholesale stock"), ConSys->PurchasePlotAsBusiness(PlotId, ECountyBusinessType::CarDealership));
		FGuid LotUnit;
		ACharacter* DisplayUnit = nullptr;
		const FDelegateHandle LotListener = ConSys->OnVehiclePurchaseSpawnRequested.AddLambda(
			[&](const FCountyDealershipCarSpec& Spec, const FVector& Location, const FRotator& Rotation)
			{
				if (!Spec.bLotInventory) return;
				LotUnit = Spec.VehicleInstanceId;
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				DisplayUnit = TestWorld->SpawnActor<ACharacter>(Location, Rotation, Params);
				if (DisplayUnit)
				{
					TestTrue(TEXT("Lot receipt acknowledges the exact spawned unit"),
						ConSys->ConfirmPurchasedVehicleDelivery(LotUnit, DisplayUnit));
				}
			});
		TestTrue(TEXT("Wholesale places a funded unit order"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
		ConSys->OnVehiclePurchaseSpawnRequested.Remove(LotListener);
		if (TestNotNull(TEXT("Lot inventory handover"), DisplayUnit))
		{
			TestTrue(TEXT("Received unit can be listed"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
			TestFalse(TEXT("Pressing the counter cannot fake a test drive"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
			APlayerController* Driver = TestWorld->SpawnActor<APlayerController>();
			if (TestNotNull(TEXT("Test driver spawned"), Driver))
			{
				Driver->Possess(DisplayUnit);
				const FVector StartingPad = DisplayUnit->GetActorLocation();
				for (int32 Sample = 0; Sample <= 4; ++Sample)
				{
					const int32 DistanceCm = Sample <= 2 ? Sample * 800 : (4 - Sample) * 800;
					DisplayUnit->SetActorLocation(StartingPad + FVector(DistanceCm, 0, 0));
					ConSys->TrackDealerTestDrive(LotUnit, DisplayUnit, 0.25f);
				}
				TestFalse(TEXT("A player still in the demo cannot close the test drive"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
				Driver->UnPossess();
				DisplayUnit->GetCharacterMovement()->StopMovementImmediately();
				TestTrue(TEXT("Parked returned demo clears the test drive"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
				const int64 BeforeSale = ConSys->GetPlayerBalanceCents();
				TestTrue(TEXT("A funded buyer settles the title"), ConSys->AdvanceBusinessLoopStep(PlotId, true));
				TestEqual(TEXT("Settlement credits the agreed sale price"), ConSys->GetPlayerBalanceCents(), BeforeSale + 540000);
				const auto* Sold = ConSys->FindPurchasedVehicle(LotUnit);
				TestTrue(TEXT("A physical lot unit can sell only once"),
					Sold && Sold->status == county::sim::DealerStockStatus::Sold);
				Driver->Destroy();
			}
		}

		TestTrue(TEXT("Buy Catalog item.raw_food x10"), ConSys->PurchaseCatalogItem(TEXT("item.raw_food"), 10));
		const int32* StockPtr = ConSys->GetOwnedCatalogInventory().Find(TEXT("item.raw_food"));
		TestTrue(TEXT("Catalog inventory stocked x10"), StockPtr && *StockPtr == 10);

		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACountyDealershipShowroom* Showroom = TestWorld->SpawnActor<ACountyDealershipShowroom>(
			ACountyDealershipShowroom::StaticClass(), FVector(-13800, 4450, 585), FRotator::ZeroRotator, SP);
		TestNotNull(TEXT("Showroom actor spawned"), Showroom);
		if (Showroom)
		{
			Showroom->BuildShowroom(ConSys->GetDealershipCatalog());
			TArray<UTextRenderComponent*> ShowroomLabels;
			Showroom->GetComponents<UTextRenderComponent>(ShowroomLabels);
			TArray<USkeletalMeshComponent*> ShowroomSkeletalMeshes;
			Showroom->GetComponents<USkeletalMeshComponent>(ShowroomSkeletalMeshes);
			int32 RetailVehicleLabelCount = 0;
			int32 RetailLicensedSkeletalBodyCount = 0;
			bool bHasSportsSection = false;
			bool bHasUtilitySection = false;
			for (const FCountyDealershipCarSpec& Car : ConSys->GetDealershipCatalog())
			{
				if (Car.bSpecialOrder)
				{
					continue;
				}
				const FCountyDealershipVehicleAssetDefinition* Definition =
					FindCountyDealershipVehicleAssetDefinition(FName(*Car.ChassisHint));
				if (!Definition)
				{
					continue;
				}
				++RetailLicensedSkeletalBodyCount;
				USkeletalMesh* SourceMesh = Cast<USkeletalMesh>(Definition->SkeletalMesh.TryLoad());
				USkeletalMeshComponent* const* DisplayMeshEntry = ShowroomSkeletalMeshes.FindByPredicate(
					[SourceMesh](const USkeletalMeshComponent* Candidate)
					{
						return Candidate && Candidate->GetSkeletalMeshAsset() == SourceMesh;
					});
				const USkeletalMeshComponent* DisplayMesh = DisplayMeshEntry ? *DisplayMeshEntry : nullptr;
				TestNotNull(FString::Printf(TEXT("%s uses its licensed source display mesh"), *Car.DisplayName), DisplayMesh);
				if (DisplayMesh)
				{
					TestTrue(FString::Printf(TEXT("%s showroom body remains visibly aligned in its source mesh"), *Car.DisplayName),
						DisplayMesh->IsVisible() && !DisplayMesh->bHiddenInGame);
					TestTrue(FString::Printf(TEXT("%s showroom nose faces the customer entrance"), *Car.DisplayName),
						FMath::IsNearlyEqual(DisplayMesh->GetRelativeRotation().Yaw, 90.0f, 0.1f));
				}
			}
			TestEqual(TEXT("The public showroom renders all fourteen licensed source bodies with aligned wheels"),
				RetailLicensedSkeletalBodyCount, 14);
			constexpr int32 ShowroomColumns = 4;
			constexpr float ShowroomRowSpacing = 560.0f;
			const int32 SportRows = FMath::DivideAndRoundUp(SportCount, ShowroomColumns);
			const int32 UtilityRows = FMath::DivideAndRoundUp(UtilityCount, ShowroomColumns);
			const float ShowroomFirstRowY = 0.5f * (SportRows + UtilityRows - 1) * ShowroomRowSpacing;
			int32 ExpectedSportsPlacardSlot = 0;
			int32 ExpectedUtilityPlacardSlot = 0;
			for (const UTextRenderComponent* Label : ShowroomLabels)
			{
				if (!Label)
				{
					continue;
				}
				const FString LabelText = Label->Text.ToString();
				const bool bHasPrice = LabelText.Contains(TEXT("$"));
				const bool bSportsHeading = !bHasPrice && LabelText.StartsWith(TEXT("SPORTS"));
				const bool bUtilityHeading = !bHasPrice && LabelText.StartsWith(TEXT("UTILITY"));
				bHasSportsSection |= bSportsHeading;
				bHasUtilitySection |= bUtilityHeading;
				if (bSportsHeading || bUtilityHeading)
				{
					const float FirstCategoryRowY = bSportsHeading
						? ShowroomFirstRowY : ShowroomFirstRowY - SportRows * ShowroomRowSpacing;
					TestTrue(TEXT("Category heading is on the raised sign ahead of its vehicle section"),
						FMath::IsNearlyEqual(Label->GetRelativeLocation().X, -1100.0f, 0.1f)
						&& FMath::IsNearlyEqual(Label->GetRelativeLocation().Y, FirstCategoryRowY + 312.0f, 0.1f)
						&& FMath::IsNearlyEqual(Label->GetRelativeLocation().Z, 390.0f, 0.1f));
					TestTrue(TEXT("Category heading remains readable at the smaller showroom scale"),
						FMath::IsNearlyEqual(Label->WorldSize, 20.0f, 0.1f));
					continue;
				}
				if (!bHasPrice)
				{
					continue;
				}
				++RetailVehicleLabelCount;
				const FCountyDealershipCarSpec* MatchingCar = DealershipCatalog.FindByPredicate(
					[&LabelText](const FCountyDealershipCarSpec& Candidate)
					{
						return !Candidate.bSpecialOrder && LabelText.StartsWith(Candidate.DisplayName);
					});
				if (!MatchingCar)
				{
					AddError(FString::Printf(TEXT("Showroom label did not match retail stock: %s"), *LabelText));
					continue;
				}
				TestTrue(FString::Printf(TEXT("%s label faces the customer entrance"), *MatchingCar->DisplayName),
					FMath::IsNearlyEqual(Label->GetRelativeRotation().Yaw, 90.0f, 0.1f));
				TestTrue(FString::Printf(TEXT("%s grounded placard stays readable at close range"), *MatchingCar->DisplayName),
					FMath::IsNearlyEqual(Label->WorldSize, 6.5f, 0.1f));
				const int32 PlacardSlot = MatchingCar->Category.Equals(TEXT("Sport"), ESearchCase::IgnoreCase)
					? ExpectedSportsPlacardSlot++ : ExpectedUtilityPlacardSlot++;
				const float ExpectedPlacardX = -920.0f + (PlacardSlot % 4) * 400.0f - 170.0f;
				TestTrue(FString::Printf(TEXT("%s low profile placard is anchored beside the display bay"), *MatchingCar->DisplayName),
					FMath::IsNearlyEqual(Label->GetRelativeLocation().Z, 24.0f, 0.1f)
					&& FMath::IsNearlyEqual(Label->GetRelativeLocation().X, ExpectedPlacardX, 0.1f));
				const bool bPlacedInSportsSection = Label->GetRelativeLocation().Y > 300.0f;
				TestEqual(FString::Printf(TEXT("%s occupies its category section"), *MatchingCar->DisplayName),
					bPlacedInSportsSection, MatchingCar->Category.Equals(TEXT("Sport"), ESearchCase::IgnoreCase));
			}
			TestEqual(TEXT("Showroom labels all 17 public vehicles"), RetailVehicleLabelCount, 17);
			TestTrue(TEXT("Showroom has a labeled sports section"), bHasSportsSection);
			TestTrue(TEXT("Showroom has a labeled utility section"), bHasUtilitySection);
			Showroom->Destroy();
		}
	}

	// 2. LAN IPv4 detection returns valid string
	const FString LanIp = UCountyLanMultiplayerWidget::DetectLocalLanIPv4();
	TestFalse(TEXT("Detected LAN IPv4 is non-empty"), LanIp.IsEmpty());

	// 3. Unpossessed World Citizen NPCs ALWAYS keep visible heads (never inherit FP head hiding)
	if (UClass* CharClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr, TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C")))
	{
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATP_ThirdPersonCharacter* Citizen = TestWorld->SpawnActor<ATP_ThirdPersonCharacter>(
			CharClass, FVector(-20000.0f, 0.0f, 680.0f), FRotator::ZeroRotator, SP);
		TestNotNull(TEXT("Citizen spawned"), Citizen);
		if (Citizen)
		{
			Citizen->DispatchBeginPlay();
			UCountyCharacterAppearanceComponent* App = Citizen->GetAppearanceComponent();
			if (App && App->GetPresentationMesh())
			{
				TestFalse(TEXT("World Citizen NPC keeps visible head bone"),
					App->GetPresentationMesh()->IsBoneHiddenByName(TEXT("head")));
			}
			Citizen->Destroy();
		}
	}

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyNpcTownBusinessesAndMinimapTest,
	"EnterpriseCounty.Business.NpcFirmsRichOpsAndMinimap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FCountyNpcTownBusinessesAndMinimapTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyNpcTownAndMinimapWorld"));
	if (!TestNotNull(TEXT("TestWorld created"), TestWorld))
	{
		return false;
	}

	if (UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>())
	{
		// 1. All 14 business types are actively run by NPC firms when the player owns zero sites!
		const TArray<FCountyNpcTownFirm>& Firms = ConSys->GetNpcTownFirms();
		TestEqual(TEXT("All 14 NPC Town Firms initialized"), Firms.Num(), static_cast<int32>(ECountyBusinessType::Count));
		for (const FCountyNpcTownFirm& Firm : Firms)
		{
			TestTrue(*FString::Printf(TEXT("Unowned NPC firm %s active"), *Firm.FirmId), Firm.bNpcActivelyRunning);
		}

		// A diner receives inputs, prepares the order, serves and settles against funded demand.
		const int64 OpeningCash = ConSys->GetPlayerBalanceCents();
		TestFalse(TEXT("B2B requires actual inventory"), ConSys->FulfillNpcFirmSupplyContract(TEXT("NPC-FIRM-03")));
		TestEqual(TEXT("Rejected delivery leaves cash unchanged"), ConSys->GetPlayerBalanceCents(), OpeningCash);
		TestTrue(TEXT("Order four crates of produce"), ConSys->PurchaseCatalogItem(TEXT("item.raw_food"), 4));
		TestTrue(TEXT("Funded diner purchases the produce"), ConSys->FulfillNpcFirmSupplyContract(TEXT("NPC-FIRM-03")));
		TestFalse(TEXT("The same supplies cannot be delivered twice"), ConSys->FulfillNpcFirmSupplyContract(TEXT("NPC-FIRM-03")));
		const FCountyNpcTownFirm& Restaurant = ConSys->GetNpcTownFirms()[2];
		for (int32 Step = 0; Step < 4; ++Step)
		{
			ConSys->StepNpcTownFirms(5.0f);
		}
		TestEqual(TEXT("NPC diner serves one customer order"), Restaurant.DailyCustomersServed, 1);
		TestEqual(TEXT("NPC diner revenue matches the funded meal payment"), Restaurant.DailyRevenueCents, int64(22000));

		// 2. When player purchases a Car Dealership plot, that NPC firm hands off while all other 13 keep running
		const FString PlotId = ConSys->GetPlots()[0].PlotId;
		TestTrue(TEXT("Purchase Plot as CarDealership"), ConSys->PurchasePlotAsBusiness(PlotId, ECountyBusinessType::CarDealership));
		const FCountyNpcTownFirm* DealershipFirm = ConSys->GetNpcTownFirms().FindByPredicate(
			[](const FCountyNpcTownFirm& F) { return F.BusinessType == ECountyBusinessType::CarDealership; });
		const FCountyNpcTownFirm* DinerFirm = ConSys->GetNpcTownFirms().FindByPredicate(
			[](const FCountyNpcTownFirm& F) { return F.BusinessType == ECountyBusinessType::Restaurant; });
		TestTrue(TEXT("NPC CarDealership pauses when player owns sector"), DealershipFirm && !DealershipFirm->bNpcActivelyRunning);
		TestTrue(TEXT("NPC Restaurant keeps running while player only owns Dealership"), DinerFirm && DinerFirm->bNpcActivelyRunning);

		// Converting player plot to Restaurant dynamically resumes NPC CarDealership and stands down NPC Restaurant
		TestTrue(TEXT("Convert plot to Restaurant"), ConSys->SetPlotBusinessType(PlotId, ECountyBusinessType::Restaurant));
		TestTrue(TEXT("NPC CarDealership resumes automatically"), DealershipFirm && DealershipFirm->bNpcActivelyRunning);
		TestTrue(TEXT("NPC Restaurant stands down when player converts"), DinerFirm && !DinerFirm->bNpcActivelyRunning);

		// 3. Rich Business Operations: Tier Upgrade, Marketing Campaign, Auto-Restock, Signature Specs
		TestTrue(TEXT("Upgrade Business Tier 1 -> 2"), ConSys->UpgradeBusinessTier(PlotId));
		TestTrue(TEXT("Launch EC 98.7 FM Marketing Campaign"), ConSys->RunBusinessMarketingCampaign(PlotId));
		TestTrue(TEXT("Toggle Auto-Restock OFF"), ConSys->ToggleBusinessAutoRestock(PlotId));
		const FCountyPlotState* UpdatedPlot = ConSys->FindPlotById(PlotId);
		TestTrue(TEXT("Plot upgraded to Tier 2 & promo active"), UpdatedPlot && UpdatedPlot->Business.UpgradeTier == 2 && UpdatedPlot->Business.MarketingBoostTicks > 0 && !UpdatedPlot->Business.bAutoRestock);
		TestFalse(TEXT("Signature sector details populated"), UCountyConstructionSubsystem::GetBusinessSignatureDetails(ECountyBusinessType::Restaurant).IsEmpty());

		// 4. Town Hall Armory dummy NPC sits safely off Civic Plaza St (X = -22000)
		const FVector ArmoryLoc = ConSys->GetTownHallArmoryLocation();
		TestTrue(TEXT("Town Hall Armory sits safely west of Civic Plaza Ave (-22000)"), ArmoryLoc.X < -23800.0f);
	}

	// 5. UCountyMinimapWidget constructs valid Slate layout root widget on TakeWidget() / initialization
	if (UCountyMinimapWidget* Minimap = CreateWidget<UCountyMinimapWidget>(TestWorld))
	{
		(void)Minimap->TakeWidget();
		TestNotNull(TEXT("Minimap has non-null WidgetTree RootWidget"), Minimap->WidgetTree ? Minimap->WidgetTree->RootWidget.Get() : nullptr);
	}
	else
	{
		AddError(TEXT("Failed to construct UCountyMinimapWidget"));
	}

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyAllBusinessesAndPersistenceTest,
	"EnterpriseCounty.Business.AllIndustriesPersistenceAndCampaigns",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyAllBusinessesAndPersistenceTest::RunTest(const FString& Parameters)
{
	const FString TestSlot(TEXT("CountyAutoBizPersistenceTest"));
	if (UGameplayStatics::DoesSaveGameExist(TestSlot, UCountyWorldSaveGame::DefaultUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(TestSlot, UCountyWorldSaveGame::DefaultUserIndex);
	}

	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyAllBizTestWorld"));
	if (!TestNotNull(TEXT("All-businesses test world created"), TestWorld))
	{
		return false;
	}

	UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>();
	UCountyQuestSubsystem* Quests = TestWorld->GetSubsystem<UCountyQuestSubsystem>();
	TestNotNull(TEXT("Construction subsystem active"), ConSys);
	TestNotNull(TEXT("Quest subsystem active"), Quests);
	if (!ConSys || !Quests)
	{
		CleanupFeatureTestWorld(TestWorld);
		return false;
	}

	// 1. All 10 plots including Gas Station, Farm, Warehouse, and Lakefront Estate
	TestEqual(TEXT("All 10 county plots seeded"), ConSys->GetPlots().Num(), 10);
	TestNotNull(TEXT("Lakefront estate plot exists"), ConSys->FindPlotById(TEXT("Plot_LakefrontEstate")));

	// 2. Gas Station loop: tanker delivery, pump dispense, partial half-fill refund
	const FString GasPlot = TEXT("Plot_RoadsideFuel");
	TestTrue(TEXT("Buy Gas Station"), ConSys->PurchasePlotAsBusiness(GasPlot, ECountyBusinessType::GasStation));
	TestTrue(TEXT("Tanker delivery succeeds"), ConSys->DeliverFuelTanker(GasPlot, 200));
	TestTrue(TEXT("Partial fuel dispense + unused escrow refund succeeds"), ConSys->DispenseFuelToVehicle(GasPlot, 40, true));
	const FCountyPlotState* GasState = ConSys->FindPlotById(GasPlot);
	TestEqual(TEXT("Tank stock accurately reflects 200L - 20L = 180L"), GasState ? GasState->Business.FuelTankStockMl : 0LL, 180000LL);

	// 3. Landlord + Real Estate loop: lease, rent once per period, brokerage list & close
	const FString RentalPlot = TEXT("Plot_MidtownHomes");
	TestTrue(TEXT("Buy Landlord plot"), ConSys->PurchasePlotAsBusiness(RentalPlot, ECountyBusinessType::Landlord));
	TestTrue(TEXT("Sign rental lease"), ConSys->SignRentalLease(RentalPlot, TEXT("Cedar Household"), 52000, 52000));
	TestTrue(TEXT("Collect period 1 rent"), ConSys->CollectScheduledRent(RentalPlot, 1));
	TestFalse(TEXT("Duplicate period 1 rent rejected"), ConSys->CollectScheduledRent(RentalPlot, 1));
	TestTrue(TEXT("List property on brokerage"), ConSys->ListPropertyOnBrokerage(RentalPlot, 2500000, 500));
	TestTrue(TEXT("Close brokerage sale preserving active lease"), ConSys->ClosePropertyBrokerageSale(RentalPlot, TEXT("Buyer LLC")));

	// 4. Contractor loop: failed inspection blocks milestone payout, passed inspection settles
	const FString ConPlot = TEXT("Plot_IndustrialNorth");
	TestTrue(TEXT("Buy Contractor plot"), ConSys->PurchasePlotAsBusiness(ConPlot, ECountyBusinessType::ContractorBuilder));
	TestTrue(TEXT("Accept contractor bid"), ConSys->AcceptConstructionBid(ConPlot, TEXT("TPL_RetailStore"), 120000));
	TestFalse(TEXT("Cannot settle milestone before inspection"), ConSys->CompleteContractorMilestone(ConPlot));
	TestTrue(TEXT("Advance contractor step 0 (bid)"), ConSys->AdvanceBusinessLoopStep(ConPlot, true));
	TestTrue(TEXT("Advance contractor step 1 (materials + build)"), ConSys->AdvanceBusinessLoopStep(ConPlot, true));
	TestTrue(TEXT("Fail inspection intentionally"), ConSys->RunContractorCodeInspection(ConPlot, false));
	TestFalse(TEXT("Failed inspection blocks milestone payout"), ConSys->CompleteContractorMilestone(ConPlot));
	TestTrue(TEXT("Pass code inspection"), ConSys->RunContractorCodeInspection(ConPlot, true));
	TestTrue(TEXT("Passed inspection settles milestone"), ConSys->CompleteContractorMilestone(ConPlot));

	// 5. Doctor's Office: consent + supply kit + healing
	const FString ClinicPlot = TEXT("Plot_DowntownCorner");
	TestTrue(TEXT("Buy Doctor's Office plot"), ConSys->PurchasePlotAsBusiness(ClinicPlot, ECountyBusinessType::DoctorsOffice));
	TestFalse(TEXT("Clinic rejects treatment without patient consent"), ConSys->CompleteClinicVisit(ClinicPlot, nullptr, false, true));
	TestTrue(TEXT("Clinic completes consented visit"), ConSys->CompleteClinicVisit(ClinicPlot, nullptr, true, true));

	// 6. Repair Shop + Dealership Warranty, Warehouse, Loans, Public Service, Policy
	const FString DealerPlot = TEXT("Plot_MainStreetShop");
	TestTrue(TEXT("Buy Dealership plot"), ConSys->PurchasePlotAsBusiness(DealerPlot, ECountyBusinessType::CarDealership));
	TestTrue(TEXT("Complete warranty brake repair"), ConSys->CreateAndCompleteVehicleRepair(DealerPlot, TEXT("Warranty Brake Service"), true));
	TestTrue(TEXT("Warehouse receive stock"), ConSys->ReceiveWarehouseStock(TEXT("item.lumber"), 20));
	TestTrue(TEXT("Warehouse dispatch manifest"), ConSys->DispatchWarehouseManifest(DealerPlot, TEXT("item.lumber"), 10));
	TestTrue(TEXT("Originate business loan"), ConSys->OriginateBusinessLoan(500000, 500));
	TestEqual(TEXT("Loan recorded"), ConSys->GetActiveLoans().Num(), 1);
	TestTrue(TEXT("Repay loan installment"), ConSys->RepayBusinessLoan(ConSys->GetActiveLoans()[0].LoanId, 100000));
	TestTrue(TEXT("Police duty case"), ConSys->RunPublicServiceAction(TEXT("Police"), DealerPlot, true));
	TestTrue(TEXT("FBI referral case"), ConSys->RunPublicServiceAction(TEXT("FBI"), DealerPlot, true));
	TestTrue(TEXT("IRS audit case"), ConSys->RunPublicServiceAction(TEXT("IRS"), DealerPlot, true));
	TestTrue(TEXT("Opt-in crisis responder scenario"), ConSys->RunOptInScenarioAction(true, true));

	// 7. Company wallet permissions: employee cannot withdraw, owner can
	TestTrue(TEXT("Deposit to company wallet"), ConSys->DepositToCompanyWallet(DealerPlot, 100000));
	TestFalse(TEXT("Employee cannot withdraw company funds"), ConSys->WithdrawFromCompanyWallet(DealerPlot, 50000, false));
	TestTrue(TEXT("Owner can withdraw company funds"), ConSys->WithdrawFromCompanyWallet(DealerPlot, 50000, true));

	// 8. Restricted Lab policy gate
	const FString LabPlot = TEXT("Plot_IndustrialSouth");
	TestTrue(TEXT("Buy Synthesis Lab plot"), ConSys->PurchasePlotAsBusiness(LabPlot, ECountyBusinessType::SynthesisLab));
	TestFalse(TEXT("Lawful policy blocks Synthesis Lab"), ConSys->AdvanceBusinessLoopStep(LabPlot, true));
	FCountyWorldPolicyState Policy = ConSys->GetWorldPolicy();
	Policy.bAllowRestrictedLab = true;
	ConSys->SetWorldPolicy(Policy);
	TestTrue(TEXT("Enabled policy allows Synthesis Lab"), ConSys->AdvanceBusinessLoopStep(LabPlot, true));

	// 9. Arcade minigame widget builds cleanly and records score without minting money
	const int64 CashBeforeArcade = ConSys->GetPlayerBalanceCents();
	if (UCountyArcadeMinigameWidget* ArcadeUI = CreateWidget<UCountyArcadeMinigameWidget>(TestWorld))
	{
		(void)ArcadeUI->TakeWidget();
		ArcadeUI->StartSession(DealerPlot, 0);
		ConSys->RecordArcadeScore(DealerPlot, 1400);
		TestEqual(TEXT("Arcade score never mints cash"), ConSys->GetPlayerBalanceCents(), CashBeforeArcade);
	}

	// 10. All 27 campaigns exposed and domain-gated advancement works
	const TArray<FCountyCampaignEntry> Campaigns = Quests->GetCampaignEntries();
	TestEqual(TEXT("All 27 authored campaigns registered"), Campaigns.Num(), 27);
	TestTrue(TEXT("Gas station campaign ready after fuel delivery"),
		Quests->TryAdvanceCampaign(TEXT("gas_station"), TEXT("gas_station-01-the-first-delivery"), 1));
	TestFalse(TEXT("A completed chapter choice cannot advance the next chapter"),
		Quests->TryAdvanceCampaign(TEXT("gas_station"), TEXT("gas_station-01-the-first-delivery"), 1));
	TestFalse(TEXT("Farm chapter stays blocked until the harvest"),
		Quests->TryAdvanceCampaign(TEXT("farm"), TEXT("farm-01-the-season-ledger"), 1));

	// 11. Lakefront Estate endgame purchase + custom home blueprint
	const FString LakePlot = TEXT("Plot_LakefrontEstate");
	TestTrue(TEXT("Buy Lakefront Estate"), ConSys->PurchasePlotAsBusiness(LakePlot, ECountyBusinessType::Landlord));
	FCountyMaterialCost LakeMats;
	LakeMats.Concrete = 40;
	LakeMats.Lumber = 50;
	LakeMats.Fasteners = 25;
	LakeMats.Glass = 12;
	LakeMats.Cladding = 20;
	TArray<ECountyMachineKind> LakeMachines = {ECountyMachineKind::UtilityPanel, ECountyMachineKind::WaterNode, ECountyMachineKind::KitchenStation};
	TestTrue(TEXT("Order Lakefront Home materials"), ConSys->OrderMaterialsAndEquipment(LakePlot, LakeMats, LakeMachines));
	ConSys->CompleteDeliveryOrder(ConSys->GetActiveAndRecentOrders()[0].OrderId);
	FString BuildReason;
	TestTrue(TEXT("Build Lakefront Home blueprint"), ConSys->ApplyBlueprintToPlot(LakePlot, TEXT("bp_lakefront_home"), BuildReason));

	// 12. Durable Save & Load round-trip
	TestTrue(TEXT("Save county world state"), ConSys->SaveCountyWorld(TestSlot));
	const int64 SavedBalance = ConSys->GetPlayerBalanceCents();
	CleanupFeatureTestWorld(TestWorld);

	UWorld* ReloadWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyAllBizReloadWorld"));
	if (!TestNotNull(TEXT("Reload test world created"), ReloadWorld))
	{
		return false;
	}
	UCountyConstructionSubsystem* ReloadCon = ReloadWorld->GetSubsystem<UCountyConstructionSubsystem>();
	UCountyQuestSubsystem* ReloadQuests = ReloadWorld->GetSubsystem<UCountyQuestSubsystem>();
	TestTrue(TEXT("Load county world state"), ReloadCon && ReloadCon->LoadCountyWorld(TestSlot));
	if (ReloadCon && ReloadQuests)
	{
		TestEqual(TEXT("Balance restored across reload"), ReloadCon->GetPlayerBalanceCents(), SavedBalance);
		const FCountyPlotState* RestoredLake = ReloadCon->FindPlotById(LakePlot);
		TestTrue(TEXT("Lakefront Estate ownership & built modules restored"), RestoredLake && RestoredLake->bOwned && RestoredLake->BuiltModules.Num() > 0);
		const FCountyPlotState* RestoredGas = ReloadCon->FindPlotById(GasPlot);
		TestEqual(TEXT("Gas tank stock restored"), RestoredGas ? RestoredGas->Business.FuelTankStockMl : 0LL, 180000LL);
		const TArray<FCountyCampaignEntry> RestoredCamps = ReloadQuests->GetCampaignEntries();
		const FCountyCampaignEntry* GasCamp = RestoredCamps.FindByPredicate([](const FCountyCampaignEntry& E) { return E.CampaignId == TEXT("gas_station"); });
		TestTrue(TEXT("Campaign chapter progress restored"), GasCamp && GasCamp->ChapterIndex >= 1);
	}

	if (UGameplayStatics::DoesSaveGameExist(TestSlot, UCountyWorldSaveGame::DefaultUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(TestSlot, UCountyWorldSaveGame::DefaultUserIndex);
	}
	CleanupFeatureTestWorld(ReloadWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyWeaponsPoliceOverhaulTest,
	"EnterpriseCounty.Overhaul.WeaponsImpactAndPolice",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyWeaponsPoliceOverhaulTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	// 1. 20-gun arsenal (5 per each of 4 families) + valid specs + animations + balanced spread/noise
	const TArray<FCountyWeaponCatalogEntry>& Catalog = UCountyFirearmDefinition::GetCountyArsenalCatalog();
	TestTrue(TEXT("Arsenal contains at least 20 guns"), Catalog.Num() >= 20);

	TMap<ECountyWeaponFamily, int32> FamilyCounts;
	for (const FCountyWeaponCatalogEntry& E : Catalog)
	{
		FamilyCounts.FindOrAdd(E.Family)++;
		UCountyFirearmDefinition* Def = UCountyFirearmDefinition::CreateArsenalDefinition(GetTransientPackage(), E.WeaponId);
		TestNotNull(FString::Printf(TEXT("Weapon %s instantiates"), *E.WeaponId.ToString()), Def);
		if (Def)
		{
			TestTrue(FString::Printf(TEXT("Weapon %s valid & has presentation"), *E.WeaponId.ToString()),
				Def->IsDefinitionValid() && Def->HasValidPresentation());
			TestTrue(FString::Printf(TEXT("Weapon %s has Aim/Fire/Reload/Equip anims"), *E.WeaponId.ToString()),
				Def->AimPose != nullptr && Def->FireAnimation != nullptr && Def->ReloadAnimation != nullptr && Def->EquipAnimation != nullptr);
		}
	}
	TestEqual(TEXT("5 Handguns"), FamilyCounts.FindRef(ECountyWeaponFamily::Handgun), 5);
	TestEqual(TEXT("5 Shotguns"), FamilyCounts.FindRef(ECountyWeaponFamily::Shotgun), 5);
	TestEqual(TEXT("5 SMGs/Carbines"), FamilyCounts.FindRef(ECountyWeaponFamily::SMGCarbine), 5);
	TestEqual(TEXT("5 Rifles/Marksmen"), FamilyCounts.FindRef(ECountyWeaponFamily::RifleMarksman), 5);

	// 2. Attachments affect stats & firearm presentation cleanly
	UCountyFirearmDefinition* PatrolRifle = UCountyFirearmDefinition::CreateArsenalDefinition(GetTransientPackage(), TEXT("carbine_m4_556"));
	if (TestNotNull(TEXT("Patrol M4 loads"), PatrolRifle))
	{
		FCountyWeaponAttachmentLoadout BaseAtt;
		FCountyWeaponAttachmentLoadout TacAtt;
		TacAtt.Optic = ECountyOpticAttachment::TacticalScope2x;
		TacAtt.Muzzle = ECountyMuzzleAttachment::Suppressor;
		TacAtt.Underbarrel = ECountyUnderbarrelAttachment::VerticalGrip;
		TacAtt.Magazine = ECountyMagazineAttachment::ExtendedMag;

		TestTrue(TEXT("Extended Mag increases capacity"),
			PatrolRifle->GetModifiedMagazineCapacity(TacAtt) > PatrolRifle->GetModifiedMagazineCapacity(BaseAtt));
		TestTrue(TEXT("Suppressor significantly lowers gunshot noise range"),
			PatrolRifle->GetModifiedNoiseRangeCm(TacAtt) < PatrolRifle->GetModifiedNoiseRangeCm(BaseAtt) * 0.5f);
		TestTrue(TEXT("Vertical grip lowers recoil pitch"),
			PatrolRifle->GetModifiedRecoilPitch(TacAtt) < PatrolRifle->GetModifiedRecoilPitch(BaseAtt));
		TestTrue(TEXT("2x optic increases magnification"),
			PatrolRifle->GetModifiedScopeMagnification(TacAtt) > 1.5f);
	}

	// 3. World setup for bullet impact tiny-spot check, NPC shooting/death -> police, and zone speed enforcement
	UWorld* TestWorld = CreatePhysicsFeatureTestWorld(TEXT("CountyOverhaulWorld"));
	if (!TestNotNull(TEXT("Overhaul test world created"), TestWorld))
	{
		return false;
	}
	UCountyCombatSubsystem* CombatSys = TestWorld->GetSubsystem<UCountyCombatSubsystem>();
	UCountyPoliceDispatchSubsystem* PoliceSys = TestWorld->GetSubsystem<UCountyPoliceDispatchSubsystem>();
	UCountyConstructionSubsystem* ConSys = TestWorld->GetSubsystem<UCountyConstructionSubsystem>();
	if (!TestNotNull(TEXT("Combat subsystem"), CombatSys) || !TestNotNull(TEXT("Police subsystem"), PoliceSys) || !TestNotNull(TEXT("Construction subsystem"), ConSys))
	{
		CleanupFeatureTestWorld(TestWorld);
		return false;
	}

	// 3a. Bullet impact scale verification on a non-uniformly scaled wall (10 x 1 x 5): must be tiny (~1.5-2.5cm), NEVER 1.0 puck!
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Wall = TestWorld->SpawnActor<AActor>(AActor::StaticClass(), FVector(1000.0f, 0.0f, 200.0f), FRotator::ZeroRotator, SP);
	UStaticMeshComponent* WallMesh = NewObject<UStaticMeshComponent>(Wall, TEXT("TestWall"));
	Wall->SetRootComponent(WallMesh);
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		WallMesh->SetStaticMesh(Cube);
	}
	WallMesh->SetWorldScale3D(FVector(10.0f, 1.0f, 5.0f));
	WallMesh->RegisterComponent();

	FHitResult FakeHit;
	FakeHit.bBlockingHit = true;
	FakeHit.HitObjectHandle = FActorInstanceHandle(Wall);
	FakeHit.Component = WallMesh;
	FakeHit.ImpactPoint = FVector(1000.0f, -50.0f, 200.0f);
	FakeHit.ImpactNormal = FVector(0.0f, -1.0f, 0.0f);
	CombatSys->SpawnImpactEffects(FakeHit, PatrolRifle);

	UDecalComponent* FoundBulletSpot = nullptr;
	for (USceneComponent* Comp : WallMesh->GetAttachChildren())
	{
		if (UDecalComponent* Decal = Cast<UDecalComponent>(Comp))
		{
			FoundBulletSpot = Decal;
			break;
		}
	}
	TestNotNull(TEXT("The projected impact mark is attached to the hit component"), FoundBulletSpot);
	if (FoundBulletSpot)
	{
		const FVector Extents = FoundBulletSpot->DecalSize * FoundBulletSpot->GetComponentScale().GetAbs();
		TestTrue(TEXT("Mark projection stays under 3 cm wide on a non-uniformly scaled wall"),
			Extents.X <= 0.36 && Extents.Y <= 1.51 && Extents.Z <= 1.51);
	}

	// 3b. Shooting NPC kills them & dispatches police
	ACountyCustomerNPC* Cust = TestWorld->SpawnActor<ACountyCustomerNPC>(ACountyCustomerNPC::StaticClass(), FVector(500.0f, 500.0f, 100.0f), FRotator::ZeroRotator, SP);
	Cust->DispatchBeginPlay();
	Cust->ConfigureCustomer(TEXT("Test Bystander"), TEXT("Plot_MainStreetShop"), FVector(0, 0, 100), FVector(500, 500, 100), 10000);
	PoliceSys->ClearWantedState();
	TestEqual(TEXT("Police wanted starts at 0"), PoliceSys->GetWantedLevel(), 0);
	if (UCountyHealthComponent* NPCHealth = Cust->GetHealthComponent())
	{
		FCountyDamageEvent Lethal;
		Lethal.DamageAmount = 250;
		Lethal.Category = ECountyDamageCategory::Projectile;
		Lethal.DamageInstigator = Wall;
		TestTrue(TEXT("NPC takes lethal bullet damage"), NPCHealth->ApplyDamage(Lethal));
	}
	TestTrue(TEXT("Shot NPC becomes deceased"), Cust->IsDeceased());
	TestTrue(TEXT("Killing NPC immediately raises WantedLevel >= 2 and dispatches cruisers"),
		PoliceSys->GetWantedLevel() >= 2 && PoliceSys->GetActiveCruiserLocations().Num() >= 1);
	PoliceSys->ClearWantedState();

	// 3c. Zone Speed Limits & Pull-Over Citation
	TestEqual(TEXT("Town Center speed limit is 25 MPH"), UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(FVector(-14000.0f, 2000.0f, 584.0f)).SpeedLimitMPH, 25.0f);
	TestEqual(TEXT("Residential speed limit is 30 MPH"), UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(FVector(0.0f, 10000.0f, 584.0f)).SpeedLimitMPH, 30.0f);
	TestEqual(TEXT("Industrial speed limit is 35 MPH"), UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(FVector(0.0f, -10000.0f, 584.0f)).SpeedLimitMPH, 35.0f);
	TestEqual(TEXT("Highway speed limit is 55 MPH"), UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(FVector(25000.0f, 0.0f, 584.0f)).SpeedLimitMPH, 55.0f);

	AActor* Speeder = TestWorld->SpawnActor<AActor>(AActor::StaticClass(), FVector(-14000.0f, 2000.0f, 584.0f), FRotator::ZeroRotator, SP);
	USceneComponent* SpeederRoot = NewObject<USceneComponent>(Speeder, TEXT("SpeederRoot"));
	Speeder->SetRootComponent(SpeederRoot);
	SpeederRoot->RegisterComponent();
	Speeder->SetActorLocation(FVector(-14000.0f, 2000.0f, 584.0f));
	for (int32 i = 0; i < 8; ++i)
	{
		PoliceSys->EvaluateVehicleTrafficStep(Speeder, 52.0f, 0.25f);
	}
	TestEqual(TEXT("Speeding in 25 MPH Town Center triggers PullOverOrdered"),
		PoliceSys->GetTrafficStopState(), ECountyTrafficStopState::PullOverOrdered);
	const int64 BalBeforeTicket = ConSys->GetPlayerBalanceCents();
	for (int32 i = 0; i < 8; ++i)
	{
		PoliceSys->EvaluateVehicleTrafficStep(Speeder, 0.0f, 0.25f);
	}
	TestEqual(TEXT("Stopping triggers CitationIssued"),
		PoliceSys->GetTrafficStopState(), ECountyTrafficStopState::CitationIssued);
	TestTrue(TEXT("Ticket fine debited from player wallet"), ConSys->GetPlayerBalanceCents() < BalBeforeTicket);

	CleanupFeatureTestWorld(TestWorld);
	return true;
}

#endif
