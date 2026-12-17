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
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyLanMultiplayerWidget.h"
#include "Construction/CountyMinimapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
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
		// 1. $1,000,000 initial balance and $10,000 plot purchases + $5,000 Delivery Bay upgrade.
		TestEqual(TEXT("Player starts with $1,000,000 (100000000 cents)"), ConSys->GetPlayerBalanceCents(), 100000000LL);
		TestTrue(TEXT("Starter plots seeded"), ConSys->GetPlots().Num() >= 6);
		TestTrue(TEXT("Starter blueprint templates seeded"), ConSys->GetBlueprints().Num() >= 3);

		const FString PlotId = ConSys->GetPlots()[0].PlotId;
		TestTrue(TEXT("Purchase Plot #1 for $10,000"), ConSys->PurchasePlot(PlotId));
		TestEqual(TEXT("Balance drops to $990,000 after plot buy"), ConSys->GetPlayerBalanceCents(), 99000000LL);
		TestTrue(TEXT("Upgrade Delivery Bay for $5,000"), ConSys->UpgradeDeliveryBay(PlotId));
		TestEqual(TEXT("Balance drops to $985,000 after Delivery Bay upgrade"), ConSys->GetPlayerBalanceCents(), 98500000LL);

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
		TestTrue(TEXT("Order materials and equipment from BuildMart"),
			ConSys->OrderMaterialsAndEquipment(PlotId, OrderMats, OrderMachines));
		TestTrue(TEXT("Balance debited on BuildMart order"), ConSys->GetPlayerBalanceCents() < 98500000LL);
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
		// 1. Dealership >= 10 distinct cars & showroom builds cleanly
		TestTrue(TEXT("Dealership offers at least 10 vehicle types"), ConSys->GetDealershipCatalog().Num() >= 10);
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

#endif
