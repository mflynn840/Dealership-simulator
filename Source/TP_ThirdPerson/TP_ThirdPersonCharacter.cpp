// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "TP_ThirdPersonCharacter.h"

#include "Combat/CountyDamageTypes.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Net/UnrealNetwork.h"
#include "TP_ThirdPerson.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "CountySimUI/LocalPresentationPreferences.h"
#include "Kismet/GameplayStatics.h"
#include "Phone/CountyPhonePresentationComponent.h"
#include "Sound/SoundWave.h"

ATP_ThirdPersonCharacter::ATP_ThirdPersonCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	// The existing combat AI uses this tag to identify player-controlled actors.
	Tags.AddUnique(FName(TEXT("Player")));

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.0f;
	CameraBoom->ProbeChannel = ECC_Camera;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->bAutoActivate = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	// The default mesh/head pose sits too low for a first-person eye point and can
	// drift with appearance retargeting. Keep the view stable above the capsule.
	FirstPersonCamera->SetRelativeLocation(FirstPersonCameraRelativeLocation);
	FirstPersonCamera->SetFieldOfView(90.0f);
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->bAutoActivate = false;
	FirstPersonCamera->SetActive(false);

	AppearanceComponent = CreateDefaultSubobject<UCountyCharacterAppearanceComponent>(TEXT("CharacterAppearance"));
	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("CharacterHealth"));
	CombatLifeComponent = CreateDefaultSubobject<UCountyCombatLifeComponent>(TEXT("CombatLife"));
	CreateDefaultSubobject<UCountyPhonePresentationComponent>(TEXT("PhonePresentation"));

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ATP_ThirdPersonCharacter::SetPhoneRequested(bool bRequested)
{
	if (UCountyPhonePresentationComponent* Phone = FindComponentByClass<UCountyPhonePresentationComponent>())
	{
		Phone->SetPhoneRequested(bRequested);
	}
}

void ATP_ThirdPersonCharacter::BeginPlay()
{
	Super::BeginPlay();
	bDefaultControllerRotationYaw = bUseControllerRotationYaw;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		bDefaultOrientRotationToMovement = Movement->bOrientRotationToMovement;
		bDefaultUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
	}

	bool bPreferredFirstPerson = false;
	if (IsPlayerControlled() && IsLocallyControlled() && GConfig)
	{
		GConfig->GetBool(
			TEXT("/Script/TP_ThirdPerson.CountyUserSettings"),
			TEXT("bFirstPersonView"),
			bPreferredFirstPerson,
			GGameUserSettingsIni);
	}
	SetFootCameraMode(bPreferredFirstPerson, false);
	ApplyLocalCameraPreferences();
}

void ATP_ThirdPersonCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (IsLocallyControlled())
	{
		if (ULocalPresentationPreferences* Local = ULocalPresentationPreferences::Get(GetWorld()))
		{
			Local->OnPreferencesChanged.RemoveAll(this);
			Local->OnPreferencesChanged.AddUObject(this, &ATP_ThirdPersonCharacter::ApplyLocalCameraPreferences);
		}
		ApplyLocalCameraPreferences();
	}
}

void ATP_ThirdPersonCharacter::ApplyLocalCameraPreferences()
{
	if (IsLocallyControlled())
	{
		if (const ULocalPresentationPreferences* Local = ULocalPresentationPreferences::Get(GetWorld()))
		{
			const float FieldOfView = Local->GetPreferences().FieldOfViewDegrees;
			FollowCamera->SetFieldOfView(FieldOfView);
			FirstPersonCamera->SetFieldOfView(FieldOfView);
		}
	}
}

void ATP_ThirdPersonCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATP_ThirdPersonCharacter, bSprinting);
}

bool ATP_ThirdPersonCharacter::CanStartSprint() const
{
	return HealthComponent && !HealthComponent->IsDead() && !IsCrouched()
		&& GetCharacterMovement()->IsMovingOnGround();
}

void ATP_ThirdPersonCharacter::SetSprintingAuthority(const bool bNewSprinting)
{
	if (HasAuthority() && bSprinting != bNewSprinting)
	{
		bSprinting = bNewSprinting;
		OnRep_Sprinting();
		ForceNetUpdate();
	}
}

void ATP_ThirdPersonCharacter::OnRep_Sprinting()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bSprinting)
	{
		WalkSpeedBeforeSprint = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed *= SprintSpeedMultiplier;
	}
	else if (WalkSpeedBeforeSprint > 0.0f)
	{
		Movement->MaxWalkSpeed = WalkSpeedBeforeSprint;
		WalkSpeedBeforeSprint = 0.0f;
	}
}

void ATP_ThirdPersonCharacter::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (GIsAutomationTesting || IsRunningDedicatedServer() || !IsLocallyControlled())
	{
		return;
	}
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (Movement && Movement->IsMovingOnGround())
	{
		const float PlanarSpeed = Movement->Velocity.Size2D();
		if (PlanarSpeed > 65.0f)
		{
			FootstepStrideAccum += PlanarSpeed * DeltaTime;
			const float StrideDist = (PlanarSpeed > 420.0f) ? 165.0f : 138.0f;
			if (FootstepStrideAccum >= StrideDist)
			{
				FootstepStrideAccum = 0.0f;
				PlayFootstepSFX(false);
			}
			return;
		}
	}
	FootstepStrideAccum = 90.0f; // Prime next step cleanly when starting to walk
}

void ATP_ThirdPersonCharacter::PlayFootstepSFX(const bool bIsLanding)
{
	UWorld* World = GetWorld();
	if (!World || GIsAutomationTesting || IsRunningDedicatedServer())
	{
		return;
	}

	const FVector FootLoc = GetActorLocation() - FVector(0.0f, 0.0f, GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	const bool bHit = World->LineTraceSingleByChannel(Hit, FootLoc + FVector(0, 0, 25), FootLoc - FVector(0, 0, 95), ECC_Visibility, Params);

	const TCHAR* ChosenPath = TEXT("/Game/County/Audio/SFX/SFX_Footstep_Asphalt_01.SFX_Footstep_Asphalt_01");
	if (bHit && Hit.GetActor())
	{
		const FString HitName = Hit.GetActor()->GetName();
		if (HitName.Contains(TEXT("Landscape")) || HitName.Contains(TEXT("Lawn")) || HitName.Contains(TEXT("Grass")))
		{
			ChosenPath = FMath::RandBool()
				? TEXT("/Game/County/Audio/SFX/SFX_Footstep_Grass_01.SFX_Footstep_Grass_01")
				: TEXT("/Game/County/Audio/SFX/SFX_Footstep_Grass_02.SFX_Footstep_Grass_02");
		}
		else if (HitName.Contains(TEXT("Building")) || HitName.Contains(TEXT("Module")) || HitName.Contains(TEXT("Wood")))
		{
			ChosenPath = TEXT("/Game/County/Audio/SFX/SFX_Footstep_Wood_01.SFX_Footstep_Wood_01");
		}
		else
		{
			const int32 V = FMath::RandHelper(3);
			ChosenPath = (V == 0) ? TEXT("/Game/County/Audio/SFX/SFX_Footstep_Asphalt_01.SFX_Footstep_Asphalt_01")
				: ((V == 1) ? TEXT("/Game/County/Audio/SFX/SFX_Footstep_Asphalt_02.SFX_Footstep_Asphalt_02")
					: TEXT("/Game/County/Audio/SFX/SFX_Footstep_Asphalt_03.SFX_Footstep_Asphalt_03"));
		}
	}

	if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, ChosenPath))
	{
		UGameplayStatics::PlaySoundAtLocation(
			World, Wave, FootLoc, bIsLanding ? 0.68f : 0.44f, FMath::FRandRange(0.91f, 1.09f));
	}
}

void ATP_ThirdPersonCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	PlayFootstepSFX(true);

	// Authoritative landing damage from the movement component's velocity.
	// ImpactVelocity is server/trusted-local movement data, never a
	// client-reported distance.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement || !HasAuthority())
	{
		return;
	}
	const float LandingSpeed = FMath::Abs(Movement->Velocity.Z);
	float DamageAmount = 0.0f;
	if (!FallDamagePolicy.ComputeDamage(LandingSpeed, DamageAmount))
	{
		return;
	}
	if (UCountyHealthComponent* Health = GetHealthComponent())
	{
		FCountyDamageEvent FallEvent;
		FallEvent.DamageAmount = FMath::RoundToInt(DamageAmount);
		FallEvent.Category = ECountyDamageCategory::Fall;
		FallEvent.HitLocation = Hit.ImpactPoint;
		FallEvent.HitDirection = Hit.ImpactNormal;
		Health->ApplyDamage(FallEvent);
	}
}

void ATP_ThirdPersonCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &ATP_ThirdPersonCharacter::ToggleFootCamera);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::LookWithMouse);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATP_ThirdPersonCharacter::Look);
	}
	else
	{
		UE_LOG(LogTP_ThirdPerson, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ATP_ThirdPersonCharacter::ToggleFootCamera()
{
	SetFootCameraMode(!bFirstPersonView);
}

void ATP_ThirdPersonCharacter::SetFootCameraMode(bool bUseFirstPerson, const bool bPersistPreference)
{
	bFirstPersonView = bUseFirstPerson;
	FirstPersonCamera->SetActive(bFirstPersonView);
	FollowCamera->SetActive(!bFirstPersonView);
	ApplyCombatRotationPolicy(false);

	if (FirstPersonCamera->GetAttachParent() != GetCapsuleComponent())
	{
		FirstPersonCamera->AttachToComponent(
			GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	FVector FirstPersonLocation = FirstPersonCameraRelativeLocation;
	if (bFirstPersonView)
	{
		// Keep the lens just ahead of the chest and place it from the active body
		// height, so the same view works across the 155-195 cm appearance range.
		FirstPersonLocation.X = FMath::Max(FirstPersonLocation.X, 28.0f);
		if (AppearanceComponent)
		{
			const float EyeHeightCm = AppearanceComponent->GetVehicleFitMetrics().StandingHeightCm * 0.94f;
			const float CapsuleHalfHeightCm = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			FirstPersonLocation.Z = FMath::Clamp(EyeHeightCm - CapsuleHalfHeightCm, 40.0f, CapsuleHalfHeightCm - 8.0f);
		}
	}
	FirstPersonCamera->SetRelativeLocation(bFirstPersonView ? FirstPersonLocation : FVector(0.0f, 0.0f, 64.0f));

	// The inherited source mesh stays hidden by the appearance system. Its
	// retargeted presentation mesh keeps the arms visible in first person.
	GetMesh()->SetOwnerNoSee(bFirstPersonView);
	if (AppearanceComponent)
	{
		AppearanceComponent->SetFirstPersonCameraPresentation(bFirstPersonView);
	}

	if (bPersistPreference && GConfig)
	{
		GConfig->SetBool(
			TEXT("/Script/TP_ThirdPerson.CountyUserSettings"),
			TEXT("bFirstPersonView"),
			bFirstPersonView,
			GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void ATP_ThirdPersonCharacter::ApplyCombatRotationPolicy(const bool bAiming)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bFirstPersonView)
	{
		// Keep the body and hand IK under the view while standing still or walking.
		bUseControllerRotationYaw = true;
		if (Movement)
		{
			Movement->bOrientRotationToMovement = false;
			Movement->bUseControllerDesiredRotation = false;
		}
		return;
	}

	if (bAiming)
	{
		bUseControllerRotationYaw = false;
		if (Movement)
		{
			Movement->bOrientRotationToMovement = false;
			Movement->bUseControllerDesiredRotation = true;
		}
		return;
	}

	bUseControllerRotationYaw = bDefaultControllerRotationYaw;
	if (Movement)
	{
		Movement->bOrientRotationToMovement = bDefaultOrientRotationToMovement;
		Movement->bUseControllerDesiredRotation = bDefaultUseControllerDesiredRotation;
	}
}

FCountyCharacterVehicleFitMetrics ATP_ThirdPersonCharacter::GetVehicleFitMetrics_Implementation() const
{
	return AppearanceComponent
		? AppearanceComponent->GetVehicleFitMetrics()
		: FCountyCharacterVehicleFitMetrics();
}

USkeletalMeshComponent* ATP_ThirdPersonCharacter::GetVehicleOccupantMesh_Implementation() const
{
	return GetMesh();
}

USkeletalMeshComponent* ATP_ThirdPersonCharacter::GetVehicleOccupantPresentationMesh_Implementation() const
{
	return AppearanceComponent ? AppearanceComponent->GetPresentationMesh() : GetMesh();
}

void ATP_ThirdPersonCharacter::SetVehicleSeatPoseTargets_Implementation(const FCountyVehicleSeatPoseTargets& Targets)
{
	if (AppearanceComponent)
	{
		AppearanceComponent->SetVehicleSeatPoseTargets(Targets);
	}
}

bool ATP_ThirdPersonCharacter::BeginVehicleSeatPresentation_Implementation(USkeletalMeshComponent* SeatPoseSource)
{
	return AppearanceComponent && AppearanceComponent->BeginVehiclePosePresentation(SeatPoseSource);
}

void ATP_ThirdPersonCharacter::EndVehicleSeatPresentation_Implementation()
{
	if (AppearanceComponent)
	{
		AppearanceComponent->EndVehiclePosePresentation();
	}
}

bool ATP_ThirdPersonCharacter::IsFirstPersonOnFootView_Implementation() const
{
	return IsFirstPersonView();
}

void ATP_ThirdPersonCharacter::SetFirstPersonOnFootView_Implementation(const bool bFirstPerson, const bool bBlend)
{
	SetFootCameraMode(bFirstPerson, false);
}

void ATP_ThirdPersonCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ATP_ThirdPersonCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ATP_ThirdPersonCharacter::LookWithMouse(const FInputActionValue& Value)
{
	FVector2D LookAxis = Value.Get<FVector2D>();
	if (const ULocalPresentationPreferences* Local = ULocalPresentationPreferences::Get(GetWorld()))
	{
		const FCountyLocalPreferences& Preferences = Local->GetPreferences();
		LookAxis *= Preferences.MouseSensitivity;
		if (Preferences.bInvertMouseY)
		{
			LookAxis.Y = -LookAxis.Y;
		}
	}
	DoLook(LookAxis.X, LookAxis.Y);
}

void ATP_ThirdPersonCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ATP_ThirdPersonCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ATP_ThirdPersonCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void ATP_ThirdPersonCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
