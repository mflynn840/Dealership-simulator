// Copyright Epic Games, Inc. All Rights Reserved.

#include "TP_VehicleAdvPlayerController.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatHUDWidget.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Construction/CountySaveSubsystem.h"
#include "County/CountyDealershipVehiclePawn.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "CountySimUI/CharacterCustomizationWidget.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Animation/AnimSequence.h"
#include "Combat/CountyTownHall.h"
#include "EngineUtils.h"
#include "Opening/CountyOpeningSequence.h"
#include "Opening/CountyRegionalAirport.h"
#include "Quests/CountyQuestContact.h"
#include "Quests/CountyQuestSubsystem.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdv.h"
#include "TP_VehicleAdvPawn.h"

#define LOCTEXT_NAMESPACE "CountyOpeningFlow"

namespace
{
	bool bMayorWasTickEnabled = false;
	bool bMayorWalkAnimActive = false;
	bool bMayorDoorsReleased = false;
	FVector MayorLastWorldPos = FVector::ZeroVector;
	TWeakObjectPtr<UAnimSequence> CachedMayorWalkAnim;
	TWeakObjectPtr<UAnimSequence> CachedMayorIdleAnim;

	void SetTownHallDoorsForced(UWorld* World, const bool bForceOpen)
	{
		if (!World)
		{
			return;
		}
		for (TActorIterator<ACountyTownHall> It(World); It; ++It)
		{
			It->SetForceDoorsOpen(bForceOpen);
		}
	}

	bool TraceCharacterGroundZ(UWorld* World, const FVector& XYPos, const float HalfHeight,
		const AActor* IgnoreA, const AActor* IgnoreB, const AActor* IgnoreC, float& OutZ)
	{
		if (!World)
		{
			return false;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyMayorGround), false);
		if (IgnoreA) { Params.AddIgnoredActor(IgnoreA); }
		if (IgnoreB) { Params.AddIgnoredActor(IgnoreB); }
		if (IgnoreC) { Params.AddIgnoredActor(IgnoreC); }
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, XYPos + FVector(0.f, 0.f, 350.f), XYPos - FVector(0.f, 0.f, 800.f), ECC_Visibility, Params))
		{
			OutZ = Hit.Location.Z + HalfHeight;
			return true;
		}
		return false;
	}

	void EnsureMayorAnimsLoaded()
	{
		if (!CachedMayorWalkAnim.IsValid())
		{
			CachedMayorWalkAnim = LoadObject<UAnimSequence>(nullptr,
				TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
		}
		if (!CachedMayorIdleAnim.IsValid())
		{
			CachedMayorIdleAnim = LoadObject<UAnimSequence>(nullptr,
				TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
		}
	}
}

bool ATP_VehicleAdvPlayerController::IsOpeningOverlayBlockingPlay() const
{
	return OpeningStep == EOpeningStep::Film || OpeningStep == EOpeningStep::CharacterCreation
		|| OpeningStep == EOpeningStep::AirportLanding || OpeningStep == EOpeningStep::TaxiWalk
		|| OpeningStep == EOpeningStep::Taxi || OpeningStep == EOpeningStep::MayorGreeting;
}

bool ATP_VehicleAdvPlayerController::CheckOpeningDoubleSpace(const FText& PromptText)
{
	if (!WasInputKeyJustPressed(EKeys::SpaceBar) || !GetWorld())
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - OpeningLastSpaceTime <= 0.65)
	{
		OpeningLastSpaceTime = -10.0;
		return true;
	}
	OpeningLastSpaceTime = Now;
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->ShowObjective(PromptText, LOCTEXT("DoubleSpaceHint", "Press SPACE again to skip."));
	}
	return false;
}

bool ATP_VehicleAdvPlayerController::SpawnOpeningTaxi()
{
	if (OpeningTaxi.IsValid())
	{
		return true;
	}
	if (!GetWorld() || !OpeningAirport.IsValid())
	{
		return false;
	}

	const FTransform SpawnTransform = UCountyRadioBroadcastSubsystem::GetDriveInStartTransform();
	FActorSpawnParameters Spawn;
	Spawn.Owner = this;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyDealershipVehiclePawn* Taxi = GetWorld()->SpawnActor<ACountyDealershipVehiclePawn>(
		ACountyDealershipVehiclePawn::StaticClass(), SpawnTransform, Spawn);
	if (!Taxi)
	{
		return false;
	}

	Taxi->ConfigureModelVariant(TEXT("Enterprise County Taxi"), TEXT("Taxi"), FLinearColor(0.96f, 0.63f, 0.06f), 220);
	Taxi->Tags.AddUnique(TEXT("OpeningTaxi"));
	// The dealership preview pawn has no authored engine curve by default, which
	// leaves Chaos with NaN torque and makes the chauffeur's throttle a no-op.
	// Reuse the curve already assigned to the County cargo van.
	if (UChaosWheeledVehicleMovementComponent* Movement = Taxi->GetChaosVehicleMovement())
	{
		// The chauffeur is a cinematic NPC and the player remains the passenger, so
		// this pawn has no local controller. Chaos otherwise ignores all input on an
		// unpossessed vehicle, including the server-authored cruise throttle below.
		Movement->SetRequiresControllerForInputs(false);
		if (UCurveFloat* TorqueCurve = LoadObject<UCurveFloat>(nullptr,
			TEXT("/Game/VehicleTemplate/Blueprints/OffroadCar/FC_OffroadCar_Torque.FC_OffroadCar_Torque")))
		{
			Movement->EngineSetup.TorqueCurve.ExternalCurve = TorqueCurve;
			Movement->EngineSetup.EngineIdleRPM = 900.0f;
			Movement->EngineSetup.MaxTorque = 430.0f;
			Movement->EngineSetup.MaxRPM = 4200.0f;
			Movement->TransmissionSetup.bUseAutomaticGears = true;
			// ATP_VehicleAdvPawn's default vehicle is spawned without an engine curve,
			// which makes Chaos disable mechanical simulation. Recreating the physics
			// state alone does not restore that flag after the runtime curve is added.
			Movement->EnableMechanicalSim(true);
			// ConfigureModelVariant swaps wheel classes after the base transmission
			// profile is first applied. Recompute ratios from the final taxi wheels and
			// engine curve before rebuilding the live Chaos vehicle.
			Taxi->RefreshVehicleDynamicsSetup();
			UE_LOG(LogTP_VehicleAdv, Display,
				TEXT("CountyOpening: refreshed taxi Chaos physics with engine curve %s, %.0f Nm, %.0f RPM."),
				*GetNameSafe(TorqueCurve), Movement->EngineSetup.MaxTorque, Movement->EngineSetup.MaxRPM);
		}
		else
		{
			UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: taxi torque curve could not be loaded; the NPC ride cannot move."));
		}
	}

	// Place upright horizontal TAXI lettering flush on front & rear faces of the Blender roof lightbox
	// (centered at local X=4, Y=0, Z=156; half-extents 12 x 36 x 8 cm).
	// UTextRenderComponent reads along +Y with face normal +X and up +Z!
	const TPair<FVector, FRotator> SignFaces[] = {
		TPair<FVector, FRotator>(FVector(16.6f, 0.0f, 156.0f), FRotator(0.0f, 0.0f, 0.0f)),
		TPair<FVector, FRotator>(FVector(-8.6f, 0.0f, 156.0f), FRotator(0.0f, 180.0f, 0.0f))};
	for (int32 SideIndex = 0; SideIndex < UE_ARRAY_COUNT(SignFaces); ++SideIndex)
	{
		const FName ComponentName(*FString::Printf(TEXT("CountyTaxiRoofText_%d"), SideIndex));
		UTextRenderComponent* TaxiSign = NewObject<UTextRenderComponent>(Taxi, ComponentName);
		TaxiSign->SetupAttachment(Taxi->GetRootComponent());
		TaxiSign->SetText(FText::FromString(TEXT("TAXI")));
		TaxiSign->SetWorldSize(11.5f);
		TaxiSign->SetHorizontalAlignment(EHTA_Center);
		TaxiSign->SetVerticalAlignment(EVRTA_TextCenter);
		TaxiSign->SetTextRenderColor(FColor(24, 22, 18));
		TaxiSign->SetRelativeLocation(SignFaces[SideIndex].Key);
		TaxiSign->SetRelativeRotation(SignFaces[SideIndex].Value);
		TaxiSign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TaxiSign->RegisterComponent();
	}

	ParkVehicleSafely(Taxi);
	OpeningTaxi = Taxi;
	return true;
}

bool ATP_VehicleAdvPlayerController::BeginOpeningTaxiRide()
{
	if (!SpawnOpeningTaxi())
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: taxi sedan could not be spawned for the automatic ride."));
		return false;
	}
	ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get();
	ACharacter* Passenger = Cast<ACharacter>(GetPawn());
	if (!Taxi || !Passenger || !OnFootPawnClass)
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: taxi ride could not start because its sedan, passenger, or chauffeur class is unavailable."));
		return false;
	}

	ATP_ThirdPersonCharacter* Driver = OpeningTaxiDriver.Get();
	if (!Driver)
	{
		FActorSpawnParameters DriverSpawn;
		DriverSpawn.Owner = Taxi;
		DriverSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Driver = GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(
			OnFootPawnClass,
			Taxi->GetActorLocation() + FVector(0.0f, -75.0f, 100.0f),
			Taxi->GetActorRotation(),
			DriverSpawn);
		OpeningTaxiDriver = Driver;
	}
	if (!Driver || !CountyGameplayContracts::Vehicle::TryEnter(Taxi, Driver))
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: NPC chauffeur could not take the taxi driver seat."));
		return false;
	}
	Driver->Tags.AddUnique(TEXT("OpeningTaxiDriver"));
	if (UCountyCharacterAppearanceComponent* DriverAppearance = Driver->GetAppearanceComponent())
	{
		DriverAppearance->ApplyCustomizationIndices(1, 4, 8, 1, 3, 1, 5, false,
			static_cast<int32>(ECountyCharacterOutfitPreset::Custom));
	}
	Driver->SetActorHiddenInGame(false);

	Passenger->GetCharacterMovement()->StopMovementImmediately();
	Passenger->GetCharacterMovement()->DisableMovement();
	Passenger->SetActorEnableCollision(false);
	Passenger->AttachToComponent(Taxi->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Passenger->SetActorRelativeLocation(FVector(10.0f, 33.0f, 60.0f));
	Passenger->SetActorRelativeRotation(FRotator::ZeroRotator);
	Passenger->SetActorHiddenInGame(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	SetOnFootMappingsActive(false);
	if (CombatHUD)
	{
		CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->OnSkipAudioRequested.BindUObject(this, &ATP_VehicleAdvPlayerController::SkipIntroBroadcast);
		Sequence->ShowObjective(
			LOCTEXT("TaxiRideObjective", "Your driver is taking you to Town Hall.  (Press SPACE twice to skip)"),
			LOCTEXT("TaxiRideRadio", "EC 98.7 FM is playing in the taxi.  Press [X] or click Skip Audio to mute.")); 
		Sequence->SetSkipAudioVisible(true, LOCTEXT("SkipAudioTaxi", "Skip Audio [X]"));
	}
	SetShowMouseCursor(true);
	FInputModeGameAndUI TaxiMode;
	TaxiMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	TaxiMode.SetHideCursorDuringCapture(false);
	SetInputMode(TaxiMode);

	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->BeginTaxiIntro(Taxi);
	}
	OpeningLastSpaceTime = -10.0;
	OpeningStep = EOpeningStep::Taxi;
	UE_LOG(LogTP_VehicleAdv, Display,
		TEXT("CountyOpening: passenger boarded the County Taxi with its NPC chauffeur; EC 98.7 radio started for the automatic Town Hall ride."));
	return true;
}

void ATP_VehicleAdvPlayerController::UpdateOpeningTaxiRide(const float DeltaSeconds)
{
	ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get();
	UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>();
	if (!Taxi || !Radio)
	{
		return;
	}

	if (UChaosWheeledVehicleMovementComponent* Movement = Taxi->GetChaosVehicleMovement())
	{
		Movement->SetRequiresControllerForInputs(false);
		Movement->SetSleeping(false);
		Movement->SetParked(false);
		Movement->SetHandbrakeInput(false);
		// ParkVehicleSafely puts the spawned cab in neutral. Ask for first once and
		// let Chaos finish the shift; toggling through neutral every frame restarts it.
		Movement->SetUseAutomaticGears(true);
		if (Movement->GetCurrentGear() <= 0 && Movement->GetTargetGear() <= 0)
		{
			Movement->SetTargetGear(1, true);
		}
	}

	float Throttle = 0.0f;
	float Steering = 0.0f;
	float Brake = 0.0f;
	const float ForwardSpeed = CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(Taxi);
	Radio->UpdateAutoCruiseStep(
		Taxi->GetActorLocation(),
		Taxi->GetActorRotation().Yaw,
		ForwardSpeed,
		Throttle,
		Steering,
		Brake);

	// Automatic stall recovery: if the taxi hits a curb/pole/corner and stalls below 1 mph
	// while trying to move, briefly reverse and steer free; if still pinned, advance cleanly
	// to the Town Hall curb stall so the player is never soft-locked inside the taxi.
	static TMap<TWeakObjectPtr<ATP_VehicleAdvPawn>, float> StallTimers;
	static TMap<TWeakObjectPtr<ATP_VehicleAdvPawn>, float> RecoverTimers;
	static TMap<TWeakObjectPtr<ATP_VehicleAdvPawn>, int32> RecoverAttempts;
	float& StallTime = StallTimers.FindOrAdd(Taxi);
	float& RecoverTime = RecoverTimers.FindOrAdd(Taxi);
	int32& Attempts = RecoverAttempts.FindOrAdd(Taxi);
	if (!Radio->IsAutoCruiseActive())
	{
		StallTime = 0.0f;
		RecoverTime = 0.0f;
		Attempts = 0;
	}
	else if (RecoverTime > 0.0f)
	{
		RecoverTime -= DeltaSeconds;
		Taxi->DoSteering(-Steering);
		if (UChaosWheeledVehicleMovementComponent* Move = Taxi->GetChaosVehicleMovement())
		{
			Move->SetTargetGear(-1, true);
		}
		Taxi->DoThrottle(0.55f);
		UpdateIntroCamera(DeltaSeconds, false);
		return;
	}
	else if (Throttle > 0.1f && FMath::Abs(ForwardSpeed) < 45.0f)
	{
		StallTime += DeltaSeconds;
		if (StallTime > 2.4f)
		{
			StallTime = 0.0f;
			++Attempts;
			if (Attempts >= 2)
			{
				const FVector StallPos = UCountyRadioBroadcastSubsystem::GetTownHallParkingLocation() + FVector(0.0f, 0.0f, 35.0f);
				const FRotator FacingHall = (UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() - StallPos).GetSafeNormal2D().Rotation();
				Taxi->SetActorLocationAndRotation(StallPos, FacingHall, false, nullptr, ETeleportType::TeleportPhysics);
				Attempts = 0;
				UE_LOG(LogTP_VehicleAdv, Warning, TEXT("CountyOpening: taxi recovered from obstacle straight to Town Hall parking stall."));
			}
			else
			{
				RecoverTime = 1.15f;
				UE_LOG(LogTP_VehicleAdv, Warning, TEXT("CountyOpening: taxi stalled at %s; executing reverse recovery pulse."),
					*Taxi->GetActorLocation().ToCompactString());
			}
		}
	}
	else
	{
		StallTime = 0.0f;
	}

	Taxi->DoSteering(Steering);
	if (Brake > KINDA_SMALL_NUMBER)
	{
		Taxi->DoBrake(Brake);
	}
	else
	{
		Taxi->DoThrottle(Throttle);
	}
	UpdateIntroCamera(DeltaSeconds, !Radio->IsAutoCruiseActive());
}

void ATP_VehicleAdvPlayerController::CompleteOpeningTaxiRide()
{
	ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get();
	ACharacter* Passenger = Cast<ACharacter>(GetPawn());
	if (!Taxi || !Passenger)
	{
		return;
	}

	ParkVehicleSafely(Taxi);
	Passenger->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	const FVector Right = Taxi->GetActorRightVector().GetSafeNormal2D();
	FVector ExitLocation = Taxi->GetActorLocation() + Right * 250.0f;
	FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(CountyTaxiPassengerExit), false);
	GroundQuery.AddIgnoredActor(Taxi);
	if (OpeningTaxiDriver.IsValid())
	{
		GroundQuery.AddIgnoredActor(OpeningTaxiDriver.Get());
	}
	FHitResult GroundHit;
	if (GetWorld()->LineTraceSingleByChannel(
		GroundHit,
		ExitLocation + FVector::UpVector * 450.0f,
		ExitLocation - FVector::UpVector * 900.0f,
		ECC_Visibility,
		GroundQuery))
	{
		const float HalfHeight = Passenger->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		ExitLocation = GroundHit.Location + FVector::UpVector * HalfHeight;
	}
	else
	{
		ExitLocation.Z = Taxi->GetActorLocation().Z + Passenger->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	Passenger->SetActorLocationAndRotation(ExitLocation, (UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() - ExitLocation).Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Passenger->SetActorEnableCollision(true);
	Passenger->SetActorHiddenInGame(false);
	Passenger->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Passenger->GetCharacterMovement()->StopMovementImmediately();
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	FlushPressedKeys();
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->SetSkipAudioVisible(false);
	}
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->EndTaxiIntro();
	}
	BeginMayorArrivalGreeting();
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: passenger exited the NPC-driven taxi at Town Hall; Mayor Ward greeting started."));
}

void ATP_VehicleAdvPlayerController::UpdateCountyOpening(const float DeltaSeconds)
{
	if (OpeningStep == EOpeningStep::Inactive || !IsLocalController() || GetNetMode() != NM_Standalone || !GetPawn())
	{
		return;
	}
	UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
	UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>();
	const bool bOpeningCinematicMap = GetWorld()->GetMapName().EndsWith(TEXT("Lvl_OpeningCinematic"));
	if (bOpeningCinematicMap && Saves && Saves->HasOpeningFilmTravelPending())
	{
		if (OpeningStep == EOpeningStep::Uninitialized)
		{
			OpeningStep = EOpeningStep::Film;
			SetIgnoreMoveInput(true);
			SetIgnoreLookInput(true);
			SetOnFootMappingsActive(false);
			if (CombatHUD)
			{
				CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
			}
			OpeningSequence = GetWorld()->SpawnActor<ACountyOpeningSequence>();
			if (!OpeningSequence.IsValid())
			{
				UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: cinematic map could not create the opening sequence."));
				ReturnFromCountyOpeningMap();
				return;
			}
			OpeningSequence->SetViewer(*this);
			OpeningSequence->OnFilmFinished.BindUObject(this, &ATP_VehicleAdvPlayerController::ReturnFromCountyOpeningMap);
			if (!OpeningSequence->Start(*this))
			{
				ReturnFromCountyOpeningMap();
			}
		}
		return;
	}
	if (OpeningStep == EOpeningStep::Uninitialized)
	{
		if (GIsAutomationTesting || !Saves || !Saves->IsManagedWorld(GetWorld()) || !Quests || !Radio)
		{
			OpeningStep = EOpeningStep::Inactive;
			return;
		}
		if (Saves->HasStagedLoad())
		{
			return;
		}
		const bool bFirstArrival = Saves->NeedsOpeningAppearance(GetWorld());
		const bool bResumeTaxi = Saves->HasConfirmedOpeningAppearance(GetWorld())
			&& (Quests->IsAwaitingIntroTaxi() || Saves->HasPendingOpeningFilm(GetWorld()));
		const bool bOpeningFilmReturn = Saves->IsOpeningFilmReturnQueued();
		if (!bFirstArrival && !bResumeTaxi && !bOpeningFilmReturn)
		{
			OpeningStep = EOpeningStep::Inactive;
			return;
		}

		OpeningAirport = ACountyRegionalAirport::FindOrCreate(*GetWorld());
		if (bFirstArrival || bResumeTaxi || bOpeningFilmReturn)
		{
			OpeningSequence = GetWorld()->SpawnActor<ACountyOpeningSequence>();
			if (OpeningSequence.IsValid())
			{
				OpeningSequence->SetViewer(*this);
			}
		}
		if (!OpeningAirport.IsValid() || (bFirstArrival && !OpeningSequence.IsValid()))
		{
			UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: unable to stage airport or opening bathroom."));
			return;
		}
		if (!SpawnOpeningTaxi())
		{
			UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: could not spawn the sedan taxi for the airport pickup."));
			return;
		}

		if (Saves->IsOpeningFilmReturnQueued())
		{
			if (Saves->HasStagedLoad() || !Saves->IsManagedWorld(GetWorld())
				|| !Saves->HasConfirmedOpeningAppearance(GetWorld()))
			{
				return;
			}
			Quests->StartMentorHandoff();
			FinishCountyOpeningFilm();
			return;
		}

		if (bResumeTaxi)
		{
			CloseMenus();
			if (Saves->HasPendingOpeningFilm(GetWorld()))
			{
				Quests->StartMentorHandoff();
				PlayCountyOpeningFilm();
				return;
			}
			BeginOpeningTaxiRide();
			UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: resumed airport checkpoint and started the automatic taxi ride."));
			return;
		}

		Quests->StartMentorHandoff();
		CloseMenus();
		if (ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
		{
			if (UCountyCharacterAppearanceComponent* Appearance = Visitor->GetAppearanceComponent())
			{
				Appearance->RestoreSavedAppearance(FCountyCharacterAppearance{});
			}
			Visitor->GetCharacterMovement()->StopMovementImmediately();
		}
		if (CombatEquipment)
		{
			CombatEquipment->HolsterCurrentWeapon();
		}
		if (CombatHUD)
		{
			CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
		}
		SetOnFootMappingsActive(false);
		OpeningStep = EOpeningStep::CharacterCreation;
		OpeningSequence->ShowHomeBathroom(*this, *OpeningAirport.Get());
		ToggleCharacterCustomization();
		return;
	}

	ACountyRegionalAirport* Airport = OpeningAirport.Get();
	ACountyOpeningSequence* Sequence = OpeningSequence.Get();
	if (!Airport || !Sequence)
	{
		return;
	}
	switch (OpeningStep)
	{
	case EOpeningStep::CharacterCreation:
		if (!CharacterCustomizationWidget || !CharacterCustomizationWidget->IsInViewport())
		{
			ToggleCharacterCustomization();
		}
		break;
	case EOpeningStep::AirportLanding:
		UpdateTownAirportLanding(DeltaSeconds);
		break;
	case EOpeningStep::TaxiWalk:
		UpdateTaxiWalkBoarding(DeltaSeconds);
		break;
	case EOpeningStep::Taxi:
		if (CheckOpeningDoubleSpace(LOCTEXT("TaxiSkipTitle", "Skip taxi ride?")))
		{
			if (ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get())
			{
				const FVector StallPos = UCountyRadioBroadcastSubsystem::GetTownHallParkingLocation() + FVector(0.0f, 0.0f, 35.0f);
				const FRotator FacingHall = (UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() - StallPos).GetSafeNormal2D().Rotation();
				Taxi->SetActorLocationAndRotation(StallPos, FacingHall, false, nullptr, ETeleportType::TeleportPhysics);
			}
			CompleteOpeningTaxiRide();
			break;
		}
		UpdateOpeningTaxiRide(DeltaSeconds);
		if (Radio && Radio->HasTaxiReachedTownHall())
		{
			CompleteOpeningTaxiRide();
		}
		break;
	case EOpeningStep::MayorGreeting:
		UpdateMayorArrivalGreeting(DeltaSeconds);
		break;
	default:
		break;
	}
}

void ATP_VehicleAdvPlayerController::FinishCountyOpeningFilm()
{
	if (ACountyRegionalAirport* Airport = OpeningAirport.Get())
	{
		if (ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
		{
			const FVector Gate = Airport->GetGateArrival();
			const FRotator Facing = (Airport->ToWorld(FVector(0, 2260, 98)) - Gate).GetSafeNormal2D().Rotation();
			Visitor->SetActorLocationAndRotation(Gate, Facing, false, nullptr, ETeleportType::TeleportPhysics);
			Visitor->SetActorHiddenInGame(false);
			Visitor->GetCharacterMovement()->StopMovementImmediately();
			SetControlRotation(Facing);
		}
	}
	CloseMenus();
	SetOnFootMappingsActive(false);
	if (CombatHUD) CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
	if (UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
	{
		Saves->ConsumeOpeningFilm(GetWorld());
	}
	BeginTownAirportLanding();
}

void ATP_VehicleAdvPlayerController::BeginTownAirportLanding()
{
	ACountyRegionalAirport* Airport = OpeningAirport.Get();
	if (!Airport)
	{
		BeginTaxiWalkBoarding();
		return;
	}
	if (!OpeningStageCamera.IsValid() && GetWorld())
	{
		OpeningStageCamera = GetWorld()->SpawnActor<ACameraActor>();
	}
	if (ACameraActor* Cam = OpeningStageCamera.Get())
	{
		SetViewTarget(Cam);
	}
	if (APawn* Visitor = GetPawn())
	{
		Visitor->SetActorHiddenInGame(true);
	}
	Airport->SetAircraftApproach(0.0f);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	OpeningStageTimer = 0.0f;
	OpeningLastSpaceTime = -10.0;
	OpeningStep = EOpeningStep::AirportLanding;
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->SetSkipAudioVisible(false);
		Sequence->ShowObjective(
			LOCTEXT("LandingTitle", "Arriving at Enterprise County Regional Airport"),
			LOCTEXT("LandingSub", "Press SPACE twice to skip.")); 
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: staging airliner landing on the real town airport runway."));
}

void ATP_VehicleAdvPlayerController::UpdateTownAirportLanding(const float DeltaSeconds)
{
	ACountyRegionalAirport* Airport = OpeningAirport.Get();
	ACameraActor* Cam = OpeningStageCamera.Get();
	if (!Airport || !Cam || CheckOpeningDoubleSpace(LOCTEXT("SkipLanding", "Skip landing?")))
	{
		if (Airport) Airport->SetAircraftApproach(1.0f);
		BeginTaxiWalkBoarding();
		return;
	}
	constexpr float LandingDuration = 7.0f;
	OpeningStageTimer += DeltaSeconds;
	const float T = FMath::Clamp(OpeningStageTimer / LandingDuration, 0.0f, 1.0f);
	Airport->SetAircraftApproach(T);
	const FVector PlanePos = Airport->GetAircraftPosition();
	const float CamAlpha = FMath::SmoothStep(0.f, 1.f, T);
	// Wide low runway-side tracking angle showcasing threshold stripes, centerline, flare, and touchdown!
	const FVector EyeOffset = FMath::Lerp(FVector(1550.f, -1750.f, 340.f), FVector(1100.f, -1250.f, 280.f), CamAlpha);
	const FVector Eye = PlanePos + EyeOffset;
	const FVector Aim = PlanePos + FVector(0.f, 0.f, 185.f);
	Cam->SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(54.0f);
	if (T >= 1.0f)
	{
		BeginTaxiWalkBoarding();
	}
}

void ATP_VehicleAdvPlayerController::BeginTaxiWalkBoarding()
{
	if (!SpawnOpeningTaxi() || !OpeningAirport.IsValid() || !OpeningTaxi.IsValid())
	{
		BeginOpeningTaxiRide();
		return;
	}
	ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get();
	ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	if (!Visitor)
	{
		BeginOpeningTaxiRide();
		return;
	}
	const FVector Right = Taxi->GetActorRightVector().GetSafeNormal2D();
	TaxiWalkEnd = Taxi->GetActorLocation() + Right * 165.0f;
	TaxiWalkStart = TaxiWalkEnd + Right * 460.0f;
	FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(CountyTaxiWalkGround), false);
	GroundParams.AddIgnoredActor(Taxi);
	GroundParams.AddIgnoredActor(Visitor);
	auto SnapGround = [this, &GroundParams, Visitor](FVector& Pos)
	{
		FHitResult Hit;
		const float HalfH = Visitor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (GetWorld()->LineTraceSingleByChannel(Hit, Pos + FVector(0, 0, 350.f), Pos - FVector(0, 0, 800.f), ECC_Visibility, GroundParams))
		{
			Pos.Z = Hit.Location.Z + HalfH;
		}
		else
		{
			Pos.Z = OpeningTaxi.Get()->GetActorLocation().Z + HalfH;
		}
	};
	SnapGround(TaxiWalkStart);
	SnapGround(TaxiWalkEnd);
	if (UCountyCharacterAppearanceComponent* App = Visitor->GetAppearanceComponent())
	{
		App->SetCutsceneHeadVisible(true);
	}
	const FRotator WalkFace = (TaxiWalkEnd - TaxiWalkStart).GetSafeNormal2D().Rotation();
	Visitor->SetActorLocationAndRotation(TaxiWalkStart, WalkFace, false, nullptr, ETeleportType::TeleportPhysics);
	Visitor->SetActorHiddenInGame(false);
	Visitor->SetActorEnableCollision(false);
	Visitor->GetCharacterMovement()->StopMovementImmediately();
	if (!OpeningStageCamera.IsValid())
	{
		OpeningStageCamera = GetWorld()->SpawnActor<ACameraActor>();
	}
	if (ACameraActor* Cam = OpeningStageCamera.Get())
	{
		SetViewTarget(Cam);
	}
	OpeningStageTimer = 0.0f;
	OpeningLastSpaceTime = -10.0;
	OpeningStep = EOpeningStep::TaxiWalk;
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->ShowObjective(
			LOCTEXT("TaxiWalkTitle", "Walking to your waiting cab..."),
			LOCTEXT("TaxiWalkSub", "Press SPACE twice to skip.")); 
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: player visibly walking from airport curb to taxi."));
}

void ATP_VehicleAdvPlayerController::UpdateTaxiWalkBoarding(const float DeltaSeconds)
{
	ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	ATP_VehicleAdvPawn* Taxi = OpeningTaxi.Get();
	ACameraActor* Cam = OpeningStageCamera.Get();
	if (!Visitor || !Taxi || !Cam || CheckOpeningDoubleSpace(LOCTEXT("SkipWalk", "Skip boarding?")))
	{
		BeginOpeningTaxiRide();
		return;
	}
	constexpr float WalkDuration = 3.6f;
	OpeningStageTimer += DeltaSeconds;
	const float T = FMath::Clamp(OpeningStageTimer / WalkDuration, 0.0f, 1.0f);
	const float S = FMath::SmoothStep(0.0f, 1.0f, T);
	FVector Pos = FMath::Lerp(TaxiWalkStart, TaxiWalkEnd, S);
	// Subtle walking bob so the approach reads as walking rather than sliding.
	Pos.Z += FMath::Abs(FMath::Sin(OpeningStageTimer * 7.2f)) * 4.5f;
	const FRotator Face = (TaxiWalkEnd - TaxiWalkStart).GetSafeNormal2D().Rotation();
	Visitor->SetActorLocationAndRotation(Pos, Face, false, nullptr, ETeleportType::TeleportPhysics);
	const FVector Fwd = Taxi->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Taxi->GetActorRightVector().GetSafeNormal2D();
	const FVector Eye = Taxi->GetActorLocation() + Right * 560.0f - Fwd * 240.0f + FVector(0.0f, 0.0f, 210.0f);
	const FVector Aim = FMath::Lerp(Pos + FVector(0.0f, 0.0f, 55.0f), Taxi->GetActorLocation() + FVector(0.0f, 0.0f, 95.0f), S * 0.45f);
	Cam->SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(50.0f);
	if (T >= 1.0f)
	{
		BeginOpeningTaxiRide();
	}
}

void ATP_VehicleAdvPlayerController::BeginMayorArrivalGreeting()
{
	ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
	if (!Visitor || !Quests)
	{
		FinishMayorArrivalGreeting();
		return;
	}
	if (UCountyCharacterAppearanceComponent* App = Visitor->GetAppearanceComponent())
	{
		App->SetCutsceneHeadVisible(true);
	}
	EnsureMayorAnimsLoaded();
	// Open Town Hall automatic sliding doors so Mayor Evelyn Ward walks straight out cleanly!
	SetTownHallDoorsForced(GetWorld(), true);
	bMayorDoorsReleased = false;
	bMayorWalkAnimActive = false;
	bMayorWasTickEnabled = false;

	if (ACountyQuestContact* Mayor = Quests->FindContact(TEXT("mayor")))
	{
		bMayorWasTickEnabled = Mayor->IsActorTickEnabled();
		Mayor->SetActorTickEnabled(false);
		const float HalfH = Mayor->GetCapsuleComponent() ? Mayor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
		MayorStartLocation = UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() + FVector(220.0f, 0.0f, 0.0f);
		float StartGroundZ = MayorStartLocation.Z;
		if (TraceCharacterGroundZ(GetWorld(), MayorStartLocation, HalfH, Mayor, Visitor, OpeningTaxi.Get(), StartGroundZ))
		{
			MayorStartLocation.Z = StartGroundZ;
		}
		const FVector ToStart = (MayorStartLocation - Visitor->GetActorLocation()).GetSafeNormal2D();
		MayorGreetLocation = Visitor->GetActorLocation() + ToStart * 210.0f;
		float GreetGroundZ = Visitor->GetActorLocation().Z;
		if (TraceCharacterGroundZ(GetWorld(), MayorGreetLocation, HalfH, Mayor, Visitor, OpeningTaxi.Get(), GreetGroundZ))
		{
			MayorGreetLocation.Z = GreetGroundZ;
		}
		else
		{
			MayorGreetLocation.Z = Visitor->GetActorLocation().Z;
		}
		MayorLastWorldPos = MayorStartLocation;
		const FRotator InitialFace = (MayorGreetLocation - MayorStartLocation).GetSafeNormal2D().Rotation();
		Mayor->SetActorLocationAndRotation(MayorStartLocation, InitialFace, false, nullptr, ETeleportType::TeleportPhysics);
		if (UCharacterMovementComponent* Move = Mayor->GetCharacterMovement())
		{
			Move->StopMovementImmediately();
		}
		if (CachedMayorWalkAnim.IsValid() && Mayor->GetMesh())
		{
			Mayor->GetMesh()->PlayAnimation(CachedMayorWalkAnim.Get(), true);
			bMayorWalkAnimActive = true;
		}
	}
	if (!OpeningStageCamera.IsValid())
	{
		OpeningStageCamera = GetWorld()->SpawnActor<ACameraActor>();
	}
	if (ACameraActor* Cam = OpeningStageCamera.Get())
	{
		SetViewTarget(Cam);
	}
	Quests->TriggerMayorArrivalGreeting(this);
	OpeningStageTimer = 0.0f;
	OpeningLastSpaceTime = -10.0;
	OpeningStep = EOpeningStep::MayorGreeting;
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->ShowObjective(
			LOCTEXT("MayorGreetingTitle", "Mayor Evelyn Ward"),
			LOCTEXT("MayorGreetingSub", "Welcome home to Enterprise County!  (Press SPACE twice to start playing)"));
	}
}

void ATP_VehicleAdvPlayerController::UpdateMayorArrivalGreeting(const float DeltaSeconds)
{
	ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
	ACameraActor* Cam = OpeningStageCamera.Get();
	if (!Visitor || !Cam || CheckOpeningDoubleSpace(LOCTEXT("SkipMayor", "Skip greeting?")))
	{
		FinishMayorArrivalGreeting();
		return;
	}
	constexpr float GreetDuration = 7.8f;
	constexpr float WalkDuration = 2.9f;
	OpeningStageTimer += DeltaSeconds;
	const float RawWalkT = FMath::Clamp(OpeningStageTimer / WalkDuration, 0.0f, 1.0f);
	const float WalkT = FMath::SmoothStep(0.0f, 1.0f, RawWalkT);
	FVector MayorPos = MayorGreetLocation;
	if (Quests)
	{
		if (ACountyQuestContact* Mayor = Quests->FindContact(TEXT("mayor")))
		{
			const float HalfH = Mayor->GetCapsuleComponent() ? Mayor->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
			const FVector NextXY = FMath::Lerp(MayorStartLocation, MayorGreetLocation, WalkT);
			MayorPos = NextXY;
			float GroundZ = MayorLastWorldPos.Z;
			if (TraceCharacterGroundZ(GetWorld(), NextXY, HalfH, Mayor, Visitor, OpeningTaxi.Get(), GroundZ))
			{
				MayorPos.Z = GroundZ;
			}
			const bool bStillWalking = (RawWalkT < 0.98f) && (FVector::Dist2D(MayorPos, MayorGreetLocation) > 12.0f);
			const FVector Velocity = (DeltaSeconds > KINDA_SMALL_NUMBER && bStillWalking)
				? (MayorPos - MayorLastWorldPos) / DeltaSeconds
				: FVector::ZeroVector;
			MayorLastWorldPos = MayorPos;

			// Drive real velocity + grounded walk/idle animation (never sliding in T/idle pose!).
			if (UCharacterMovementComponent* Move = Mayor->GetCharacterMovement())
			{
				Move->Velocity = Velocity;
			}
			EnsureMayorAnimsLoaded();
			if (bStillWalking && !bMayorWalkAnimActive && CachedMayorWalkAnim.IsValid() && Mayor->GetMesh())
			{
				Mayor->GetMesh()->PlayAnimation(CachedMayorWalkAnim.Get(), true);
				bMayorWalkAnimActive = true;
			}
			else if (!bStillWalking && bMayorWalkAnimActive && CachedMayorIdleAnim.IsValid() && Mayor->GetMesh())
			{
				Mayor->GetMesh()->PlayAnimation(CachedMayorIdleAnim.Get(), true);
				bMayorWalkAnimActive = false;
			}

			// Release forced Town Hall doors once Mayor is well clear onto Civic Plaza.
			const FVector DoorRef = UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() + FVector(308.0f, 0.0f, 0.0f);
			if (!bMayorDoorsReleased && FVector::Dist2D(MayorPos, DoorRef) > 360.0f && RawWalkT > 0.55f)
			{
				SetTownHallDoorsForced(GetWorld(), false);
				bMayorDoorsReleased = true;
			}

			// Smoothly face travel direction while walking out, then turn toward the player.
			const FVector AimDir = (bStillWalking && Velocity.SizeSquared2D() > 100.f)
				? FMath::Lerp(Velocity.GetSafeNormal2D(), (Visitor->GetActorLocation() - MayorPos).GetSafeNormal2D(), FMath::SmoothStep(0.65f, 1.0f, RawWalkT))
				: (Visitor->GetActorLocation() - MayorPos).GetSafeNormal2D();
			const FRotator TargetRot = AimDir.SizeSquared2D() > 0.01f ? AimDir.Rotation() : Mayor->GetActorRotation();
			const FRotator SmoothRot = FMath::RInterpTo(Mayor->GetActorRotation(), FRotator(0.f, TargetRot.Yaw, 0.f), DeltaSeconds, 7.5f);
			Mayor->SetActorLocationAndRotation(MayorPos, SmoothRot, false, nullptr, ETeleportType::None);
		}
	}
	const FVector Mid = (Visitor->GetActorLocation() + MayorPos) * 0.5f + FVector(0.0f, 0.0f, 52.0f);
	const FVector ToMayor = (MayorPos - Visitor->GetActorLocation()).GetSafeNormal2D();
	const FVector Side = FVector::CrossProduct(FVector::UpVector, ToMayor).GetSafeNormal2D();
	const FVector Eye = Mid - ToMayor * 420.0f + Side * 240.0f + FVector(0.0f, 0.0f, 145.0f);
	Cam->SetActorLocationAndRotation(Eye, (Mid - Eye).Rotation());
	Cam->GetCameraComponent()->SetFieldOfView(50.0f);
	if (OpeningStageTimer >= GreetDuration)
	{
		FinishMayorArrivalGreeting();
	}
}

void ATP_VehicleAdvPlayerController::FinishMayorArrivalGreeting()
{
	// Always release Town Hall doors & restore Mayor idle animation/tick cleanly.
	SetTownHallDoorsForced(GetWorld(), false);
	bMayorDoorsReleased = true;
	if (UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr)
	{
		if (ACountyQuestContact* Mayor = Quests->FindContact(TEXT("mayor")))
		{
			EnsureMayorAnimsLoaded();
			if (UCharacterMovementComponent* Move = Mayor->GetCharacterMovement())
			{
				Move->StopMovementImmediately();
			}
			if (CachedMayorIdleAnim.IsValid() && Mayor->GetMesh())
			{
				Mayor->GetMesh()->PlayAnimation(CachedMayorIdleAnim.Get(), true);
			}
			bMayorWalkAnimActive = false;
			Mayor->SetActorTickEnabled(bMayorWasTickEnabled);
		}
	}
	if (ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(GetPawn()))
	{
		if (UCountyCharacterAppearanceComponent* App = Visitor->GetAppearanceComponent())
		{
			App->SetCutsceneHeadVisible(false);
		}
		Visitor->SetActorEnableCollision(true);
		Visitor->SetActorHiddenInGame(false);
		Visitor->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		Visitor->GetCharacterMovement()->StopMovementImmediately();
		SetViewTarget(Visitor);
	}
	if (ACameraActor* Cam = OpeningStageCamera.Get())
	{
		Cam->Destroy();
		OpeningStageCamera = nullptr;
	}
	// Zero UE's ignore-input reference counters (opening stages stack multiple SetIgnoreMoveInput(true) calls!).
	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	FlushPressedKeys();
	SetOnFootMappingsActive(true);
	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	ReleaseIntroCamera();
	if (CombatHUD)
	{
		CombatHUD->SetVisibility(ESlateVisibility::Visible);
	}
	OpeningStep = EOpeningStep::Inactive;
	if (UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
	{
		Saves->RequestAutosave(GetWorld());
	}
	if (ACountyOpeningSequence* Sequence = OpeningSequence.Get())
	{
		Sequence->Destroy();
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: Mayor greeting complete; player has full control with Lot 01 mission active."));
}

void ATP_VehicleAdvPlayerController::PlayCountyOpeningFilm()
{
	CloseMenus();
	OpeningStep = EOpeningStep::Film;
	if (APawn* Visitor = GetPawn())
	{
		Visitor->SetActorHiddenInGame(true);
	}
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);
	SetOnFootMappingsActive(false);
	if (CombatHUD)
	{
		CombatHUD->SetVisibility(ESlateVisibility::Collapsed);
	}
	UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	if (!Saves || !Saves->BeginOpeningFilmTravel(GetWorld()))
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: could not preserve the confirmed checkpoint for cinematic map travel."));
		FinishCountyOpeningFilm();
		return;
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/County/Maps/Lvl_OpeningCinematic")), true);
}

void ATP_VehicleAdvPlayerController::ReturnFromCountyOpeningMap()
{
	UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	if (!Saves || !Saves->HasOpeningFilmTravelPending())
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: cinematic map cannot return without its pending opening state."));
		return;
	}
	if (!Saves->StageOpeningFilmReturn())
	{
		UE_LOG(LogTP_VehicleAdv, Warning,
			TEXT("CountyOpening: returning to the county with the in-memory opening checkpoint after autosave staging failed."));
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox")), true);
}

bool ATP_VehicleAdvPlayerController::TryOpeningInteraction()
{
	switch (OpeningStep)
	{
	case EOpeningStep::CharacterCreation:
	case EOpeningStep::Film:
	case EOpeningStep::AirportLanding:
	case EOpeningStep::TaxiWalk:
	case EOpeningStep::Taxi:
	case EOpeningStep::MayorGreeting:
		return true;
	default:
		return false;
	}
}

void ATP_VehicleAdvPlayerController::OnOpeningSaveFinished(ECountySaveSlot Slot, bool bSuccess)
{
	if (Slot != ECountySaveSlot::Autosave || !bWritingOpeningSave)
	{
		return;
	}
	bWritingOpeningSave = false;
	UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>();
	Saves->OnSaveFinished.RemoveAll(this);
	if (!bSuccess)
	{
		CharacterCustomizationWidget->SetStatus(Saves->GetLastError(), true);
		return;
	}

	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: created first checkpoint after character confirmation."));
	PlayCountyOpeningFilm();
}

#undef LOCTEXT_NAMESPACE
