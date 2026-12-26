// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyFirearm.h"

#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyProjectile.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Character/CountyCharacterRetargetAnimInstance.h"
#include "TP_ThirdPersonCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Camera/CameraComponent.h"
#include "CollisionShape.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float FirstPersonArmReachFraction = 0.9f;

	bool GetComfortableArmReach(
		USkeletalMeshComponent* Mesh,
		const FName UpperArmBone,
		const FName LowerArmBone,
		const FName HandBone,
		FVector& OutShoulderWorld,
		float& OutReachCm)
	{
		if (!Mesh || Mesh->GetBoneIndex(UpperArmBone) == INDEX_NONE
			|| Mesh->GetBoneIndex(LowerArmBone) == INDEX_NONE || Mesh->GetBoneIndex(HandBone) == INDEX_NONE)
		{
			return false;
		}

		const FVector Shoulder = Mesh->GetSocketLocation(UpperArmBone);
		const FVector Elbow = Mesh->GetSocketLocation(LowerArmBone);
		const FVector Wrist = Mesh->GetSocketLocation(HandBone);
		const float UpperLength = FVector::Distance(Shoulder, Elbow);
		const float LowerLength = FVector::Distance(Elbow, Wrist);
		if (UpperLength <= KINDA_SMALL_NUMBER || LowerLength <= KINDA_SMALL_NUMBER)
		{
			return false;
		}

		OutShoulderWorld = Shoulder;
		OutReachCm = (UpperLength + LowerLength) * FirstPersonArmReachFraction;
		return true;
	}

	FVector ProjectOntoReachSphere(const FVector& Target, const FVector& Center, const float ReachCm)
	{
		const FVector Offset = Target - Center;
		return Offset.SizeSquared() > FMath::Square(ReachCm)
			? Center + Offset.GetSafeNormal() * ReachCm
			: Target;
	}

	bool GetCameraSpaceSightDistanceRange(
		UCameraComponent* Camera,
		USkeletalMeshComponent* Mesh,
		const FName UpperArmBone,
		const FName LowerArmBone,
		const FName HandBone,
		const FVector& GripOffsetFromSight,
		float& OutMinimumDistance,
		float& OutMaximumDistance)
	{
		FVector ShoulderWorld;
		float ReachCm = 0.0f;
		if (!Camera || !GetComfortableArmReach(Mesh, UpperArmBone, LowerArmBone, HandBone, ShoulderWorld, ReachCm))
		{
			return false;
		}

		const FVector Shoulder = Camera->GetComponentTransform().InverseTransformPosition(ShoulderWorld);
		const FVector LateralOffset = GripOffsetFromSight - Shoulder;
		const float ReachSquared = FMath::Square(ReachCm) - FMath::Square(LateralOffset.Y) - FMath::Square(LateralOffset.Z);
		if (ReachSquared <= 0.0f)
		{
			return false;
		}

		const float ForwardHalfRange = FMath::Sqrt(ReachSquared);
		OutMinimumDistance = Shoulder.X - GripOffsetFromSight.X - ForwardHalfRange;
		OutMaximumDistance = Shoulder.X - GripOffsetFromSight.X + ForwardHalfRange;
		return OutMinimumDistance <= OutMaximumDistance;
	}

	bool IsSkeletonCompatibleForRuntime(const USkeleton* CharacterSkeleton, const USkeleton* AnimationSkeleton)
	{
		if (!CharacterSkeleton || !AnimationSkeleton)
		{
			return false;
		}
		if (CharacterSkeleton == AnimationSkeleton)
		{
			return true;
		}

		const FSoftObjectPath AnimationPath(AnimationSkeleton);
		const FSoftObjectPath CharacterPath(CharacterSkeleton);
		auto ListsAsCompatible = [](const USkeleton& Owner, const FSoftObjectPath& CandidatePath)
		{
			for (const TSoftObjectPtr<USkeleton>& Compatible : Owner.GetCompatibleSkeletons())
			{
				if (Compatible.ToSoftObjectPath() == CandidatePath)
				{
					return true;
				}
			}
			return false;
		};
		return ListsAsCompatible(*CharacterSkeleton, AnimationPath)
			|| ListsAsCompatible(*AnimationSkeleton, CharacterPath);
	}

	UAnimMontage* PlayCharacterAnimation(
		APawn* Pawn,
		UAnimSequenceBase* Animation,
		const float PlayRate = 1.0f,
		const int32 LoopCount = 1)
	{
		ACharacter* Character = Cast<ACharacter>(Pawn);
		USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;
		UAnimInstance* AnimInstance = CharacterMesh ? CharacterMesh->GetAnimInstance() : nullptr;
		const USkeletalMesh* SkeletalMesh = CharacterMesh ? CharacterMesh->GetSkeletalMeshAsset() : nullptr;
		const USkeleton* Skeleton = SkeletalMesh ? SkeletalMesh->GetSkeleton() : nullptr;
		const USkeleton* AnimSkeleton = Animation ? Animation->GetSkeleton() : nullptr;
		if (!AnimInstance || !Animation || !Skeleton || !AnimSkeleton || !IsSkeletonCompatibleForRuntime(Skeleton, AnimSkeleton))
		{
			return nullptr;
		}
		if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
		{
			const float StartPosition = PlayRate < 0.0f ? Montage->GetPlayLength() : 0.0f;
			return AnimInstance->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::MontageLength, StartPosition) > 0.0f
				? Montage
				: nullptr;
		}
		return AnimInstance->PlaySlotAnimationAsDynamicMontage(
			Animation, TEXT("DefaultSlot"), 0.08f, 0.12f, PlayRate, LoopCount, -1.0f,
			PlayRate < 0.0f ? Animation->GetPlayLength() : 0.0f);
	}
}

ACountyFirearm::ACountyFirearm()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	bReplicates = true;
	SetReplicateMovement(true);

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	SetRootComponent(PickupCollision);
	PickupCollision->InitSphereRadius(24.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(true);
	PickupCollision->SetAbsolute(false, false, true);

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

	auto MakeAttachComp = [&](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Comp->SetupAttachment(MainMesh);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		Comp->SetVisibility(false, true);
		if (Mesh) Comp->SetStaticMesh(Mesh);
		return Comp;
	};
	AttachmentOpticMesh = MakeAttachComp(TEXT("AttachmentOptic"), CubeMesh.Object);
	AttachmentMuzzleMesh = MakeAttachComp(TEXT("AttachmentMuzzle"), CylinderMesh.Object);
	AttachmentUnderbarrelMesh = MakeAttachComp(TEXT("AttachmentUnderbarrel"), CubeMesh.Object);
	AttachmentMagazineMesh = MakeAttachComp(TEXT("AttachmentMagazine"), CubeMesh.Object);
}

void ACountyFirearm::BeginPlay()
{
	Super::BeginPlay();
	if (!bInitialPickupTransformCaptured)
	{
		InitialPickupTransform = GetActorTransform();
		bInitialPickupTransformCaptured = true;
	}
	if (HasAuthority() && Definition && !AssetDefinition && CatalogDefinitionId.IsNone() && Definition->IsAsset())
	{
		AssetDefinition = Definition;
	}
	ApplyDefinitionPresentation();
	if (HasAuthority() && !bMagazineInitialized && Definition)
	{
		CurrentMagazineAmmo = Definition->MagazineCapacity;
		bMagazineInitialized = true;
	}
	SetCollisionForWorldPickup(!bEquipped && !bStored);
}

void ACountyFirearm::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bEquipped || !IsValid(EquippedPawn.Get()))
	{
		SetActorTickEnabled(false);
		return;
	}
	APawn* OwnerPawn = EquippedPawn.Get();
	APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetController());
	UCountyEquipmentComponent* Equipment = PC ? PC->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
	const bool bAiming = Equipment ? Equipment->IsAiming() : (FirearmState == ECountyFirearmState::Aiming);
	const ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(OwnerPawn);
	const bool bFirstPerson = CountyCharacter && CountyCharacter->IsFirstPersonView();
	UpdateAimingPresentation(OwnerPawn, bAiming, bFirstPerson, DeltaSeconds);
}

void ACountyFirearm::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyFirearm, AssetDefinition);
	DOREPLIFETIME(ACountyFirearm, CatalogDefinitionId);
	DOREPLIFETIME(ACountyFirearm, Attachments);
	DOREPLIFETIME(ACountyFirearm, CurrentMagazineAmmo);
	DOREPLIFETIME(ACountyFirearm, FirearmState);
	DOREPLIFETIME(ACountyFirearm, CurrentFireModeIndex);
	DOREPLIFETIME(ACountyFirearm, bEquipped);
	DOREPLIFETIME(ACountyFirearm, bStored);
	DOREPLIFETIME(ACountyFirearm, EquippedPawn);
}

int32 ACountyFirearm::GetEffectiveMagazineCapacity() const
{
	return Definition ? Definition->GetModifiedMagazineCapacity(Attachments) : 1;
}

float ACountyFirearm::GetEffectiveReloadDuration() const
{
	return Definition ? Definition->GetModifiedReloadDuration(Attachments) : 1.5f;
}

float ACountyFirearm::GetEffectiveScopeMagnification() const
{
	return Definition ? Definition->GetModifiedScopeMagnification(Attachments) : 1.0f;
}

float ACountyFirearm::GetEffectiveAimedFieldOfView() const
{
	return Definition ? Definition->GetModifiedAimedFieldOfView(Attachments) : 65.0f;
}

float ACountyFirearm::GetEffectiveRecoilPitch() const
{
	return Definition ? Definition->GetModifiedRecoilPitch(Attachments) : 1.0f;
}

float ACountyFirearm::GetEffectiveRecoilYaw() const
{
	return Definition ? Definition->GetModifiedRecoilYaw(Attachments) : 0.4f;
}

void ACountyFirearm::SetAttachments(const FCountyWeaponAttachmentLoadout& NewAttachments)
{
	if (!HasAuthority())
	{
		return;
	}
	Attachments = NewAttachments;
	const int32 MaxMag = GetEffectiveMagazineCapacity();
	if (CurrentMagazineAmmo > MaxMag)
	{
		CurrentMagazineAmmo = MaxMag;
	}
	ApplyDefinitionPresentation();
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, MaxMag);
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
	AssetDefinition = Definition && Definition->IsAsset() ? Definition.Get() : nullptr;
	CatalogDefinitionId = Definition && !AssetDefinition ? Definition->DefinitionId : NAME_None;
	if (Definition)
	{
		Attachments = Definition->DefaultAttachments;
	}
	ApplyDefinitionPresentation();
	const int32 EffectiveMag = GetEffectiveMagazineCapacity();
	if (!bMagazineInitialized && Definition)
	{
		CurrentMagazineAmmo = FMath::Max(0, EffectiveMag);
		bMagazineInitialized = true;
		OnAmmoChanged.Broadcast(CurrentMagazineAmmo, EffectiveMag);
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
	return TryFireByController(FiringController, bAiming, bMoving, ShotsFiredThisTrigger, bOutMuzzleObstructed);
}

bool ACountyFirearm::TryFireByController(
	AController* FiringController,
	const bool bAiming,
	const bool bMoving,
	const int32 ShotsFiredThisTrigger,
	bool& bOutMuzzleObstructed)
{
	bOutMuzzleObstructed = false;
	if (!HasAuthority() || !FiringController || !Definition || !bEquipped
		|| FirearmState == ECountyFirearmState::Reloading || FirearmState == ECountyFirearmState::Unequipped
		|| FirearmState == ECountyFirearmState::Holstering)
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
	const float SpreadDegrees = Definition->GetModifiedSpreadDegrees(bAiming, bMoving, ShotsFiredThisTrigger, Attachments);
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
				FMath::Max(1, Definition->BaseDamage),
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
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, GetEffectiveMagazineCapacity());
	SetFirearmState(CurrentMagazineAmmo == 0 ? ECountyFirearmState::Empty : ECountyFirearmState::Firing);
	const FVector TracerStart = MuzzleTransform.GetLocation();
	FVector TracerEnd = TargetPoint;
	if (FVector::DistSquared(TracerStart, TracerEnd) < 2500.0f)
	{
		TracerEnd = TracerStart + AimDirection * FMath::Max(4000.0f, Definition->EffectiveRangeCm);
	}
	MulticastPlayFiringPresentation(ShotsFiredThisTrigger == 0, TracerStart, TracerEnd);
	if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		const float NoiseRange = Definition->GetModifiedNoiseRangeCm(Attachments);
		const float Loudness = Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor ? 0.35f : 1.0f;
		CombatSubsystem->ReportNoise(FiringController->GetPawn(), MuzzleLocation, Loudness, NoiseRange, TEXT("firearm"));

		// Ensure shooting directly at another player (PvP) always reports an incident to police dispatch,
		// even if default PvP health damage is disabled on the target pawn.
		APawn* FiringPawn = FiringController->GetPawn();
		if (FiringPawn && FiringPawn->IsPlayerControlled() && GetWorld())
		{
			const float CheckRange = FMath::Max(4000.0f, Definition->EffectiveRangeCm);
			const FVector SweepStart = MuzzleLocation + AimDirection * 25.0f;
			const FVector SweepEnd = MuzzleLocation + AimDirection * CheckRange;
			FCollisionQueryParams PvPParams(SCENE_QUERY_STAT(CountyFirearmPvPReport), false, FiringPawn);
			PvPParams.AddIgnoredActor(this);
			TArray<FHitResult> PvPHits;
			GetWorld()->SweepMultiByChannel(
				PvPHits, SweepStart, SweepEnd, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(36.0f), PvPParams);
			for (const FHitResult& PvPHit : PvPHits)
			{
				APawn* TargetPawn = Cast<APawn>(PvPHit.GetActor());
				if (TargetPawn && TargetPawn != FiringPawn && TargetPawn->IsPlayerControlled())
				{
					CombatSubsystem->ReportInjuryIncident(
						TargetPawn,
						FiringPawn,
						PvPHit.ImpactPoint.IsZero() ? TargetPawn->GetActorLocation() : FVector(PvPHit.ImpactPoint),
						FString::Printf(TEXT("pvp_shot_%u"), ++PvPShotSequence),
						false);
					break;
				}
			}
		}
	}
	return true;
}

void ACountyFirearm::BeginReload()
{
	const int32 EffectiveMag = GetEffectiveMagazineCapacity();
	if (HasAuthority() && bEquipped && Definition && FirearmState != ECountyFirearmState::Holstering
		&& CurrentMagazineAmmo < EffectiveMag)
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
	const int32 EffectiveMag = GetEffectiveMagazineCapacity();
	const int32 Required = FMath::Max(0, EffectiveMag - CurrentMagazineAmmo);
	const int32 Transfer = FMath::Min(Required, AvailableReserveAmmo);
	CurrentMagazineAmmo += Transfer;
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, EffectiveMag);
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
		return;
	}
	if (!bNewEquipped || !IsValid(NewOwnerPawn))
	{
		SetStored();
		return;
	}
	EquippedPawn = NewOwnerPawn;
	bEquipped = true;
	bStored = false;
	SetActorScale3D(FVector::OneVector);
	SetCollisionForWorldPickup(false);
	SetReplicateMovement(false);
	SetActorHiddenInGame(false);
	ApplyDefinitionPresentation();
	AttachWeaponToHand(NewOwnerPawn);
	SetActorTickEnabled(true);
	PlayActionPose(Definition ? Definition->EquipAnimation : nullptr);
	SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty);
	ForceNetUpdate();
}

FTransform ACountyFirearm::GetHandAttachmentTransform() const
{
	FTransform Grip = Definition ? Definition->HandGripTransform : FTransform::Identity;
	if (Definition)
	{
		Grip.SetTranslation(Grip.GetTranslation() * Definition->WorldMeshScale);
	}
	Grip.SetScale3D(FVector::OneVector);
	return Grip;
}

void ACountyFirearm::AttachWeaponToHand(APawn* Pawn)
{
	static const FName HandBone(TEXT("hand_r"));
	ACharacter* Character = Cast<ACharacter>(Pawn);
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(Pawn))
	{
		if (UCountyCharacterAppearanceComponent* Appearance = CountyCharacter->GetAppearanceComponent())
		{
			if (USkeletalMeshComponent* VisibleMesh = Appearance->GetPresentationMesh())
			{
				Mesh = VisibleMesh;
			}
		}
	}
	if (!Mesh || !Mesh->DoesSocketExist(HandBone))
	{
		return;
	}
	if (GetRootComponent()->GetAttachParent() != Mesh || GetRootComponent()->GetAttachSocketName() != HandBone)
	{
		if (USceneComponent* PreviousMesh = HandAttachmentMesh.Get())
		{
			RemoveTickPrerequisiteComponent(PreviousMesh);
		}
		AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandBone);
		HandAttachmentMesh = Mesh;
		AddTickPrerequisiteComponent(Mesh);
		SetActorRelativeTransform(GetHandAttachmentTransform());
	}
	PresentationPawn = Pawn;
}

float ACountyFirearm::BeginHolster()
{
	const float Duration = Definition ? FMath::Clamp(Definition->HolsterDurationSeconds, 0.1f, 0.8f) : 0.24f;
	if (HasAuthority() && bEquipped)
	{
		SetFirearmState(ECountyFirearmState::Holstering);
		MulticastPlayHolsterPresentation(Duration);
	}
	return Duration;
}

void ACountyFirearm::SetStored()
{
	if (!HasAuthority())
	{
		return;
	}
	SetActorTickEnabled(false);
	ClearEquippedPresentation();
	CancelReload();
	bEquipped = false;
	bStored = true;
	EquippedPawn = nullptr;
	SetActorScale3D(FVector::OneVector);
	SetReplicateMovement(false);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorHiddenInGame(true);
	if (MainMesh)
	{
		MainMesh->SetHiddenInGame(false, true);
	}
	SetCollisionForWorldPickup(false);
	SetFirearmState(ECountyFirearmState::Unequipped);
	ForceNetUpdate();
}

void ACountyFirearm::DropToWorld()
{
	if (!HasAuthority())
	{
		return;
	}
	SetActorTickEnabled(false);
	ClearEquippedPresentation();
	CancelReload();
	bEquipped = false;
	bStored = false;
	EquippedPawn = nullptr;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorScale3D(FVector::OneVector);
	ApplyDefinitionPresentation();
	if (MainMesh)
	{
		MainMesh->SetHiddenInGame(false, true);
	}
	SetActorHiddenInGame(false);
	SetReplicateMovement(true);
	SetCollisionForWorldPickup(true);
	PickupCollision->SetPhysicsLinearVelocity(FVector(0.0f, 0.0f, 40.0f));
	SetFirearmState(CurrentMagazineAmmo > 0 ? ECountyFirearmState::Unequipped : ECountyFirearmState::Empty);
	ForceNetUpdate();
}

void ACountyFirearm::ResetToInitialPickupState()
{
	if (!HasAuthority() || !Definition)
	{
		return;
	}
	SetActorTickEnabled(false);
	ClearEquippedPresentation();
	CancelReload();
	bEquipped = false;
	bStored = false;
	EquippedPawn = nullptr;
	SetOwner(nullptr);
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorScale3D(FVector::OneVector);
	SetActorTransform(InitialPickupTransform, false, nullptr, ETeleportType::TeleportPhysics);
	CurrentMagazineAmmo = Definition->MagazineCapacity;
	bMagazineInitialized = true;
	bStartingReserveGranted = false;
	CurrentFireModeIndex = Definition->AvailableFireModes.IsValidIndex(Definition->InitialFireModeIndex)
		? Definition->InitialFireModeIndex
		: 0;
	ApplyDefinitionPresentation();
	if (MainMesh)
	{
		MainMesh->SetHiddenInGame(false, true);
	}
	SetActorHiddenInGame(false);
	SetReplicateMovement(true);
	SetCollisionForWorldPickup(true);
	SetFirearmState(ECountyFirearmState::Unequipped);
	OnAmmoChanged.Broadcast(CurrentMagazineAmmo, Definition->MagazineCapacity);
	ForceNetUpdate();
}

void ACountyFirearm::UpdateAimingPresentation(
	APawn* OwnerPawn,
	const bool bAiming,
	const bool bFirstPerson,
	const float DeltaSeconds)
{
	if (DeltaSeconds > 0.0f)
	{
		RecoilKickBackCm = FMath::FInterpTo(RecoilKickBackCm, 0.0f, DeltaSeconds, 18.0f);
		RecoilKickPitchDeg = FMath::FInterpTo(RecoilKickPitchDeg, 0.0f, DeltaSeconds, 16.0f);
	}
	else
	{
		RecoilKickBackCm = 0.0f;
		RecoilKickPitchDeg = 0.0f;
	}

	if (!IsValid(OwnerPawn) || !bEquipped)
	{
		ClearEquippedPresentation();
		return;
	}
	AttachWeaponToHand(OwnerPawn);
	const bool bHolstering = FirearmState == ECountyFirearmState::Holstering;
	const bool bReloading = FirearmState == ECountyFirearmState::Reloading;
	const bool bCanAim = bAiming && !bHolstering && !bReloading;
	UpdateAimPose(OwnerPawn, bCanAim);
	if (HasAuthority() && !bReloading && !bHolstering)
	{
		SetFirearmState(bCanAim ? ECountyFirearmState::Aiming : (CurrentMagazineAmmo > 0 ? ECountyFirearmState::Ready : ECountyFirearmState::Empty));
	}
	if (!bFirstPerson || bHolstering)
	{
		FirstPersonAimAlpha = 0.0f;
		ClearFirstPersonViewmodel();
		if (!bCanAim || !Definition)
		{
			SetActorRelativeTransform(GetHandAttachmentTransform());
			// Do NOT drive hand IK from a firearm attached as a child of hand_r:
			// that creates a parent/child feedback loop that twists the arm and drifts the gun.
			UpdateWeaponPoseTargets(OwnerPawn, false, true);
			return;
		}

		// Anchor the aimed weapon cleanly to the character's right shoulder/chest in actor space
		// (never to hand_r itself, which causes a feedback loop and floats the gun above the head).
		const bool bShoulderWeapon = Definition->Category != ECountyFirearmCategory::Handgun;
		FRotator AimRotation = OwnerPawn->GetBaseAimRotation();
		AimRotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(AimRotation.Pitch) + RecoilKickPitchDeg, -55.0f, 55.0f);
		AimRotation.Roll = 0.0f;
		const FVector ActorFwd = OwnerPawn->GetActorForwardVector().GetSafeNormal2D();
		const FVector ActorRight = OwnerPawn->GetActorRightVector().GetSafeNormal2D();
		const FVector ShoulderPivot = OwnerPawn->GetActorLocation()
			+ ActorRight * (bShoulderWeapon ? 18.0f : 15.0f)
			+ FVector(0.0f, 0.0f, bShoulderWeapon ? 34.0f : 30.0f);
		const FVector AimDir = AimRotation.Vector().GetSafeNormal();
		const float ForwardReach = bShoulderWeapon ? 32.0f : 36.0f;
		const FVector RawGripLoc = Definition->RightHandGripTransform.GetLocation()
			* Definition->WorldMeshScale * GetActorScale3D();
		const FVector ClampedGripLoc(
			FMath::Clamp(RawGripLoc.X, -25.0f, 25.0f),
			FMath::Clamp(RawGripLoc.Y, -12.0f, 12.0f),
			FMath::Clamp(RawGripLoc.Z, -18.0f, 18.0f));
		const FVector KickOffset = -AimDir * (RecoilKickBackCm * 0.4f);
		FVector WeaponLocation = ShoulderPivot + AimDir * ForwardReach - AimRotation.RotateVector(ClampedGripLoc) + KickOffset;
		// Keep weapon firmly at shoulder/chest level — never let extreme pitch or bad grip offsets float it above the head.
		const float MaxWeaponZ = OwnerPawn->GetActorLocation().Z + 62.0f;
		const float MinWeaponZ = OwnerPawn->GetActorLocation().Z - 5.0f;
		WeaponLocation.Z = FMath::Clamp(WeaponLocation.Z, MinWeaponZ, MaxWeaponZ);
		if (WeaponLocation.ContainsNaN())
		{
			WeaponLocation = ShoulderPivot + ActorFwd * ForwardReach;
		}
		SetActorLocationAndRotation(WeaponLocation, AimRotation, false, nullptr, ETeleportType::TeleportPhysics);
		UpdateWeaponPoseTargets(OwnerPawn, true, true);
		return;
	}
	if (ATP_ThirdPersonCharacter* CountyCharacter = Cast<ATP_ThirdPersonCharacter>(OwnerPawn))
	{
		UCameraComponent* Camera = CountyCharacter->GetFirstPersonCamera();
		UCountyCharacterAppearanceComponent* Appearance = CountyCharacter->GetAppearanceComponent();
		USkeletalMeshComponent* PresentationMesh = Appearance ? Appearance->GetPresentationMesh() : CountyCharacter->GetMesh();
		if (Camera && PresentationMesh && Definition)
		{
			// The networked weapon remains attached to the hand for third-person
			// observers. This local mesh follows the camera continuously in view space.
			UpdateFirstPersonViewmodel(Camera, PresentationMesh, bCanAim, DeltaSeconds);
			UpdateWeaponPoseTargets(OwnerPawn, !bReloading, true);
		}
	}
}

void ACountyFirearm::UpdateFirstPersonViewmodel(
	UCameraComponent* Camera,
	USkeletalMeshComponent* PresentationMesh,
	const bool bAiming,
	const float DeltaSeconds)
{
	if (!Camera || !Definition)
	{
		ClearFirstPersonViewmodel();
		return;
	}

	if (!FirstPersonViewmodel)
	{
		FirstPersonViewmodel = NewObject<UStaticMeshComponent>(this, TEXT("FirstPersonWeaponViewmodel"), RF_Transient);
		if (!FirstPersonViewmodel)
		{
			return;
		}
		FirstPersonViewmodel->SetMobility(EComponentMobility::Movable);
		FirstPersonViewmodel->SetupAttachment(Camera);
		FirstPersonViewmodel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonViewmodel->SetGenerateOverlapEvents(false);
		FirstPersonViewmodel->SetCanEverAffectNavigation(false);
		FirstPersonViewmodel->SetReceivesDecals(false);
		FirstPersonViewmodel->SetCastShadow(false);
		FirstPersonViewmodel->SetIsReplicated(false);
		FirstPersonViewmodel->RegisterComponent();
	}
	else if (FirstPersonViewmodel->GetAttachParent() != Camera)
	{
		FirstPersonViewmodel->AttachToComponent(Camera, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}

	UStaticMesh* EquippedMesh = Definition->EquippedMesh ? Definition->EquippedMesh : Definition->WorldMesh;
	FirstPersonViewmodel->SetStaticMesh(EquippedMesh);
	FirstPersonViewmodel->SetVisibility(EquippedMesh != nullptr, true);
	MainMesh->SetOwnerNoSee(EquippedMesh != nullptr);

	const float PresentationScale = FMath::Max(0.01f, Definition->WorldMeshScale * Definition->FirstPersonWeaponScale);
	FVector SightTarget(FMath::Clamp(Definition->FirstPersonSightDistanceCm, 40.0f, 150.0f), 0.0f, 0.0f);
	FVector GripTarget = Definition->FirstPersonHipGripOffset;
	if (PresentationMesh)
	{
		float MinimumSightDistance = 20.0f;
		float MaximumSightDistance = 150.0f;
		const FVector RightGripOffsetFromSight =
			(Definition->RightHandGripTransform.GetLocation() - Definition->SightAlignmentTransform.GetLocation())
			* PresentationScale;
		bool bReachRangeFound = GetCameraSpaceSightDistanceRange(
			Camera, PresentationMesh, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"),
			RightGripOffsetFromSight, MinimumSightDistance, MaximumSightDistance);
		if (Definition->bUseSupportHand)
		{
			float SupportMinimum = 20.0f;
			float SupportMaximum = 150.0f;
			const FVector LeftGripOffsetFromSight =
				(Definition->LeftHandGripTransform.GetLocation() - Definition->SightAlignmentTransform.GetLocation())
				* PresentationScale;
			if (GetCameraSpaceSightDistanceRange(
				Camera, PresentationMesh, TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"),
				LeftGripOffsetFromSight, SupportMinimum, SupportMaximum))
			{
				MinimumSightDistance = FMath::Max(MinimumSightDistance, SupportMinimum);
				MaximumSightDistance = FMath::Min(MaximumSightDistance, SupportMaximum);
				bReachRangeFound = bReachRangeFound && MinimumSightDistance <= MaximumSightDistance;
			}
			else
			{
				bReachRangeFound = false;
			}
		}
		if (bReachRangeFound)
		{
			const float ReachableMaximum = FMath::Max(1.0f, MaximumSightDistance);
			const float ReachableMinimum = FMath::Min(FMath::Max(1.0f, MinimumSightDistance), ReachableMaximum);
			SightTarget.X = FMath::Clamp(SightTarget.X, ReachableMinimum, ReachableMaximum);
		}
		if (DeltaSeconds > 0.0f && EquippedMesh)
		{
			const FBox MeshBox = EquippedMesh->GetBoundingBox();
			const float MinRearClearanceX = 16.0f + (Definition->SightAlignmentTransform.GetLocation().X - MeshBox.Min.X) * PresentationScale;
			SightTarget.X = FMath::Clamp(FMath::Max(SightTarget.X, MinRearClearanceX), 20.0f, 75.0f);
		}
	}
	if (PresentationMesh)
	{
		FVector RightShoulder;
		FVector LeftShoulder;
		float RightReach = 0.0f;
		float LeftReach = 0.0f;
		const bool bHasRightReach = GetComfortableArmReach(
			PresentationMesh, TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"), RightShoulder, RightReach);
		const bool bHasLeftReach = Definition->bUseSupportHand && GetComfortableArmReach(
			PresentationMesh, TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"), LeftShoulder, LeftReach);
		if (bHasRightReach)
		{
			const FTransform CameraTransform = Camera->GetComponentTransform();
			const FVector LeftGripOffset = CameraTransform.TransformVectorNoScale(
				(Definition->LeftHandGripTransform.GetLocation() - Definition->RightHandGripTransform.GetLocation())
				* PresentationScale);
			FVector RightGripTarget = CameraTransform.TransformPosition(GripTarget);
			for (int32 Iteration = 0; Iteration < 12; ++Iteration)
			{
				RightGripTarget = ProjectOntoReachSphere(RightGripTarget, RightShoulder, RightReach);
				if (bHasLeftReach)
				{
					RightGripTarget = ProjectOntoReachSphere(
						RightGripTarget, LeftShoulder - LeftGripOffset, LeftReach);
				}
			}
			GripTarget = CameraTransform.InverseTransformPosition(RightGripTarget);
		}
	}
	FirstPersonAimAlpha = (DeltaSeconds > 0.0f)
		? FMath::FInterpTo(FirstPersonAimAlpha, bAiming ? 1.0f : 0.0f, DeltaSeconds, 18.0f)
		: (bAiming ? 1.0f : 0.0f);
	const float OpticRaiseCm = (Attachments.Optic != ECountyOpticAttachment::None) ? 2.2f : 0.0f;
	const FVector AimRelativeLocation = SightTarget
		- (Definition->SightAlignmentTransform.GetLocation() + FVector(0.0f, 0.0f, OpticRaiseCm)) * PresentationScale;
	const FVector HipRelativeLocation = GripTarget - Definition->RightHandGripTransform.GetLocation() * PresentationScale;
	const FVector RecoilOffset(-RecoilKickBackCm, 0.0f, RecoilKickBackCm * 0.14f);
	FirstPersonViewmodel->SetRelativeRotation(FRotator(RecoilKickPitchDeg, 0.0f, 0.0f));
	FirstPersonViewmodel->SetRelativeScale3D(FVector(PresentationScale));
	FirstPersonViewmodel->SetRelativeLocation(FMath::Lerp(HipRelativeLocation, AimRelativeLocation, FirstPersonAimAlpha) + RecoilOffset);
	UpdateAttachmentMeshes(FirstPersonViewmodel, true);
}

void ACountyFirearm::ClearFirstPersonViewmodel()
{
	ClearFirstPersonAttachments();
	if (FirstPersonViewmodel)
	{
		FirstPersonViewmodel->DestroyComponent();
		FirstPersonViewmodel = nullptr;
	}
	if (MainMesh)
	{
		MainMesh->SetOwnerNoSee(false);
		MainMesh->SetHiddenInGame(bStored, true);
	}
}

void ACountyFirearm::UpdateWeaponPoseTargets(APawn* OwnerPawn, const bool bUseTargets, const bool bUseAimAnimationHandRotations)
{
	ATP_ThirdPersonCharacter* Character = Cast<ATP_ThirdPersonCharacter>(OwnerPawn);
	UCountyCharacterAppearanceComponent* Appearance = Character ? Character->GetAppearanceComponent() : nullptr;
	USkeletalMeshComponent* PresentationMesh = Appearance ? Appearance->GetPresentationMesh() : nullptr;
	UCountyCharacterRetargetAnimInstance* RetargetAnim = PresentationMesh
		? Cast<UCountyCharacterRetargetAnimInstance>(PresentationMesh->GetAnimInstance())
		: nullptr;
	if (!RetargetAnim)
	{
		return;
	}

	FCountyWeaponPoseTargets Targets;
	if (bUseTargets && Definition && PresentationMesh)
	{
		const bool bUseFirstPersonMesh = FirstPersonViewmodel && FirstPersonViewmodel->IsVisible();
		const FTransform WeaponTransform = bUseFirstPersonMesh
			? FirstPersonViewmodel->GetComponentTransform()
			: MainMesh->GetComponentTransform();
		const FTransform MeshTransform = PresentationMesh->GetComponentTransform();
		Targets.bEnabled = true;
		Targets.bUseSupportHand = Definition->bUseSupportHand;
		// Preserve natural anatomical wrist alignment via forearm IK delta so hands/arms never twist backwards.
		Targets.bOverrideLeftHandRotation = false;
		Targets.bOverrideRightHandRotation = false;
		(void)bUseAimAnimationHandRotations;

		const FVector WorldRightGrip = WeaponTransform.TransformPosition(Definition->RightHandGripTransform.GetLocation());
		const FVector WorldLeftGrip = WeaponTransform.TransformPosition(Definition->LeftHandGripTransform.GetLocation());
		Targets.RightHandTarget = MeshTransform.InverseTransformPosition(WorldRightGrip);
		Targets.RightHandRotation = MeshTransform.InverseTransformRotation(
			WeaponTransform.TransformRotation(Definition->RightHandGripTransform.GetRotation())).Rotator();

		// Use stable anatomical world-space elbow poles derived from the actor frame
		// (NEVER the current frame's lowerarm bone position, which causes sudden flips/twists!).
		const FVector ActorOrigin = OwnerPawn->GetActorLocation() + FVector(0.0f, 0.0f, 34.0f);
		const FVector ActorFwd = OwnerPawn->GetActorForwardVector().GetSafeNormal2D();
		const FVector ActorRight = OwnerPawn->GetActorRightVector().GetSafeNormal2D();
		const FVector RightPoleWorld = ActorOrigin + ActorRight * 58.0f - ActorFwd * 18.0f - FVector::UpVector * 28.0f;
		const FVector LeftPoleWorld = ActorOrigin - ActorRight * 50.0f - ActorFwd * 10.0f - FVector::UpVector * 30.0f;
		Targets.RightElbowPole = MeshTransform.InverseTransformPosition(RightPoleWorld);

		Targets.LeftHandTarget = MeshTransform.InverseTransformPosition(WorldLeftGrip);
		Targets.LeftHandRotation = MeshTransform.InverseTransformRotation(
			WeaponTransform.TransformRotation(Definition->LeftHandGripTransform.GetRotation())).Rotator();
		Targets.LeftElbowPole = MeshTransform.InverseTransformPosition(LeftPoleWorld);
	}
	RetargetAnim->SetWeaponPoseTargets(Targets);
}


void ACountyFirearm::UpdateAimPose(APawn* OwnerPawn, const bool bAiming)
{
	ACharacter* Character = Cast<ACharacter>(OwnerPawn);
	const bool bStationaryOnGround = Character && !Character->GetCharacterMovement()->IsFalling()
		&& Character->GetVelocity().SizeSquared2D() < FMath::Square(20.0f);
	if (!bAiming || !bStationaryOnGround || !Definition || !Definition->AimPose)
	{
		StopAimPose();
		return;
	}

	USkeletalMeshComponent* CharacterMesh = Character ? Character->GetMesh() : nullptr;
	UAnimInstance* AnimInstance = CharacterMesh ? CharacterMesh->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}
	if (ActionMontage && AnimInstance->Montage_IsActive(ActionMontage))
	{
		return;
	}
	if (AimPoseMesh.Get() == CharacterMesh && AimPoseMontage && AnimInstance->Montage_IsPlaying(AimPoseMontage))
	{
		return;
	}

	StopAimPose();
	AimPoseMesh = CharacterMesh;
	// Dynamic montage segments with LoopingCount 0 have zero duration in UE 5.9.
	// A large finite loop keeps the authored ADS pose active until aim is released.
	AimPoseMontage = PlayCharacterAnimation(OwnerPawn, Definition->AimPose, 1.0f, 10000);
}

void ACountyFirearm::StopAimPose()
{
	if (USkeletalMeshComponent* CharacterMesh = AimPoseMesh.Get())
	{
		if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance(); AnimInstance && AimPoseMontage
			&& AnimInstance->Montage_IsPlaying(AimPoseMontage))
		{
			AnimInstance->Montage_Stop(0.1f, AimPoseMontage);
		}
	}
	AimPoseMontage = nullptr;
	AimPoseMesh.Reset();
}

void ACountyFirearm::PlayActionPose(UAnimSequenceBase* Animation, const float PlayRate)
{
	StopAimPose();
	StopActionPose();
	ActionMontage = PlayCharacterAnimation(PresentationPawn.Get(), Animation, PlayRate);
}

void ACountyFirearm::StopActionPose()
{
	const ACharacter* Character = Cast<ACharacter>(PresentationPawn.Get());
	const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr; Anim && ActionMontage)
	{
		Anim->Montage_Stop(0.08f, ActionMontage);
	}
	ActionMontage = nullptr;
}

void ACountyFirearm::ClearEquippedPresentation()
{
	FirstPersonAimAlpha = 0.0f;
	RecoilKickBackCm = 0.0f;
	RecoilKickPitchDeg = 0.0f;
	StopAimPose();
	StopActionPose();
	ClearFirstPersonViewmodel();
	if (APawn* Pawn = PresentationPawn.Get())
	{
		UpdateWeaponPoseTargets(Pawn, false);
	}
	PresentationPawn.Reset();
	if (USceneComponent* PreviousMesh = HandAttachmentMesh.Get())
	{
		RemoveTickPrerequisiteComponent(PreviousMesh);
	}
	HandAttachmentMesh.Reset();
}

void ACountyFirearm::HideMuzzleFlash()
{
	const FVector LocalMuzzle = Definition ? Definition->MuzzleTransform.GetLocation() : FVector(48.0f, 0.0f, 2.0f);
	if (MuzzleFlashMesh)
	{
		MuzzleFlashMesh->SetVisibility(false, true);
		MuzzleFlashMesh->SetRelativeLocation(LocalMuzzle);
	}
	if (MuzzleFlashLight)
	{
		MuzzleFlashLight->SetVisibility(false, true);
		MuzzleFlashLight->SetRelativeLocation(LocalMuzzle);
	}
}

void ACountyFirearm::MulticastPlayFiringPresentation_Implementation(
	const bool bPlayCharacterFireAnimation,
	const FVector TracerStart,
	const FVector TracerEnd)
{
	(void)TracerStart;
	(void)TracerEnd;
	if (!Definition)
	{
		return;
	}
	RecoilKickBackCm = FMath::Clamp(RecoilKickBackCm + FMath::Clamp(GetEffectiveRecoilPitch() * 1.8f, 1.2f, 4.5f), 0.0f, 6.5f);
	RecoilKickPitchDeg = FMath::Clamp(RecoilKickPitchDeg + FMath::Clamp(GetEffectiveRecoilPitch() * 1.5f, 1.0f, 5.5f), 0.0f, 8.0f);

	if (bPlayCharacterFireAnimation)
	{
		PlayActionPose(Definition->FireAnimation);
	}
	if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
	{
		if (Definition->FireSound)
		{
			const float Pitch = Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor ? 1.32f : 1.0f;
			const float Vol = Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor ? 0.45f : 1.0f;
			CombatSubsystem->PlaySpatialSound(Definition->FireSound, GetMuzzleLocation(), Vol, Pitch);
		}
	}
	if (Definition->MuzzleEffect)
	{
		const FTransform VisualMuzzle = FirstPersonViewmodel && FirstPersonViewmodel->IsVisible()
			? Definition->MuzzleTransform * FirstPersonViewmodel->GetComponentTransform()
			: GetMuzzleWorldTransform();
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), Definition->MuzzleEffect, VisualMuzzle.GetLocation(), VisualMuzzle.Rotator());
	}
	else if (Attachments.Muzzle != ECountyMuzzleAttachment::Suppressor)
	{
		const FVector ViewMuzzleLocation = FirstPersonViewmodel && FirstPersonViewmodel->IsVisible()
			? FirstPersonViewmodel->GetComponentTransform().TransformPosition(Definition->MuzzleTransform.GetLocation())
			: GetMuzzleLocation();
		MuzzleFlashMesh->SetWorldLocation(ViewMuzzleLocation);
		MuzzleFlashLight->SetWorldLocation(ViewMuzzleLocation);
		MuzzleFlashMesh->SetVisibility(true, true);
		MuzzleFlashLight->SetVisibility(true, true);
		GetWorld()->GetTimerManager().SetTimer(MuzzleFlashTimer, this, &ACountyFirearm::HideMuzzleFlash, 0.045f, false);
	}
}

void ACountyFirearm::MulticastPlayReloadPresentation_Implementation()
{
	if (!Definition)
	{
		return;
	}
	const float ReloadPlayRate = Definition->ReloadAnimation
		? Definition->ReloadAnimation->GetPlayLength() / GetEffectiveReloadDuration()
		: 1.0f;
	PlayActionPose(Definition->ReloadAnimation, ReloadPlayRate);
	if (Definition->ReloadSound)
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->PlaySpatialSound(Definition->ReloadSound, GetActorLocation(), 0.7f);
		}
	}
}

void ACountyFirearm::MulticastPlayHolsterPresentation_Implementation(const float Duration)
{
	if (!Definition)
	{
		return;
	}
	UAnimSequenceBase* Animation = Definition->HolsterAnimation ? Definition->HolsterAnimation.Get() : Definition->EquipAnimation.Get();
	if (Animation)
	{
		const float Direction = Definition->HolsterAnimation ? 1.0f : -1.0f;
		PlayActionPose(Animation, Direction * Animation->GetPlayLength() / FMath::Max(0.1f, Duration));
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
	if (!HasAuthority() || !IsValid(Interactor) || bEquipped || bStored || !Definition)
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
	UCountyFirearmDefinition* ResolvedDefinition = AssetDefinition;
	if (!CatalogDefinitionId.IsNone())
	{
		ResolvedDefinition = Definition && Definition->DefinitionId == CatalogDefinitionId
			? Definition.Get()
			: UCountyFirearmDefinition::CreateArsenalDefinition(this, CatalogDefinitionId);
	}
	if (ResolvedDefinition && Definition != ResolvedDefinition)
	{
		Definition = ResolvedDefinition;
		ApplyDefinitionPresentation();
	}
	else if (Definition)
	{
		UStaticMesh* DesiredMesh = bEquipped && Definition->EquippedMesh ? Definition->EquippedMesh.Get() : Definition->WorldMesh.Get();
		if (DesiredMesh && MainMesh->GetStaticMesh() != DesiredMesh)
		{
			ApplyDefinitionPresentation();
		}
	}
	OnStateChanged.Broadcast(FirearmState);
	if (Definition)
	{
		OnAmmoChanged.Broadcast(CurrentMagazineAmmo, GetEffectiveMagazineCapacity());
	}
	SetActorHiddenInGame(bStored);
	const bool bIsWorldPickup = !bEquipped && !bStored;
	if (PickupCollision->IsSimulatingPhysics() != bIsWorldPickup)
	{
		SetCollisionForWorldPickup(bIsWorldPickup);
	}
	SetActorTickEnabled(bEquipped && IsValid(EquippedPawn));
	if (bEquipped && IsValid(EquippedPawn))
	{
		const bool bNewEquippedPawn = PresentationPawn.Get() != EquippedPawn.Get();
		AttachWeaponToHand(EquippedPawn);
		if (bNewEquippedPawn && Definition)
		{
			PlayActionPose(Definition->EquipAnimation);
		}
	}
	else
	{
		ClearEquippedPresentation();
	}
	UpdateAttachmentMeshes(MainMesh, false);
}

void ACountyFirearm::OnRep_Attachments()
{
	ApplyDefinitionPresentation();
	if (Definition)
	{
		OnAmmoChanged.Broadcast(CurrentMagazineAmmo, GetEffectiveMagazineCapacity());
	}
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
	UMaterialInterface* EmissiveMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	const ECountyFirearmCategory Category = Definition ? Definition->Category : ECountyFirearmCategory::Handgun;
	const FVector MuzzleLocation = Definition ? Definition->MuzzleTransform.GetLocation() : FVector(48.0f, 0.0f, 2.0f);
	const float FlashScale = Category == ECountyFirearmCategory::Shotgun ? 0.24f : 0.15f;
	MuzzleFlashMesh->SetRelativeLocation(MuzzleLocation);
	MuzzleFlashMesh->SetRelativeScale3D(FVector(FlashScale, FlashScale * 0.45f, FlashScale * 0.45f));
	MuzzleFlashLight->SetRelativeLocation(MuzzleLocation);
	if (UMaterialInterface* FlashBaseMaterial = EmissiveMaterial ? EmissiveMaterial : BasicMaterial)
	{
		if (UMaterialInstanceDynamic* FlashMaterial = UMaterialInstanceDynamic::Create(FlashBaseMaterial, this, TEXT("MuzzleFlashTint")))
		{
			FlashMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(12.0f, 6.5f, 1.8f, 1.0f));
			MuzzleFlashMesh->SetMaterial(0, FlashMaterial);
		}
	}

	const UStaticMesh* SelectedMesh = nullptr;
	if (Definition)
	{
		SelectedMesh = bEquipped && Definition->EquippedMesh ? Definition->EquippedMesh : Definition->WorldMesh;
	}
	if (SelectedMesh)
	{
		MainMesh->SetStaticMesh(const_cast<UStaticMesh*>(SelectedMesh));
		// The fallback blockout tint is an override material. Static mesh components
		// keep overrides when SetStaticMesh changes the mesh, which would otherwise
		// mask every imported PBR skin with a flat colored material.
		MainMesh->EmptyOverrideMaterials();
		MainMesh->SetRelativeScale3D(FVector(Definition ? Definition->WorldMeshScale : 1.0f));
		MainMesh->SetVisibility(true, true);
		BarrelMesh->SetVisibility(false, true);
		GripMesh->SetVisibility(false, true);
		StockMesh->SetVisibility(false, true);
		SightMesh->SetVisibility(false, true);
		UpdateAttachmentMeshes(MainMesh, false);
		return;
	}

	UpdateAttachmentMeshes(MainMesh, false);

	MainMesh->SetVisibility(true, true);
	MainMesh->SetRelativeScale3D(FVector::OneVector);
	BarrelMesh->SetVisibility(true, true);
	GripMesh->SetVisibility(true, true);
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
	return GetMuzzleWorldTransform().GetLocation();
}

FTransform ACountyFirearm::GetMuzzleWorldTransform() const
{
	const FTransform WeaponTransform = MainMesh->GetComponentTransform();
	return Definition ? Definition->MuzzleTransform * WeaponTransform : WeaponTransform;
}

void ACountyFirearm::TraceIntendedAim(AController* FiringController, FVector& OutTarget, bool& bOutMuzzleObstructed) const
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

void ACountyFirearm::ClearFirstPersonAttachments()
{
	for (UStaticMeshComponent* Comp : FirstPersonAttachmentMeshes)
	{
		if (Comp)
		{
			Comp->DestroyComponent();
		}
	}
	FirstPersonAttachmentMeshes.Reset();
}

void ACountyFirearm::UpdateAttachmentMeshes(USceneComponent* ParentMesh, const bool bUseFirstPersonSet)
{
	if (!ParentMesh || !Definition)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

	auto ApplyMat = [&](UStaticMeshComponent* Comp, const FLinearColor& Color, const bool bGlow = false)
	{
		if (!Comp) return;
		UMaterialInterface* Base = (bGlow && EmissiveMat) ? EmissiveMat : BasicMat;
		if (Base)
		{
			if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Comp))
			{
				Mat->SetVectorParameterValue(TEXT("Color"), Color);
				Comp->SetMaterial(0, Mat);
			}
		}
	};

	const FVector MuzzleLoc = Definition->MuzzleTransform.GetLocation();
	const FVector SightLoc = Definition->SightAlignmentTransform.GetLocation();
	const FVector LeftGripLoc = Definition->LeftHandGripTransform.GetLocation();
	const FVector RightGripLoc = Definition->RightHandGripTransform.GetLocation();

	auto ConfigureSlotMeshes = [&](UStaticMeshComponent* OpticComp, UStaticMeshComponent* MuzzleComp,
		UStaticMeshComponent* UnderComp, UStaticMeshComponent* MagComp)
	{
		if (OpticComp)
		{
			const bool bShow = (Attachments.Optic != ECountyOpticAttachment::None);
			OpticComp->SetVisibility(bShow, true);
			if (bShow && Cube && Cyl)
			{
				if (Attachments.Optic == ECountyOpticAttachment::TacticalScope2x || Attachments.Optic == ECountyOpticAttachment::LongRangeScope4x)
				{
					const float ScopeLen = Attachments.Optic == ECountyOpticAttachment::LongRangeScope4x ? 0.22f : 0.16f;
					OpticComp->SetStaticMesh(Cyl);
					OpticComp->SetRelativeLocation(SightLoc + FVector(-2.0f, 0.0f, 2.0f));
					OpticComp->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
					OpticComp->SetRelativeScale3D(FVector(0.032f, 0.032f, ScopeLen));
					ApplyMat(OpticComp, FLinearColor(0.06f, 0.07f, 0.08f, 1.0f));
				}
				else
				{
					OpticComp->SetStaticMesh(Cube);
					OpticComp->SetRelativeLocation(SightLoc + FVector(-1.5f, 0.0f, 1.2f));
					OpticComp->SetRelativeRotation(FRotator::ZeroRotator);
					OpticComp->SetRelativeScale3D(Attachments.Optic == ECountyOpticAttachment::HoloSight
						? FVector(0.065f, 0.032f, 0.035f)
						: FVector(0.055f, 0.025f, 0.028f));
					ApplyMat(OpticComp, FLinearColor(0.09f, 0.10f, 0.12f, 1.0f));
				}
			}
		}
		if (MuzzleComp)
		{
			const bool bShow = (Attachments.Muzzle != ECountyMuzzleAttachment::None);
			MuzzleComp->SetVisibility(bShow, true);
			if (bShow && Cyl)
			{
				MuzzleComp->SetStaticMesh(Cyl);
				const bool bSuppressor = (Attachments.Muzzle == ECountyMuzzleAttachment::Suppressor);
				const float LenScale = bSuppressor ? 0.14f : 0.055f;
				const float RadScale = bSuppressor ? 0.026f : (Attachments.Muzzle == ECountyMuzzleAttachment::HeavyChoke ? 0.032f : 0.024f);
				MuzzleComp->SetRelativeLocation(MuzzleLoc + FVector(LenScale * 48.0f, 0.0f, 0.0f));
				MuzzleComp->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
				MuzzleComp->SetRelativeScale3D(FVector(RadScale, RadScale, LenScale));
				ApplyMat(MuzzleComp, FLinearColor(0.05f, 0.05f, 0.06f, 1.0f));
			}
		}
		if (UnderComp)
		{
			const bool bShow = (Attachments.Underbarrel != ECountyUnderbarrelAttachment::None);
			UnderComp->SetVisibility(bShow, true);
			if (bShow && Cube)
			{
				UnderComp->SetStaticMesh(Cube);
				const bool bLaser = (Attachments.Underbarrel == ECountyUnderbarrelAttachment::TacticalLaser);
				UnderComp->SetRelativeLocation(LeftGripLoc + FVector(4.0f, 0.0f, bLaser ? -1.5f : -4.2f));
				UnderComp->SetRelativeRotation(FRotator::ZeroRotator);
				UnderComp->SetRelativeScale3D(bLaser
					? FVector(0.075f, 0.020f, 0.020f)
					: FVector(0.028f, 0.024f, 0.085f));
				ApplyMat(UnderComp, bLaser ? FLinearColor(0.2f, 4.5f, 0.4f, 1.0f) : FLinearColor(0.11f, 0.12f, 0.13f, 1.0f), bLaser);
			}
		}
		if (MagComp)
		{
			const bool bShow = (Attachments.Magazine != ECountyMagazineAttachment::Standard);
			MagComp->SetVisibility(bShow, true);
			if (bShow && Cube)
			{
				MagComp->SetStaticMesh(Cube);
				const bool bExt = (Attachments.Magazine == ECountyMagazineAttachment::ExtendedMag);
				MagComp->SetRelativeLocation(RightGripLoc + FVector(9.0f, 0.0f, bExt ? -9.0f : -5.0f));
				MagComp->SetRelativeRotation(FRotator(0.0f, 0.0f, -8.0f));
				MagComp->SetRelativeScale3D(FVector(0.042f, 0.024f, bExt ? 0.14f : 0.085f));
				ApplyMat(MagComp, bExt ? FLinearColor(0.16f, 0.17f, 0.19f, 1.0f) : FLinearColor(0.24f, 0.36f, 0.48f, 1.0f));
			}
		}
	};

	if (!bUseFirstPersonSet)
	{
		if (AttachmentOpticMesh && AttachmentOpticMesh->GetAttachParent() != ParentMesh)
			AttachmentOpticMesh->AttachToComponent(ParentMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		if (AttachmentMuzzleMesh && AttachmentMuzzleMesh->GetAttachParent() != ParentMesh)
			AttachmentMuzzleMesh->AttachToComponent(ParentMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		if (AttachmentUnderbarrelMesh && AttachmentUnderbarrelMesh->GetAttachParent() != ParentMesh)
			AttachmentUnderbarrelMesh->AttachToComponent(ParentMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		if (AttachmentMagazineMesh && AttachmentMagazineMesh->GetAttachParent() != ParentMesh)
			AttachmentMagazineMesh->AttachToComponent(ParentMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

		ConfigureSlotMeshes(AttachmentOpticMesh, AttachmentMuzzleMesh, AttachmentUnderbarrelMesh, AttachmentMagazineMesh);
		return;
	}

	if (FirstPersonAttachmentMeshes.Num() < 4)
	{
		ClearFirstPersonAttachments();
		for (int32 i = 0; i < 4; ++i)
		{
			UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("FPAttach_%d"), i), RF_Transient);
			if (Comp)
			{
				Comp->SetMobility(EComponentMobility::Movable);
				Comp->SetupAttachment(ParentMesh);
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Comp->SetGenerateOverlapEvents(false);
				Comp->SetCastShadow(false);
				Comp->SetIsReplicated(false);
				Comp->RegisterComponent();
				FirstPersonAttachmentMeshes.Add(Comp);
			}
		}
	}
	else
	{
		for (UStaticMeshComponent* Comp : FirstPersonAttachmentMeshes)
		{
			if (Comp && Comp->GetAttachParent() != ParentMesh)
			{
				Comp->AttachToComponent(ParentMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			}
		}
	}
	if (FirstPersonAttachmentMeshes.Num() == 4)
	{
		ConfigureSlotMeshes(FirstPersonAttachmentMeshes[0], FirstPersonAttachmentMeshes[1], FirstPersonAttachmentMeshes[2], FirstPersonAttachmentMeshes[3]);
	}
}

