// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyRadioBroadcastSubsystem.h"

#include "Combat/CountyIntroSaveGame.h"
#include "Combat/CountyTownHall.h"
#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Construction/CountySaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Quests/CountyQuestSubsystem.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

namespace
{
	const TCHAR* RadioSegmentAssetPaths[6] = {
		TEXT("/Game/County/Audio/Radio/EC987_Seg01.EC987_Seg01"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg02.EC987_Seg02"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg03.EC987_Seg03"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg04.EC987_Seg04"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg05.EC987_Seg05"),
		TEXT("/Game/County/Audio/Radio/EC987_Seg06.EC987_Seg06")
	};
	constexpr const TCHAR* RadioMusicLoopPath = TEXT("/Game/County/Audio/Radio/EC987_MusicLoop.EC987_MusicLoop");

	constexpr float CountyBoundaryWestX = -5400.0f;
	constexpr float CountyBoundarySouthY = 4500.0f;
	constexpr float TownHallArrivalRadiusCm = 7600.0f;
	constexpr float MinHostIntroBeforeArrivalSyncSeconds = 65.0f;
	constexpr float TitleFadeInSeconds = 0.45f;
	constexpr float TitleHoldSeconds = 18.5f;
	constexpr float TitleFadeOutSeconds = 2.0f;

	const FVector IntroStartLocation(-2600.0f, 9200.0f, 608.0f);
	const FRotator IntroStartRotation(0.0f, 180.0f, 0.0f);

	// Scenic county drive-in tour ending squarely inside the Town Hall Parking Lot stall.
	const FVector CruiseWaypoints[10] = {
		FVector(-6200.0f, 9200.0f, 585.0f),
		FVector(-10000.0f, 9200.0f, 585.0f),
		FVector(-10000.0f, 14000.0f, 585.0f),
		FVector(-22000.0f, 14000.0f, 585.0f),
		FVector(-22000.0f, -12000.0f, 585.0f),
		FVector(-10000.0f, -12000.0f, 585.0f),
		FVector(-10000.0f, 0.0f, 585.0f),
		FVector(-22900.0f, 0.0f, 585.0f),
		FVector(-23550.0f, 950.0f, 585.0f),
		FVector(-23750.0f, 1650.0f, 585.0f)
	};
}

FVector UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation()
{
	// Inside the Town Hall open grand entrance lobby facing East (+X) onto Civic Plaza.
	return FVector(-25250.0f, -400.0f, 710.0f);
}

FVector UCountyRadioBroadcastSubsystem::GetTownHallParkingLocation()
{
	return CruiseWaypoints[9];
}

FVector UCountyRadioBroadcastSubsystem::GetCountyBoundaryGateLocation()
{
	return FVector(-5800.0f, 9200.0f, 584.0f);
}

bool UCountyRadioBroadcastSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCountyRadioBroadcastSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCountyRadioBroadcastSubsystem, STATGROUP_Tickables);
}

void UCountyRadioBroadcastSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadPersistentIntroState();
	if (bIntroBroadcastCompleted)
	{
		BroadcastState = ECountyIntroBroadcastState::AlreadyCompleted;
	}
	else
	{
		BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
	}
}

void UCountyRadioBroadcastSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.GetPhysicsScene())
	{
		return;
	}

	EnsureRadioAssetsLoaded();
	EnsureTownHallDeskSpawned();
	LoadPersistentIntroState();

	if (bIntroBroadcastCompleted)
	{
		BroadcastState = ECountyIntroBroadcastState::AlreadyCompleted;
		if (TownHallActor.IsValid())
		{
			TownHallActor->SetResidentRegisteredVisual(bResidentRegistered);
		}
	}
	else if (BroadcastState != ECountyIntroBroadcastState::PlayingSegments
		&& BroadcastState != ECountyIntroBroadcastState::PlayingFinale)
	{
		BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
	}
}

bool UCountyRadioBroadcastSubsystem::ShouldStartDriveInIntro() const
{
	const UWorld* World = GetWorld();
	return World
		&& World->GetPhysicsScene() != nullptr
		&& !bIntroBroadcastCompleted
		&& !bIntroBroadcastSkipped
		&& World->GetMapName().Contains(TEXT("Lvl_CountyDrivingSandbox"));
}

void UCountyRadioBroadcastSubsystem::BeginDriveInIntro(APawn* VehicleHost)
{
	bTaxiIntro = false;
	StartDriveInIntro(VehicleHost, false);
}

void UCountyRadioBroadcastSubsystem::BeginPlayerDrivenIntro(APawn* VehicleHost)
{
	bTaxiIntro = false;
	StartDriveInIntro(VehicleHost, true);
}

void UCountyRadioBroadcastSubsystem::BeginTaxiIntro(APawn* Taxi)
{
	if (!IsValid(Taxi) || !Taxi->HasAuthority() || GetWorld()->GetNetMode() != NM_Standalone)
	{
		return;
	}

	bTaxiIntro = true;
	bTaxiParkedAtTownHall = false;
	bIntroBroadcastCompleted = false;
	bIntroBroadcastSkipped = false;
	bTitleSequenceStarted = false;
	TitleOpacity = 0.0f;
	BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
	StartDriveInIntro(Taxi, false);
}

bool UCountyRadioBroadcastSubsystem::HasTaxiReachedTownHall() const
{
	// Exit cleanly once the taxi has arrived and parked at Town Hall so the player
	// is never trapped inside a stationary cab waiting on long audio segments.
	return bTaxiIntro && bTaxiParkedAtTownHall;
}

void UCountyRadioBroadcastSubsystem::EndTaxiIntro()
{
	bTaxiIntro = false;
	bTaxiParkedAtTownHall = false;
	bAutoCruiseActive = false;
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		UpdateVehicleSpeakerFilter(PC, BoundVehicleHost.Get());
	}
}

FTransform UCountyRadioBroadcastSubsystem::GetDriveInStartTransform()
{
	return FTransform(IntroStartRotation, IntroStartLocation);
}

void UCountyRadioBroadcastSubsystem::SetArrivalDocumentState(bool bWaiting, bool bIssued)
{
	bAwaitingArrivalDocument = bWaiting;
	bArrivalDocumentIssued = bIssued;
}

void UCountyRadioBroadcastSubsystem::StartDriveInIntro(APawn* VehicleHost, bool bPlayerDriven)
{
	EnsureRadioAssetsLoaded();
	bPlayerDrivenIntro = bPlayerDriven;
	if (VehicleHost)
	{
		if (!bPlayerDriven)
		{
			VehicleHost->SetActorLocationAndRotation(IntroStartLocation, IntroStartRotation, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(VehicleHost->GetRootComponent()))
		{
			RootPrim->SetPhysicsLinearVelocity(FVector::ZeroVector);
			RootPrim->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
		EnsureAudioComponentAttached(VehicleHost);
	}

	bAutoCruiseActive = !bPlayerDriven;
	bAwaitingArrivalDocument = false;
	CurrentCruiseWaypointIndex = 0;
	IntroPlayTime = 0.0f;

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		UpdateVehicleSpeakerFilter(PC, VehicleHost);
	}

	if (BroadcastState == ECountyIntroBroadcastState::PendingBoundary)
	{
		StartSegment(0);
	}
}

bool UCountyRadioBroadcastSubsystem::IsCinematicIntroActive() const
{
	return BroadcastState == ECountyIntroBroadcastState::PlayingSegments
		|| BroadcastState == ECountyIntroBroadcastState::PlayingFinale
		|| bAutoCruiseActive;
}

void UCountyRadioBroadcastSubsystem::NotifyManualDrivingInput()
{
	bAutoCruiseActive = false;
}

void UCountyRadioBroadcastSubsystem::ToggleAutoCruise()
{
	if (BroadcastState == ECountyIntroBroadcastState::PlayingSegments
		|| BroadcastState == ECountyIntroBroadcastState::PlayingFinale
		|| BroadcastState == ECountyIntroBroadcastState::PendingBoundary)
	{
		bAutoCruiseActive = !bAutoCruiseActive;
	}
	else
	{
		bAutoCruiseActive = false;
	}
}

void UCountyRadioBroadcastSubsystem::UpdateAutoCruiseStep(
	const FVector& CarPos,
	const float CarYawDeg,
	const float ForwardSpeedCmS,
	float& OutThrottle,
	float& OutSteering,
	float& OutBrake)
{
	OutThrottle = 0.0f;
	OutSteering = 0.0f;
	OutBrake = 0.0f;

	if (!bAutoCruiseActive)
	{
		return;
	}

	while (CurrentCruiseWaypointIndex < 9
		&& FVector::Dist2D(CarPos, CruiseWaypoints[CurrentCruiseWaypointIndex]) < 1050.0f)
	{
		++CurrentCruiseWaypointIndex;
	}

	const FVector& Target = CruiseWaypoints[FMath::Clamp(CurrentCruiseWaypointIndex, 0, 9)];
	const float DistToFinal = FVector::Dist2D(CarPos, CruiseWaypoints[9]);
	if (CurrentCruiseWaypointIndex >= 9 && DistToFinal < 650.0f)
	{
		// Arrived squarely inside the Town Hall parking stall: park without triggering reverse.
		bAutoCruiseActive = false;
		bTaxiParkedAtTownHall = bTaxiIntro;
		OutBrake = 1.0f;
		return;
	}

	const FVector ToTarget = (Target - CarPos).GetSafeNormal2D();
	const float TargetYawDeg = ToTarget.Rotation().Yaw;
	const float YawDelta = FMath::FindDeltaAngleDegrees(CarYawDeg, TargetYawDeg);
	OutSteering = FMath::Clamp(YawDelta / 28.0f, -1.0f, 1.0f);

	const float TurnSlowdown = FMath::GetMappedRangeValueClamped(FVector2D(8.0f, 55.0f), FVector2D(1350.0f, 650.0f), FMath::Abs(YawDelta));
	const float PlazaSlowdown = (CurrentCruiseWaypointIndex >= 7)
		? FMath::GetMappedRangeValueClamped(FVector2D(550.0f, 4200.0f), FVector2D(340.0f, 1350.0f), DistToFinal)
		: 1350.0f;
	const float DesiredSpeed = FMath::Min(TurnSlowdown, PlazaSlowdown);

	if (ForwardSpeedCmS < DesiredSpeed - 120.0f)
	{
		OutThrottle = 0.68f;
	}
	else if (ForwardSpeedCmS > DesiredSpeed + 180.0f)
	{
		OutBrake = 0.45f;
	}
	else
	{
		OutThrottle = 0.28f;
	}
}

void UCountyRadioBroadcastSubsystem::EnsureRadioAssetsLoaded()
{
	if (SegmentWaves.Num() != 6)
	{
		SegmentWaves.Reset(6);
		for (const TCHAR* AssetPath : RadioSegmentAssetPaths)
		{
			SegmentWaves.Add(LoadObject<USoundWave>(nullptr, AssetPath));
		}
	}

	if (!MusicLoopWave)
	{
		MusicLoopWave = LoadObject<USoundWave>(nullptr, RadioMusicLoopPath);
		if (MusicLoopWave)
		{
			MusicLoopWave->bLooping = true;
		}
	}

	if (!VehicleSpeakerAttenuation)
	{
		VehicleSpeakerAttenuation = NewObject<USoundAttenuation>(this, TEXT("VehicleSpeakerAttenuation"));
		if (VehicleSpeakerAttenuation)
		{
			FSoundAttenuationSettings& Settings = VehicleSpeakerAttenuation->Attenuation;
			Settings.bAttenuate = true;
			Settings.bSpatialize = true;
			Settings.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
			Settings.AttenuationShape = EAttenuationShape::Sphere;
			Settings.AttenuationShapeExtents = FVector(220.0f, 0.0f, 0.0f);
			Settings.FalloffDistance = 4200.0f;
			Settings.dBAttenuationAtMax = -48.0f;
		}
	}
}

void UCountyRadioBroadcastSubsystem::EnsureTownHallDeskSpawned()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ACountyTownHall> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			TownHallActor = *It;
			return;
		}
	}

	if (World->GetNetMode() == NM_Client)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TownHallActor = World->SpawnActor<ACountyTownHall>(
		ACountyTownHall::StaticClass(), GetTownHallDeskLocation(), FRotator::ZeroRotator, SpawnParams);
}

void UCountyRadioBroadcastSubsystem::CaptureCheckpointState(bool& bOutComplete, bool& bOutSkipped, bool& bOutRegistered) const
{
	bOutComplete = bIntroBroadcastCompleted;
	bOutSkipped = bIntroBroadcastSkipped;
	bOutRegistered = bResidentRegistered;
}

void UCountyRadioBroadcastSubsystem::RestoreCheckpointState(bool bComplete, bool bSkipped, bool bRegistered)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	bIntroBroadcastCompleted = bComplete;
	bIntroBroadcastSkipped = bSkipped;
	bResidentRegistered = bRegistered;
	bTaxiIntro = false;
	bTaxiParkedAtTownHall = false;
	bAutoCruiseActive = false;
	BroadcastState = (bComplete || bSkipped)
		? ECountyIntroBroadcastState::AlreadyCompleted : ECountyIntroBroadcastState::PendingBoundary;
	if (TownHallActor.IsValid())
	{
		TownHallActor->SetResidentRegisteredVisual(bRegistered);
	}
}

void UCountyRadioBroadcastSubsystem::LoadPersistentIntroState()
{
	const UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	const UCountySaveSubsystem* Saves = Instance ? Instance->GetSubsystem<UCountySaveSubsystem>() : nullptr;
	if (Saves && Saves->IsManagedWorld(GetWorld()))
	{
		return;
	}
	if (UGameplayStatics::DoesSaveGameExist(UCountyIntroSaveGame::DefaultSlotName, UCountyIntroSaveGame::DefaultUserIndex))
	{
		if (const UCountyIntroSaveGame* Loaded = Cast<UCountyIntroSaveGame>(
			UGameplayStatics::LoadGameFromSlot(UCountyIntroSaveGame::DefaultSlotName, UCountyIntroSaveGame::DefaultUserIndex)))
		{
			bIntroBroadcastCompleted = Loaded->bIntroBroadcastCompleted;
			bIntroBroadcastSkipped = Loaded->bIntroBroadcastSkipped;
			bResidentRegistered = Loaded->bResidentRegistered;
			return;
		}
	}
	bIntroBroadcastCompleted = false;
	bIntroBroadcastSkipped = false;
	bResidentRegistered = false;
}

void UCountyRadioBroadcastSubsystem::SavePersistentIntroState()
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}
	const UGameInstance* Instance = World->GetGameInstance();
	if (UCountySaveSubsystem* Saves = Instance ? Instance->GetSubsystem<UCountySaveSubsystem>() : nullptr)
	{
		if (Saves->IsManagedWorld(World))
		{
			Saves->RequestAutosave(World);
			return;
		}
	}
	UCountyIntroSaveGame* SaveObj = Cast<UCountyIntroSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UCountyIntroSaveGame::StaticClass()));
	if (!SaveObj)
	{
		return;
	}
	SaveObj->bIntroBroadcastCompleted = bIntroBroadcastCompleted;
	SaveObj->bIntroBroadcastSkipped = bIntroBroadcastSkipped;
	SaveObj->bResidentRegistered = bResidentRegistered;
	UGameplayStatics::SaveGameToSlot(SaveObj, UCountyIntroSaveGame::DefaultSlotName, UCountyIntroSaveGame::DefaultUserIndex);
}

APawn* UCountyRadioBroadcastSubsystem::ResolveVehicleSpeakerHost(APlayerController* PlayerController) const
{
	if (!PlayerController)
	{
		return nullptr;
	}
	APawn* ActivePawn = PlayerController->GetPawn();
	if (ActivePawn && ActivePawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		return ActivePawn;
	}
	if (BoundVehicleHost.IsValid())
	{
		return BoundVehicleHost.Get();
	}
	if (const UWorld* World = GetWorld())
	{
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			APawn* Candidate = *It;
			if (IsValid(Candidate) && Candidate->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
			{
				return Candidate;
			}
		}
	}
	return nullptr;
}

void UCountyRadioBroadcastSubsystem::EnsureAudioComponentAttached(APawn* VehicleHost)
{
	if (!VehicleHost || !VehicleHost->GetRootComponent())
	{
		return;
	}

	if (RadioAudioComponent && BoundVehicleHost.Get() == VehicleHost)
	{
		return;
	}

	if (RadioAudioComponent)
	{
		RadioAudioComponent->Stop();
		RadioAudioComponent->DestroyComponent();
		RadioAudioComponent = nullptr;
	}

	BoundVehicleHost = VehicleHost;
	RadioAudioComponent = NewObject<UAudioComponent>(VehicleHost, TEXT("EnterpriseCountyRadioSpeaker"));
	if (!RadioAudioComponent)
	{
		return;
	}
	RadioAudioComponent->bAutoActivate = false;
	RadioAudioComponent->bIsUISound = false;
	RadioAudioComponent->bAllowSpatialization = true;
	RadioAudioComponent->AttenuationSettings = VehicleSpeakerAttenuation;
	RadioAudioComponent->RegisterComponent();
	RadioAudioComponent->AttachToComponent(
		VehicleHost->GetRootComponent(),
		FAttachmentTransformRules::KeepRelativeTransform);
	RadioAudioComponent->SetRelativeLocation(FVector(75.0f, 0.0f, 105.0f));
}

void UCountyRadioBroadcastSubsystem::UpdateVehicleSpeakerFilter(APlayerController* PlayerController, APawn* VehicleHost)
{
	if (!RadioAudioComponent || !PlayerController)
	{
		return;
	}
	const APawn* PlayerPawn = PlayerController->GetPawn();
	const bool bTaxiPassengerAttached = bTaxiIntro && BoundVehicleHost.Get() == VehicleHost
		&& PlayerPawn && PlayerPawn->GetAttachParentActor() == VehicleHost;
	const bool bPlayerInsideVehicle = VehicleHost && (PlayerPawn == VehicleHost || bTaxiPassengerAttached);
	RadioAudioComponent->SetLowPassFilterEnabled(true);
	if (bPlayerInsideVehicle)
	{
		// Clear inside-cabin stereo radio speaker presence regardless of chase camera boom distance.
		RadioAudioComponent->bAllowSpatialization = false;
		RadioAudioComponent->bOverrideAttenuation = true;
		RadioAudioComponent->AttenuationOverrides.bAttenuate = false;
		RadioAudioComponent->AttenuationOverrides.bSpatialize = false;
		RadioAudioComponent->SetVolumeMultiplier(1.85f);
		RadioAudioComponent->SetLowPassFilterFrequency(9500.0f);
	}
	else
	{
		// Realistic distance-attenuated & door-muffled exterior vehicle speaker when player steps out.
		RadioAudioComponent->bOverrideAttenuation = false;
		RadioAudioComponent->bAllowSpatialization = true;
		RadioAudioComponent->AttenuationSettings = VehicleSpeakerAttenuation;
		RadioAudioComponent->SetVolumeMultiplier(0.95f);
		RadioAudioComponent->SetLowPassFilterFrequency(880.0f);
	}
}

void UCountyRadioBroadcastSubsystem::StartSegment(const int32 SegmentIndex)
{
	if (!SegmentWaves.IsValidIndex(SegmentIndex))
	{
		FinishBroadcast(false);
		return;
	}
	CurrentSegmentIndex = SegmentIndex;
	CurrentSegmentElapsed = 0.0f;
	USoundWave* Wave = SegmentWaves[SegmentIndex];
	CurrentSegmentDuration = (Wave && Wave->Duration > 0.1f) ? Wave->Duration : 22.0f;

	if (RadioAudioComponent && Wave)
	{
		RadioAudioComponent->SetSound(Wave);
		RadioAudioComponent->Play(0.0f);
		UE_LOG(LogTemp, Display, TEXT("EC 98.7: playing existing broadcast segment %d/6 (%s, %.2f seconds)."),
			SegmentIndex + 1, *GetNameSafe(Wave), CurrentSegmentDuration);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("EC 98.7: segment %d could not start (speaker=%d wave=%d)."),
			SegmentIndex + 1, IsValid(RadioAudioComponent), IsValid(Wave));
	}

	if (SegmentIndex == 5)
	{
		BroadcastState = ECountyIntroBroadcastState::PlayingFinale;
		bTitleSequenceStarted = true;
		TitleSequenceTimer = 0.0f;
	}
	else
	{
		BroadcastState = ECountyIntroBroadcastState::PlayingSegments;
	}
}

void UCountyRadioBroadcastSubsystem::StartRegularRadioMusic()
{
	if (RadioAudioComponent && MusicLoopWave)
	{
		if (RadioAudioComponent->Sound != MusicLoopWave || !RadioAudioComponent->IsPlaying())
		{
			RadioAudioComponent->SetSound(MusicLoopWave);
			RadioAudioComponent->Play(0.0f);
		}
	}
}

void UCountyRadioBroadcastSubsystem::FinishBroadcast(const bool bWasSkipped)
{
	if (BroadcastState == ECountyIntroBroadcastState::CompletedMusic || BroadcastState == ECountyIntroBroadcastState::Skipped)
	{
		return;
	}
	// A taxi can finish the broadcast before reaching its parking stall.
	if (!bTaxiIntro)
	{
		bAutoCruiseActive = false;
	}
	bIntroBroadcastCompleted = true;
	bIntroBroadcastSkipped = bWasSkipped;
	BroadcastState = bWasSkipped ? ECountyIntroBroadcastState::Skipped : ECountyIntroBroadcastState::CompletedMusic;
	if (!bWasSkipped && !bTitleSequenceStarted)
	{
		bTitleSequenceStarted = true;
		TitleSequenceTimer = 0.0f;
	}
	else if (bWasSkipped)
	{
		bTitleSequenceStarted = false;
		TitleOpacity = 0.0f;
	}
	SavePersistentIntroState();
	StartRegularRadioMusic();
}

void UCountyRadioBroadcastSubsystem::SkipIntroBroadcast()
{
	if (!bTaxiIntro)
	{
		bAutoCruiseActive = false;
	}
	if (BroadcastState == ECountyIntroBroadcastState::PendingBoundary
		|| BroadcastState == ECountyIntroBroadcastState::PlayingSegments
		|| BroadcastState == ECountyIntroBroadcastState::PlayingFinale)
	{
		if (RadioAudioComponent)
		{
			RadioAudioComponent->Stop();
		}
		FinishBroadcast(true);
	}
}

void UCountyRadioBroadcastSubsystem::ResetAndReplayIntro()
{
	bIntroBroadcastCompleted = false;
	bIntroBroadcastSkipped = false;
	bResidentRegistered = false;
	bTaxiIntro = false;
	bTaxiParkedAtTownHall = false;
	bAutoCruiseActive = false;
	bTitleSequenceStarted = false;
	TitleSequenceTimer = 0.0f;
	TitleOpacity = 0.0f;
	IntroPlayTime = 0.0f;
	CurrentSegmentIndex = -1;
	BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
	if (RadioAudioComponent)
	{
		RadioAudioComponent->Stop();
	}
	if (TownHallActor.IsValid())
	{
		TownHallActor->SetResidentRegisteredVisual(false);
	}
	SavePersistentIntroState();
}

void UCountyRadioBroadcastSubsystem::CompleteResidentRegistration(AActor* Interactor)
{
	if (bResidentRegistered)
	{
		return;
	}
	bResidentRegistered = true;
	RegistrationToastTimer = 6.0f;
	if (!bIntroBroadcastCompleted)
	{
		FinishBroadcast(true);
	}
	else
	{
		SavePersistentIntroState();
	}
	if (TownHallActor.IsValid())
	{
		TownHallActor->SetResidentRegisteredVisual(true);
	}
}

bool UCountyRadioBroadcastSubsystem::HasCrossedCountyBoundary(const FVector& Location) const
{
	return Location.X <= CountyBoundaryWestX || Location.Y <= CountyBoundarySouthY;
}

bool UCountyRadioBroadcastSubsystem::IsNearTownHallArrival(const FVector& Location) const
{
	return FVector::Dist2D(Location, GetTownHallDeskLocation()) <= TownHallArrivalRadiusCm;
}

void UCountyRadioBroadcastSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	if (!World || DeltaTime <= 0.0f)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	APawn* VehicleHost = ResolveVehicleSpeakerHost(PC);
	if (VehicleHost)
	{
		EnsureAudioComponentAttached(VehicleHost);
		UpdateVehicleSpeakerFilter(PC, VehicleHost);
	}

	if (RegistrationToastTimer > 0.0f)
	{
		RegistrationToastTimer = FMath::Max(0.0f, RegistrationToastTimer - DeltaTime);
	}

	if (bTitleSequenceStarted)
	{
		TitleSequenceTimer += DeltaTime;
		if (TitleSequenceTimer < TitleFadeInSeconds)
		{
			TitleOpacity = TitleSequenceTimer / TitleFadeInSeconds;
		}
		else if (TitleSequenceTimer < TitleFadeInSeconds + TitleHoldSeconds)
		{
			TitleOpacity = 1.0f;
		}
		else if (TitleSequenceTimer < TitleFadeInSeconds + TitleHoldSeconds + TitleFadeOutSeconds)
		{
			const float T = TitleSequenceTimer - (TitleFadeInSeconds + TitleHoldSeconds);
			TitleOpacity = 1.0f - (T / TitleFadeOutSeconds);
		}
		else
		{
			TitleOpacity = 0.0f;
			bTitleSequenceStarted = false;
		}
	}

	const FVector PlayerLoc = PlayerPawn ? PlayerPawn->GetActorLocation() : FVector::ZeroVector;
	const UCountyQuestSubsystem* Quests = World->GetSubsystem<UCountyQuestSubsystem>();

	switch (BroadcastState)
	{
	case ECountyIntroBroadcastState::PendingBoundary:
		// Boundary detection belongs to the county arrival drive. The separate
		// crash/funeral/airport film reuses a world and player controller, but must
		// stay silent until the taxi starts the existing EC 98.7 broadcast.
		if (ShouldStartDriveInIntro() && !bAwaitingArrivalDocument && !(Quests && Quests->IsAwaitingIntroTaxi())
			&& PlayerPawn && HasCrossedCountyBoundary(PlayerLoc))
		{
			StartSegment(0);
		}
		break;

	case ECountyIntroBroadcastState::PlayingSegments:
		IntroPlayTime += DeltaTime;
		CurrentSegmentElapsed += DeltaTime;
		// Do NOT abruptly chop a playing radio segment mid-sentence during the taxi ride!
		// Only fast-sync to the arrival finale if the player is manually driving straight to Town Hall.
		if (!bTaxiIntro && bPlayerDrivenIntro && PlayerPawn && IsNearTownHallArrival(PlayerLoc))
		{
			StartSegment(5);
			break;
		}
		if (CurrentSegmentElapsed >= CurrentSegmentDuration)
		{
			// Trim trailing EC987_Seg06 (~27s sign-off) so the intro broadcast ends
			// ~30 seconds shorter after Seg05 wraps up cleanly.
			if (CurrentSegmentIndex + 1 < 5)
			{
				StartSegment(CurrentSegmentIndex + 1);
			}
			else
			{
				FinishBroadcast(false);
			}
		}
		break;

	case ECountyIntroBroadcastState::PlayingFinale:
		CurrentSegmentElapsed += DeltaTime;
		if (CurrentSegmentElapsed >= CurrentSegmentDuration)
		{
			FinishBroadcast(false);
		}
		break;

	case ECountyIntroBroadcastState::AlreadyCompleted:
		if (PC && PlayerPawn == VehicleHost)
		{
			StartRegularRadioMusic();
		}
		break;

	case ECountyIntroBroadcastState::CompletedMusic:
	case ECountyIntroBroadcastState::Skipped:
		if (PC && PlayerPawn == VehicleHost)
		{
			StartRegularRadioMusic();
		}
		break;
	}
}

void UCountyRadioBroadcastSubsystem::GetHUDDisplayState(
	FText& OutObjectiveText,
	FText& OutRadioStatusText,
	bool& bOutShowTitleCard,
	float& OutTitleOpacity,
	bool& bOutCinematicBars) const
{
	bOutShowTitleCard = bTitleSequenceStarted && TitleOpacity > 0.01f;
	OutTitleOpacity = FMath::Clamp(TitleOpacity, 0.0f, 1.0f);
	bOutCinematicBars = OwnsDrivingControls() || bOutShowTitleCard;

	if (bAwaitingArrivalDocument)
	{
		OutObjectiveText = bArrivalDocumentIssued
			? NSLOCTEXT("CountyArrival", "EnterCar", "Walk to the parked car and press E to enter.")
			: NSLOCTEXT("CountyArrival", "CollectDocument", "Walk up to the arrival attendant and press E to collect your ID.");
		return;
	}
	if (bPlayerDrivenIntro && IsCinematicIntroActive())
	{
		OutObjectiveText = NSLOCTEXT("CountyArrival", "DriveToHall", "Drive to Town Hall and park.");
		OutRadioStatusText = NSLOCTEXT("CountyArrival", "Radio", "EC 98.7 FM · The Voice of Enterprise County");
		return;
	}
	if (bTaxiIntro && IsCinematicIntroActive())
	{
		OutRadioStatusText = NSLOCTEXT("CountyArrival", "Radio", "EC 98.7 FM · The Voice of Enterprise County");
		return;
	}
	if (const UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
		Quests && Quests->IsAwaitingIntroTaxi())
	{
		return;
	}

	// Objective stays hidden until the broadcast concludes or is skipped.
	if (BroadcastState == ECountyIntroBroadcastState::CompletedMusic
		|| BroadcastState == ECountyIntroBroadcastState::Skipped
		|| BroadcastState == ECountyIntroBroadcastState::AlreadyCompleted)
	{
		if (!bResidentRegistered)
		{
			const UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
			if (!Quests || !Quests->IsAwaitingMayorGreeting())
			{
				OutObjectiveText = FText::FromString(TEXT("OBJECTIVE: Enter Town Hall and register as a resident."));
			}
		}
		else if (RegistrationToastTimer > 0.0f)
		{
			OutObjectiveText = FText::FromString(TEXT("RESIDENT REGISTERED: Welcome to Enterprise County."));
		}
		else
		{
			OutObjectiveText = FText::GetEmpty();
		}
	}
	else
	{
		OutObjectiveText = FText::GetEmpty();
	}

	switch (BroadcastState)
	{
	case ECountyIntroBroadcastState::PendingBoundary:
		OutRadioStatusText = FText::FromString(TEXT("Drive west past the County Limits sign to tune in EC 98.7 FM"));
		break;
	case ECountyIntroBroadcastState::PlayingSegments:
	case ECountyIntroBroadcastState::PlayingFinale:
		OutRadioStatusText = FText::FromString(TEXT("EC 98.7 FM · The Voice of Enterprise County"));
		break;
	default:
		OutRadioStatusText = FText::FromString(TEXT("EC 98.7 FM · Americana Radio"));
		break;
	}
}
