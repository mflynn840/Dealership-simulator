// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyFirearm.h"

#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyProjectile.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	void PlayCharacterAnimation(APawn* Pawn, UAnimSequenceBase* Animation, const float PlayRate = 1.0f)
	{
		ACharacter* Character = Cast<ACharacter>(Pawn);
		USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;
		UAnimInstance* AnimInstance = CharacterMesh ? CharacterMesh->GetAnimInstance() : nullptr;
		if (!AnimInstance || !Animation)
		{
			return;
		}
		if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
		{
			AnimInstance->Montage_Play(Montage, PlayRate);
		}
		else
		{
			AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), 0.08f, 0.12f, PlayRate, 1);
		}
	}
}

ACountyFirearm::ACountyFirearm()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	SetRootComponent(PickupCollision);
	PickupCollision->InitSphereRadius(18.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	MainMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponBody"));
	MainMesh->SetupAttachment(PickupCollision);
	MainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		MainMesh->SetStaticMesh(CubeMesh.Object);
	}

	BarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponBarrel"));
	BarrelMesh->SetupAttachment(PickupCollision);
	BarrelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylinderMesh.Succeeded())
	{
		BarrelMesh->SetStaticMesh(CylinderMesh.Object);
		BarrelMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	}

	GripMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponGrip"));
	GripMesh->SetupAttachment(PickupCollision);
	GripMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		GripMesh->SetStaticMesh(CubeMesh.Object);
	}

	StockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponStock"));
	StockMesh->SetupAttachment(PickupCollision);
	StockMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		StockMesh->SetStaticMesh(CubeMesh.Object);
	}

	SightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponSight"));
	SightMesh->SetupAttachment(PickupCollision);
	SightMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeMesh.Succeeded())
	{
		SightMesh->SetStaticMesh(CubeMesh.Object);
	}

	MuzzleFlashMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MuzzleFlash"));
	MuzzleFlashMesh->SetupAttachment(PickupCollision);
	MuzzleFlashMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MuzzleFlashMesh->SetCastShadow(false);
	MuzzleFlashMesh->SetVisibility(false, true);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		MuzzleFlashMesh->SetStaticMesh(SphereMesh.Object);
	}

	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlashLight"));
	MuzzleFlashLight->SetupAttachment(PickupCollision);
	MuzzleFlashLight->SetIntensity(9000.0f);
	MuzzleFlashLight->SetAttenuationRadius(600.0f);
	MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.48f, 0.16f));
	MuzzleFlashLight->SetCastShadows(false);
	MuzzleFlashLight->SetVisibility(false, true);
}

void ACountyFirearm::BeginPlay()
{
	Super::BeginPlay();
	if (!bInitialPickupTransformCaptured)
	{
		InitialPickupTransform = GetActorTransform();
		bInitialPickupTransformCaptured = true;
	}
	ApplyDefinitionPresentation();
	if (!bMagazineInitialized && Definition)
	{
		CurrentMagazineAmmo = Definition->MagazineCapacity;
		bMagazineInitialized = true;
	}
	SetCollisionForWorldPickup(!bEquipped);
}

void ACountyFirearm::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyFirearm, Definition);
	DOREPLIFETIME(ACountyFirearm, CurrentMagazineAmmo);
	DOREPLIFETIME(ACountyFirearm, FirearmState);
	DOREPLIFETIME(ACountyFirearm, CurrentFireModeIndex);
	DOREPLIFETIME(ACountyFirearm, bEquipped);
}

ECountyFireMode ACountyFirearm::GetCurrentFireMode() const
{
	if (Definition && Definition->AvailableFireModes.IsValidIndex(CurrentFireModeIndex))
	{
		return Definition->AvailableFireModes[CurrentFireModeIndex];
	}
	return ECountyFireMode::SemiAutomatic;
}

void ACountyFirearm::SetDefinition(UCountyFirearmDefinition* NewDefinition)
{
	if (!HasAuthority())
	{
		return;
	}
	Definition = NewDefinition;
	ApplyDefinitionPresentation();
	if (!bMagazineInitialized && Definition)
	{
		CurrentMagazineAmmo = FMath::Max(0, Definition->MagazineCapacity);
		bMagazineInitialized = true;
		OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	}
	CurrentFireModeIndex = 0;
	if (Definition && Definition->AvailableFireModes.IsValidIndex(Definition->InitialFireModeIndex))
	{
		CurrentFireModeIndex = Definition->InitialFireModeIndex;
	}
}

int32 ACountyFirearm::ClaimStartingReserveAmmo()
{
	if (!HasAuthority() || !Definition || bStartingReserveGranted)
	{
		return 0;
	}
	bStartingReserveGranted = true;
	return FMath::Max(0, Definition->StartingReserveAmmo);
}

void ACountyFirearm::StopFiring(const bool bAiming)
{
	if (HasAuthority() && FirearmState == ECountyFirearmState::Firing)
	{
		SetFirearmState(bAiming
			? ECountyFirearmState::Aiming
			: (CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty));
	}
}

bool ACountyFirearm::TryFire(
	APlayerController* FiringController,
	const bool bAiming,
	const bool bMoving,
	const int32 ShotsFiredThisTrigger,
	bool& bOutMuzzleObstructed)
{
	bOutMuzzleObstructed = false;
	if (!HasAuthority() || !FiringController || !Definition || !bEquipped
		|| FirearmState == ECountyFirearmState::Reloading || FirearmState == ECountyFirearmState::Unequipped)
	{
		return false;
	}
	if (CurrentMagazineAmmo <= 0)
	{
		SetFirearmState(ECountyFirearmState::Empty);
		if (Definition->EmptySound)
		{
			MulticastPlayEmptyPresentation();
		}
		return false;
	}

	FVector TargetPoint;
	TraceIntendedAim(FiringController, TargetPoint, bOutMuzzleObstructed);
	const FVector MuzzleLocation = GetMuzzleLocation();
	const FVector AimDirection = (TargetPoint - MuzzleLocation).GetSafeNormal();
	const float SpreadDegrees = Definition->GetSpreadDegrees(bAiming, bMoving, ShotsFiredThisTrigger);
	const int32 ProjectileCount = FMath::Clamp(Definition->ProjectilesPerShot, 1, 32);
	UClass* ProjectileType = Definition->ProjectileClass
		? Definition->ProjectileClass.Get()
		: ACountyProjectile::StaticClass();
	const FTransform MuzzleTransform = GetMuzzleWorldTransform();
	const FActorSpawnParameters SpawnParameters = [&]()
	{
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		Parameters.Instigator = FiringController->GetPawn();
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return Parameters;
	}();
	const float DamageScale = 1.0f;
	int32 SpawnedCount = 0;
	for (int32 Index = 0; Index < ProjectileCount; ++Index)
	{
		const FVector ShotDirection = SpreadDegrees > 0.0f
			? FMath::VRandCone(AimDirection, FMath::DegreesToRadians(SpreadDegrees))
			: AimDirection;
		ACountyProjectile* Projectile = GetWorld()->SpawnActor<ACountyProjectile>(
			ProjectileType, MuzzleTransform.GetLocation(), ShotDirection.Rotation(), SpawnParameters);
		if (Projectile)
		{
			Projectile->InitializeProjectile(
				FiringController->GetPawn(),
				this,
				Definition,
				FMath::Max(1, FMath::RoundToInt(static_cast<float>(Definition->BaseDamage) * DamageScale)),
				Definition->EffectiveRangeCm,
				Definition->MinimumDamageScaleBeyondEffectiveRange,
				Definition->ProjectileGravityScale,
				Definition->ProjectileLifetimeSeconds,
				Definition->ProjectileSpeedCmPerSecond,
				ShotDirection);
			++SpawnedCount;
		}
	}

	if (SpawnedCount == 0)
	{
		return false;
	}

	--CurrentMagazineAmmo;
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	SetFirearmState(CurrentMagazineAmmo == 0 ? ECountyFirearmState::Empty : ECountyFirearmState::Firing);
	MulticastPlayFiringPresentation(ShotsFiredThisTrigger == 0);
	if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		CombatSubsystem->ReportNoise(FiringController->GetPawn(), MuzzleLocation, 1.0f, 12000.0f, TEXT("firearm"));
	}
	return true;
}

void ACountyFirearm::BeginReload()
{
	if (HasAuthority() && bEquipped && Definition && CurrentMagazineAmmo < Definition->MagazineCapacity)
	{
		SetFirearmState(ECountyFirearmState::Reloading);
		MulticastPlayReloadPresentation();
	}
}

int32 ACountyFirearm::CompleteReload(const int32 AvailableReserveAmmo)
{
	if (!HasAuthority() || !Definition || FirearmState != ECountyFirearmState::Reloading || AvailableReserveAmmo <= 0)
	{
		CancelReload();
		return 0;
	}
	const int32 Required = FMath::Max(0, Definition->MagazineCapacity - CurrentMagazineAmmo);
	const int32 Transfer = FMath::Min(Required, AvailableReserveAmmo);
	CurrentMagazineAmmo += Transfer;
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty);
	return Transfer;
}

void ACountyFirearm::CancelReload()
{
	if (HasAuthority() && FirearmState == ECountyFirearmState::Reloading)
	{
		SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty);
	}
}

void ACountyFirearm::CycleFireMode()
{
	if (!HasAuthority() || !Definition || Definition->AvailableFireModes.Num() < 2)
	{
		return;
	}
	CurrentFireModeIndex = (CurrentFireModeIndex + 1) % Definition->AvailableFireModes.Num();
}

void ACountyFirearm::SetEquipped(APawn* NewOwnerPawn, const bool bNewEquipped)
{
	if (!HasAuthority())
	{
		if (!bNewEquipped || !IsValid(NewOwnerPawn))
		{
			return;
		}
		USceneComponent* PresentationMesh = nullptr;
		if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(NewOwnerPawn))
		{
			PresentationMesh = CountyCharacter->GetAppearanceComponent()
				? CountyCharacter->GetAppearanceComponent()->GetPresentationMesh()
				: nullptr;
			if (!PresentationMesh)
			{
				PresentationMesh = CountyCharacter->GetMesh();
			}
		}
		if (PresentationMesh)
		{
			const FName HandSocket = PresentationMesh->DoesSocketExist(TEXT("hand_r"))
				? FName(TEXT("hand_r"))
				: NAME_None;
			SetActorHiddenInGame(false);
			AttachToComponent(PresentationMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandSocket);
			SetActorRelativeTransform(Definition ? Definition->HandGripTransform : FTransform::Identity);
		}
		return;
	}
	EquippedPawn = NewOwnerPawn;
	bEquipped = bNewEquipped;
	ApplyDefinitionPresentation();
	if (!bNewEquipped || !IsValid(NewOwnerPawn))
	{
		SetStored();
		return;
	}

	USceneComponent* AttachMesh = nullptr;
	FName HandSocket = TEXT("hand_r");
	if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(NewOwnerPawn))
	{
		AttachMesh = CountyCharacter->GetAppearanceComponent()
			? CountyCharacter->GetAppearanceComponent()->GetPresentationMesh()
			: CountyCharacter->GetMesh();
		if (!AttachMesh)
		{
			AttachMesh = CountyCharacter->GetMesh();
		}
	}
	if (AttachMesh)
	{
		if (!AttachMesh->DoesSocketExist(HandSocket))
		{
			HandSocket = NAME_None;
		}
		PickupCollision->SetSimulatePhysics(false);
		SetReplicateMovement(false);
		SetActorEnableCollision(false);
		SetActorHiddenInGame(false);
		AttachToComponent(AttachMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandSocket);
		SetActorRelativeTransform(Definition ? Definition->HandGripTransform : FTransform::Identity);
		PlayCharacterAnimation(NewOwnerPawn, Definition ? Definition->EquipAnimation : nullptr);
		SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty);
	}
}

void ACountyFirearm::SetStored()
{
	if (!HasAuthority())
	{
		return;
	}
	CancelReload();
	bEquipped = false;
	EquippedPawn.Reset();
	SetReplicateMovement(false);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorHiddenInGame(true);
	SetCollisionForWorldPickup(false);
	SetFirearmState(ECountyFirearmState::Unequipped);
}

void ACountyFirearm::DropToWorld()
{
	if (!HasAuthority())
	{
		return;
	}
	CancelReload();
	bEquipped = false;
	EquippedPawn.Reset();
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	ApplyDefinitionPresentation();
	SetActorHiddenInGame(false);
	SetReplicateMovement(true);
	SetCollisionForWorldPickup(true);
	PickupCollision->SetPhysicsLinearVelocity(FVector(0.0f, 0.0f, 40.0f));
	SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Unequipped : ECountyFirearmState::Empty);
}

void ACountyFirearm::ResetToInitialPickupState()
{
	if (!HasAuthority() || !Definition)
	{
		return;
	}
	CancelReload();
	bEquipped = false;
	EquippedPawn.Reset();
	SetOwner(nullptr);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorTransform(InitialPickupTransform, false, nullptr, ETeleportType::TeleportPhysics);
	CurrentMagazineAmmo = Definition->MagazineCapacity;
	bMagazineInitialized = true;
	bStartingReserveGranted = false;
	CurrentFireModeIndex = Definition->AvailableFireModes.IsValidIndex(Definition->InitialFireModeIndex)
		? Definition->InitialFireModeIndex
		: 0;
	ApplyDefinitionPresentation();
	SetActorHiddenInGame(false);
	SetReplicateMovement(true);
	SetCollisionForWorldPickup(true);
	SetFirearmState(ECountyFirearmState::Unequipped);
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	ForceNetUpdate();
}

void ACountyFirearm::UpdateAimingPresentation(APawn* OwnerPawn, const bool bAiming, const bool bFirstPerson)
{
	if (!IsValid(OwnerPawn) || !bEquipped)
	{
		return;
	}
	if (HasAuthority() && FirearmState != ECountyFirearmState::Reloading)
	{
		SetFirearmState(bAiming ? ECountyFirearmState::Aiming : (CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty));
	}
	if (!bFirstPerson || !bAiming || !Definition)
	{
		if (GetAttachParentActor() != OwnerPawn)
		{
			SetEquipped(OwnerPawn, true);
		}
		return;
	}

	if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(OwnerPawn))
	{
		UCameraComponent* Camera = CountyCharacter->IsFirstPersonView()
			? CountyCharacter->GetFirstPersonCamera()
			: CountyCharacter->GetFollowCamera();
		if (Camera)
		{
			DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			const FTransform SightWorldTransform = Camera->GetComponentTransform();
			SetActorTransform(SightWorldTransform * Definition->SightAlignmentTransform.Inverse());
		}
	}
}


void ACountyFirearm::HideMuzzleFlash()
{
	if (MuzzleFlashMesh)
	{
		MuzzleFlashMesh->SetVisibility(false, true);
	}
	if (MuzzleFlashLight)
	{
		MuzzleFlashLight->SetVisibility(false, true);
	}
}

void ACountyFirearm::MulticastPlayFiringPresentation_Implementation(const bool bPlayCharacterFireAnimation)
{
	if (!Definition)
	{
		return;
	}
	APawn* PresentationPawn = Cast<APawn>(GetAttachParentActor());
	if (!PresentationPawn)
	{
		PresentationPawn = EquippedPawn.Get();
	}
	if (bPlayCharacterFireAnimation)
	{
		PlayCharacterAnimation(PresentationPawn, Definition->FireAnimation);
	}
	if (Definition->FireSound)
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->PlaySpatialSound(Definition->FireSound, GetMuzzleLocation());
		}
	}
	if (Definition->MuzzleEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), Definition->MuzzleEffect, GetMuzzleLocation(), GetActorRotation());
	}
	else
	{
		MuzzleFlashMesh->SetVisibility(true, true);
		MuzzleFlashLight->SetVisibility(true, true);
		GetWorld()->GetTimerManager().SetTimer(MuzzleFlashTimer, this, &ACountyFirearm::HideMuzzleFlash, 0.055f, false);
	}
}

void ACountyFirearm::MulticastPlayReloadPresentation_Implementation()
{
	if (!Definition)
	{
		return;
	}
	APawn* PresentationPawn = Cast<APawn>(GetAttachParentActor());
	if (!PresentationPawn)
	{
		PresentationPawn = EquippedPawn.Get();
	}
	PlayCharacterAnimation(PresentationPawn, Definition->ReloadAnimation);
	if (Definition->ReloadSound)
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->PlaySpatialSound(Definition->ReloadSound, GetActorLocation(), 0.7f);
		}
	}
}

void ACountyFirearm::MulticastPlayEmptyPresentation_Implementation()
{
	if (Definition && Definition->EmptySound)
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->PlaySpatialSound(Definition->EmptySound, GetActorLocation());
		}
	}
}

FText ACountyFirearm::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	if (!Definition)
	{
		return FText::GetEmpty();
	}
	APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController()) : Cast<APlayerController>(Interactor);
	return PlayerController && PlayerController->FindComponentByClass<UCountyEquipmentComponent>()
		? FText::Format(NSLOCTEXT("CountyCombat", "PickUpWeapon", "E  Pick up {0}"), Definition->DisplayName)
		: FText::GetEmpty();
}

bool ACountyFirearm::Interact_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor) || bEquipped || !Definition)
	{
		return false;
	}
	APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController()) : Cast<APlayerController>(Interactor);
	UCountyEquipmentComponent* Equipment = PlayerController ? PlayerController->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
	return Equipment && Equipment->PickupWeapon(this);
}

void ACountyFirearm::OnRep_WeaponRuntimeState()
{
	OnStateChanged.Broadcast(FirearmState);
	if (Definition)
	{
		OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	}
	SetActorHiddenInGame(!bEquipped && GetOwner() != nullptr);
}

void ACountyFirearm::SetFirearmState(const ECountyFirearmState NewState)
{
	if (FirearmState == NewState)
	{
		return;
	}
	FirearmState = NewState;
	OnStateChanged.Broadcast(FirearmState);
}

void ACountyFirearm::ApplyDefinitionPresentation()
{
	UMaterialInterface* BasicMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	const UStaticMesh* SelectedMesh = nullptr;
	if (Definition)
	{
		SelectedMesh = bEquipped && Definition->EquippedMesh ? Definition->EquippedMesh : Definition->WorldMesh;
	}
	if (SelectedMesh)
	{
		MainMesh->SetStaticMesh(const_cast<UStaticMesh*>(SelectedMesh));
		MainMesh->SetVisibility(true, true);
		BarrelMesh->SetVisibility(false, true);
		GripMesh->SetVisibility(false, true);
		StockMesh->SetVisibility(false, true);
		SightMesh->SetVisibility(false, true);
		bUsingGeneratedMesh = false;
		return;
	}

	bUsingGeneratedMesh = true;
	MainMesh->SetVisibility(true, true);
	BarrelMesh->SetVisibility(true, true);
	GripMesh->SetVisibility(true, true);
	const ECountyFirearmCategory Category = Definition ? Definition->Category : ECountyFirearmCategory::Handgun;
	const bool bShoulderWeapon = Category != ECountyFirearmCategory::Handgun;
	StockMesh->SetVisibility(bShoulderWeapon, true);
	SightMesh->SetVisibility(Category == ECountyFirearmCategory::ScopedRifle || Category == ECountyFirearmCategory::Rifle, true);

	FVector ReceiverScale(0.32f, 0.11f, 0.10f);
	FVector BarrelScale(0.035f, 0.035f, 0.42f);
	FVector GripScale(0.07f, 0.07f, 0.18f);
	FVector StockScale(0.22f, 0.09f, 0.08f);
	FVector SightScale(0.08f, 0.035f, 0.09f);
	if (Category == ECountyFirearmCategory::Shotgun)
	{
		BarrelScale = FVector(0.05f, 0.05f, 0.62f);
		ReceiverScale = FVector(0.35f, 0.15f, 0.12f);
		StockScale = FVector(0.28f, 0.10f, 0.09f);
	}
	else if (Category == ECountyFirearmCategory::Rifle)
	{
		BarrelScale = FVector(0.035f, 0.035f, 0.74f);
		StockScale = FVector(0.28f, 0.10f, 0.09f);
	}
	else if (Category == ECountyFirearmCategory::ScopedRifle)
	{
		BarrelScale = FVector(0.035f, 0.035f, 0.96f);
		ReceiverScale = FVector(0.40f, 0.12f, 0.11f);
		StockScale = FVector(0.36f, 0.10f, 0.08f);
		SightScale = FVector(0.18f, 0.07f, 0.08f);
	}
	else if (Category == ECountyFirearmCategory::AutomaticRifle)
	{
		BarrelScale = FVector(0.04f, 0.04f, 0.56f);
		ReceiverScale = FVector(0.40f, 0.14f, 0.12f);
		StockScale = FVector(0.24f, 0.10f, 0.09f);
	}

	MainMesh->SetRelativeLocation(FVector::ZeroVector);
	MainMesh->SetRelativeScale3D(ReceiverScale);
	BarrelMesh->SetRelativeLocation(FVector(46.0f, 0.0f, 0.0f));
	BarrelMesh->SetRelativeScale3D(BarrelScale);
	GripMesh->SetRelativeLocation(FVector(-2.0f, 0.0f, -17.0f));
	GripMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -8.0f));
	GripMesh->SetRelativeScale3D(GripScale);
	StockMesh->SetRelativeLocation(FVector(-42.0f, 0.0f, -1.0f));
	StockMesh->SetRelativeScale3D(StockScale);
	SightMesh->SetRelativeLocation(FVector(16.0f, 0.0f, 11.0f));
	SightMesh->SetRelativeScale3D(SightScale);
	const FVector MuzzleLocation = Definition ? Definition->MuzzleTransform.GetLocation() : FVector(48.0f, 0.0f, 2.0f);
	const float FlashScale = Category == ECountyFirearmCategory::Shotgun ? 0.18f : 0.11f;
	MuzzleFlashMesh->SetRelativeLocation(MuzzleLocation);
	MuzzleFlashMesh->SetRelativeScale3D(FVector(FlashScale, FlashScale * 0.45f, FlashScale * 0.45f));
	MuzzleFlashLight->SetRelativeLocation(MuzzleLocation);
	if (BasicMaterial)
	{
		FLinearColor BodyColor(0.12f, 0.15f, 0.17f, 1.0f);
		FLinearColor AccentColor(0.22f, 0.26f, 0.28f, 1.0f);
		switch (Category)
		{
		case ECountyFirearmCategory::Shotgun:
			BodyColor = FLinearColor(0.16f, 0.21f, 0.15f, 1.0f);
			AccentColor = FLinearColor(0.34f, 0.28f, 0.18f, 1.0f);
			break;
		case ECountyFirearmCategory::Rifle:
			BodyColor = FLinearColor(0.12f, 0.17f, 0.19f, 1.0f);
			AccentColor = FLinearColor(0.25f, 0.29f, 0.30f, 1.0f);
			break;
		case ECountyFirearmCategory::ScopedRifle:
			BodyColor = FLinearColor(0.11f, 0.18f, 0.26f, 1.0f);
			AccentColor = FLinearColor(0.20f, 0.30f, 0.40f, 1.0f);
			break;
		case ECountyFirearmCategory::AutomaticRifle:
			BodyColor = FLinearColor(0.20f, 0.19f, 0.12f, 1.0f);
			AccentColor = FLinearColor(0.34f, 0.31f, 0.20f, 1.0f);
			break;
		case ECountyFirearmCategory::Handgun:
		default:
			BodyColor = FLinearColor(0.09f, 0.11f, 0.13f, 1.0f);
			AccentColor = FLinearColor(0.31f, 0.25f, 0.19f, 1.0f);
			break;
		}
		auto SetTint = [this, BasicMaterial](UStaticMeshComponent* Component, const FName Name, const FLinearColor Color)
		{
			if (Component)
			{
				UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(BasicMaterial, this, Name);
				if (Material)
				{
					Material->SetVectorParameterValue(TEXT("Color"), Color);
					Component->SetMaterial(0, Material);
				}
			}
		};
		SetTint(MainMesh, TEXT("WeaponBodyTint"), BodyColor);
		SetTint(BarrelMesh, TEXT("WeaponBarrelTint"), AccentColor);
		SetTint(GripMesh, TEXT("WeaponGripTint"), AccentColor);
		SetTint(StockMesh, TEXT("WeaponStockTint"), BodyColor);
		SetTint(SightMesh, TEXT("WeaponSightTint"), AccentColor);
		SetTint(MuzzleFlashMesh, TEXT("MuzzleFlashTint"), FLinearColor(1.0f, 0.62f, 0.18f));
	}
}

void ACountyFirearm::SetCollisionForWorldPickup(const bool bEnablePhysics)
{
	if (!PickupCollision)
	{
		return;
	}
	if (bEnablePhysics)
	{
		SetActorEnableCollision(true);
		PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		PickupCollision->SetSimulatePhysics(true);
	}
	else
	{
		PickupCollision->SetSimulatePhysics(false);
		PickupCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorEnableCollision(false);
	}
}

FVector ACountyFirearm::GetMuzzleLocation() const
{
	return Definition ? GetActorTransform().TransformPosition(Definition->MuzzleTransform.GetLocation()) : GetActorLocation();
}

FTransform ACountyFirearm::GetMuzzleWorldTransform() const
{
	return Definition ? GetActorTransform() * Definition->MuzzleTransform : GetActorTransform();
}

void ACountyFirearm::TraceIntendedAim(APlayerController* FiringController, FVector& OutTarget, bool& bOutMuzzleObstructed) const
{
	FVector ViewLocation = GetActorLocation();
	FRotator ViewRotation = GetActorRotation();
	if (FiringController)
	{
		FiringController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	const FVector ViewDirection = ViewRotation.Vector().GetSafeNormal();
	const float AimDistance = Definition ? FMath::Max(1000.0f, Definition->EffectiveRangeCm * 2.0f) : 10000.0f;
	const FVector ViewEnd = ViewLocation + ViewDirection * AimDistance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CountyFirearmAim), true, this);
	if (FiringController && FiringController->GetPawn())
	{
		QueryParams.AddIgnoredActor(FiringController->GetPawn());
	}
	FHitResult ViewHit;
	GetWorld()->LineTraceSingleByChannel(ViewHit, ViewLocation, ViewEnd, ECC_Visibility, QueryParams);
	OutTarget = ViewHit.bBlockingHit ? ViewHit.ImpactPoint : ViewEnd;

	const FVector MuzzleLocation = GetMuzzleLocation();
	const float TargetDistance = FVector::Distance(MuzzleLocation, OutTarget);
	FHitResult MuzzleHit;
	FCollisionQueryParams MuzzleParams(SCENE_QUERY_STAT(CountyFirearmMuzzle), true, this);
	if (FiringController && FiringController->GetPawn())
	{
		MuzzleParams.AddIgnoredActor(FiringController->GetPawn());
	}
	GetWorld()->LineTraceSingleByChannel(MuzzleHit, MuzzleLocation, OutTarget, ECC_Visibility, MuzzleParams);
	if (MuzzleHit.bBlockingHit)
	{
		const bool bSameIntendedActor = ViewHit.bBlockingHit && MuzzleHit.GetActor() == ViewHit.GetActor();
		const float MuzzleHitDistance = FVector::Distance(MuzzleLocation, MuzzleHit.ImpactPoint);
		if (!bSameIntendedActor && MuzzleHitDistance + 5.0f < TargetDistance)
		{
			OutTarget = MuzzleHit.ImpactPoint;
			bOutMuzzleObstructed = true;
		}
	}
}

bool ACountyFirearm::IsMuzzleObstructed(APlayerController* PlayerController) const
{
	FVector AimTarget;
	bool bObstructed = false;
	TraceIntendedAim(PlayerController, AimTarget, bObstructed);
	return bObstructed;
}

