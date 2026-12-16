// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyRadioBroadcastSubsystem.h"

#include "Combat/CountyIntroSaveGame.h"
#include "Combat/CountyTownHall.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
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
	constexpr float MinHostIntroBeforeArrivalSyncSeconds = 12.0f;
	constexpr float TitleFadeInSeconds = 1.2f;
	constexpr float TitleHoldSeconds = 6.0f;
	constexpr float TitleFadeOutSeconds = 1.6f;
}

FVector UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation()
{
	return FVector(-24150.0f, 0.0f, 587.0f);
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
	else
	{
		BroadcastState = ECountyIntroBroadcastState::PendingBoundary;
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
			Settings.AttenuationShapeExtents = FVector(180.0f, 0.0f, 0.0f);
			Settings.FalloffDistance = 4200.0f;
			Settings.dBAttenuationAtMax = -52.0f;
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

void UCountyRadioBroadcastSubsystem::LoadPersistentIntroState()
{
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
	if (ActivePawn && ActivePawn->GetClass()->GetName().Contains(TEXT("Vehicle")))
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
			if (IsValid(Candidate) && Candidate->GetClass()->GetName().Contains(TEXT("Vehicle")))
			{
				return Candidate;
			}
		}
	}
	return ActivePawn;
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
	const bool bPlayerInsideVehicle = VehicleHost && PlayerController->GetPawn() == VehicleHost;
	RadioAudioComponent->SetLowPassFilterEnabled(true);
	if (bPlayerInsideVehicle)
	{
		// Realistic car radio cabin equalization while seated inside.
		RadioAudioComponent->SetVolumeMultiplier(1.0f);
		RadioAudioComponent->SetLowPassFilterFrequency(14500.0f);
	}
	else
	{
		// Muffled exterior vehicle-speaker attenuation when player steps out of the car.
		RadioAudioComponent->SetVolumeMultiplier(0.72f);
		RadioAudioComponent->SetLowPassFilterFrequency(920.0f);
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
			RadioAudioComponent->SetVolumeMultiplier(0.55f);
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

	switch (BroadcastState)
	{
	case ECountyIntroBroadcastState::PendingBoundary:
		if (PlayerPawn && HasCrossedCountyBoundary(PlayerLoc))
		{
			StartSegment(0);
		}
		break;

	case ECountyIntroBroadcastState::PlayingSegments:
		IntroPlayTime += DeltaTime;
		CurrentSegmentElapsed += DeltaTime;
		if (PlayerPawn && IsNearTownHallArrival(PlayerLoc) && IntroPlayTime >= MinHostIntroBeforeArrivalSyncSeconds)
		{
			// Synchronize the final arrival segment as the player drives up to Town Hall.
			StartSegment(5);
			break;
		}
		if (CurrentSegmentElapsed >= CurrentSegmentDuration)
		{
			if (CurrentSegmentIndex + 1 < 5)
			{
				StartSegment(CurrentSegmentIndex + 1);
			}
			else
			{
				StartSegment(5);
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
	float& OutTitleOpacity) const
{
	bOutShowTitleCard = bTitleSequenceStarted && TitleOpacity > 0.01f;
	OutTitleOpacity = FMath::Clamp(TitleOpacity, 0.0f, 1.0f);

	// Objective stays hidden until the broadcast concludes or is skipped.
	if (BroadcastState == ECountyIntroBroadcastState::CompletedMusic
		|| BroadcastState == ECountyIntroBroadcastState::Skipped
		|| BroadcastState == ECountyIntroBroadcastState::AlreadyCompleted)
	{
		if (!bResidentRegistered)
		{
			OutObjectiveText = FText::FromString(TEXT("OBJECTIVE: Enter Town Hall and register as a resident."));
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
		OutRadioStatusText = FText::FromString(TEXT("EC 98.7 FM · Voice of Enterprise County  ·  [K] Skip Broadcast"));
		break;
	default:
		OutRadioStatusText = FText::FromString(TEXT("EC 98.7 FM · Americana Radio"));
		break;
	}
}
