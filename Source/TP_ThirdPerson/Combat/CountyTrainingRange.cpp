// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyTrainingRange.h"

#include "Combat/CountyAmmoPickup.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatTarget.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TP_ThirdPersonCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 WeaponCount = 5;
	constexpr float RangeTargetDistancesCm[] = {500.0f, 1500.0f, 2500.0f, 5000.0f, 10000.0f, 20000.0f};
	const TCHAR* WeaponAssetPaths[WeaponCount] = {
		TEXT("/Game/County/Combat/Weapons/DA_TrainingHandgun.DA_TrainingHandgun"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingShotgun.DA_TrainingShotgun"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingRifle.DA_TrainingRifle"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingScopedRifle.DA_TrainingScopedRifle"),
		TEXT("/Game/County/Combat/Weapons/DA_TrainingAutomaticRifle.DA_TrainingAutomaticRifle")
	};

	UMaterialInterface* CreateTintedPrimitiveMaterial(UObject* Outer, const FName Name, const FLinearColor Color)
	{
		UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInstanceDynamic* Material = Parent ? UMaterialInstanceDynamic::Create(Parent, Outer, Name) : nullptr;
		if (Material)
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
		return Material;
	}

	void ConfigurePrimitive(UStaticMeshComponent* Component, UStaticMesh* Mesh, const FVector& Location,
		const FVector& Scale, UMaterialInterface* Material, const bool bCollision = true)
	{
		if (!Component)
		{
			return;
		}
		Component->SetStaticMesh(Mesh);
		Component->SetRelativeLocation(Location);
		Component->SetRelativeScale3D(Scale);
		Component->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (Material)
		{
			Component->SetMaterial(0, Material);
		}
	}
}

ACountyTrainingRange::ACountyTrainingRange()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RangeRoot"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* BaseMaterial = BasicMaterial.Object;
	static ConstructorHelpers::FClassFinder<ATP_ThirdPersonCharacter> TrainingCharacterBP(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	WeaponClass = ACountyFirearm::StaticClass();
	TargetClass = ACountyCombatTarget::StaticClass();
	if (TrainingCharacterBP.Succeeded())
	{
		TrainingCharacterClass = TrainingCharacterBP.Class;
	}
	for (const TCHAR* AssetPath : WeaponAssetPaths)
	{
		WeaponDefinitionAssets.Add(TSoftObjectPtr<UCountyFirearmDefinition>(FSoftObjectPath(AssetPath)));
	}

	RangeFloor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangeFloor"));
	RangeFloor->SetupAttachment(SceneRoot);
	// The workbench, weapons, and ammunition are placed behind the firing line.
	// Extend the collision floor under that staging area so players stand at the
	// same elevation as the range instead of aiming from below its tabletop.
	ConfigurePrimitive(RangeFloor, CubeMesh.Object, FVector(10700.0f, 0.0f, -8.0f),
		FVector(226.0f, 20.0f, 0.16f), BaseMaterial);

	Backstop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backstop"));
	Backstop->SetupAttachment(SceneRoot);
	ConfigurePrimitive(Backstop, CubeMesh.Object, FVector(21300.0f, 0.0f, 510.0f),
		FVector(2.0f, 18.0f, 10.0f), BaseMaterial);

	WorkbenchTop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchTop"));
	WorkbenchTop->SetupAttachment(SceneRoot);
	ConfigurePrimitive(WorkbenchTop, CubeMesh.Object, FVector(-350.0f, 0.0f, 96.0f), FVector(3.0f, 6.0f, 0.12f),
		BaseMaterial);

	const FVector LegPositions[] = {
		FVector(-500.0f, -250.0f, 45.0f), FVector(-200.0f, -250.0f, 45.0f),
		FVector(-500.0f, 250.0f, 45.0f), FVector(-200.0f, 250.0f, 45.0f)
	};
	UStaticMeshComponent* Legs[] = {
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchLegA")),
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchLegB")),
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchLegC")),
		CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WorkbenchLegD"))
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Legs); ++Index)
	{
		Legs[Index]->SetupAttachment(SceneRoot);
		ConfigurePrimitive(Legs[Index], CubeMesh.Object, LegPositions[Index], FVector(0.12f, 0.12f, 0.9f),
			BaseMaterial);
	}
	WorkbenchLegA = Legs[0];
	WorkbenchLegB = Legs[1];
	WorkbenchLegC = Legs[2];
	WorkbenchLegD = Legs[3];

	ConsoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RangeResetConsole"));
	ConsoleMesh->SetupAttachment(SceneRoot);
	ConfigurePrimitive(ConsoleMesh, CubeMesh.Object, FVector(-350.0f, 430.0f, 55.0f), FVector(0.35f, 0.24f, 0.55f),
		BaseMaterial);

	ResetCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ResetInteractionCollision"));
	ResetCollision->SetupAttachment(SceneRoot);
	ResetCollision->SetRelativeLocation(FVector(-350.0f, 430.0f, 95.0f));
	ResetCollision->SetBoxExtent(FVector(42.0f, 38.0f, 70.0f));
	ResetCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ResetCollision->SetCollisionObjectType(ECC_WorldDynamic);
	ResetCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	ResetCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	RangeTitle = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RangeTitle"));
	RangeTitle->SetupAttachment(SceneRoot);
	RangeTitle->SetRelativeLocation(FVector(-420.0f, 0.0f, 250.0f));
	RangeTitle->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	RangeTitle->SetText(FText::FromString(TEXT("COUNTY TRAINING RANGE")));
	RangeTitle->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	RangeTitle->SetWorldSize(70.0f);
	RangeTitle->SetTextRenderColor(FColor(105, 220, 230));

	FiringLine = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FiringLine"));
	FiringLine->SetupAttachment(SceneRoot);
	FiringLine->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FiringLine->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	FiringLine->SetRelativeScale3D(FVector(0.06f, 9.0f, 0.025f));
	FiringLine->SetStaticMesh(CubeMesh.Object);
	FiringLine->SetMaterial(0, BaseMaterial);

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RangeTargetDistancesCm); ++Index)
	{
		const FName MarkerName(*FString::Printf(TEXT("DistanceMarker_%d"), Index));
		UTextRenderComponent* Marker = CreateDefaultSubobject<UTextRenderComponent>(MarkerName);
		Marker->SetupAttachment(SceneRoot);
		Marker->SetRelativeLocation(FVector(RangeTargetDistancesCm[Index] - 140.0f, -520.0f, 28.0f));
		Marker->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
		Marker->SetText(FText::FromString(FString::Printf(TEXT("%.0f m"), RangeTargetDistancesCm[Index] / 100.0f)));
		Marker->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
		Marker->SetWorldSize(45.0f);
		Marker->SetTextRenderColor(FColor(105, 220, 230));
		DistanceMarkers.Add(Marker);
	}

	ResetLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("RangeResetLabel"));
	ResetLabel->SetupAttachment(ResetCollision);
	ResetLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	ResetLabel->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	ResetLabel->SetText(FText::FromString(TEXT("RESET RANGE  [E]")));
	ResetLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	ResetLabel->SetWorldSize(35.0f);
	ResetLabel->SetTextRenderColor(FColor(175, 245, 245));
}

void ACountyTrainingRange::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}
	if (RangeFloor) RangeFloor->SetMaterial(0, CreateTintedPrimitiveMaterial(RangeFloor, TEXT("RangeFloorMaterial"), FLinearColor(0.14f, 0.18f, 0.19f)));
	if (Backstop) Backstop->SetMaterial(0, CreateTintedPrimitiveMaterial(Backstop, TEXT("RangeBackstopMaterial"), FLinearColor(0.075f, 0.11f, 0.13f)));
	if (WorkbenchTop) WorkbenchTop->SetMaterial(0, CreateTintedPrimitiveMaterial(WorkbenchTop, TEXT("WorkbenchMaterial"), FLinearColor(0.25f, 0.19f, 0.13f)));
	if (WorkbenchLegA) WorkbenchLegA->SetMaterial(0, CreateTintedPrimitiveMaterial(WorkbenchLegA, TEXT("WorkbenchLegMaterial0"), FLinearColor(0.18f, 0.14f, 0.10f)));
	if (WorkbenchLegB) WorkbenchLegB->SetMaterial(0, CreateTintedPrimitiveMaterial(WorkbenchLegB, TEXT("WorkbenchLegMaterial1"), FLinearColor(0.18f, 0.14f, 0.10f)));
	if (WorkbenchLegC) WorkbenchLegC->SetMaterial(0, CreateTintedPrimitiveMaterial(WorkbenchLegC, TEXT("WorkbenchLegMaterial2"), FLinearColor(0.18f, 0.14f, 0.10f)));
	if (WorkbenchLegD) WorkbenchLegD->SetMaterial(0, CreateTintedPrimitiveMaterial(WorkbenchLegD, TEXT("WorkbenchLegMaterial3"), FLinearColor(0.18f, 0.14f, 0.10f)));
	if (ConsoleMesh) ConsoleMesh->SetMaterial(0, CreateTintedPrimitiveMaterial(ConsoleMesh, TEXT("ResetConsoleMaterial"), FLinearColor(0.06f, 0.32f, 0.36f)));
	if (FiringLine) FiringLine->SetMaterial(0, CreateTintedPrimitiveMaterial(FiringLine, TEXT("FiringLineMaterial"), FLinearColor(0.95f, 0.72f, 0.20f)));
}

void ACountyTrainingRange::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		SpawnRangeContents();
	}
}

void ACountyTrainingRange::SpawnRangeContents()
{
	if (!GetWorld())
	{
		return;
	}

	const FRotator Facing = GetActorRotation();
	const FVector Forward = Facing.Vector();
	const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	for (int32 Index = 0; Index < WeaponCount; ++Index)
	{
		UCountyFirearmDefinition* Definition = LoadWeaponDefinition(Index);
		const FVector WeaponLocation = GetActorLocation() + Forward * -350.0f + Right * ((Index - 2) * 105.0f) + FVector::UpVector * 127.0f;
		if (ACountyFirearm* Weapon = GetWorld()->SpawnActor<ACountyFirearm>(WeaponClass, WeaponLocation, Facing, Parameters))
		{
			Weapon->SetDefinition(Definition);
			RangeWeapons.Add(Weapon);
		}
	}

	for (int32 Index = 0; Index < (bCompactTownHallArmory ? 2 : UE_ARRAY_COUNT(RangeTargetDistancesCm)); ++Index)
	{
		const FVector TargetLocation = GetActorLocation() + Forward * RangeTargetDistancesCm[Index];
		if (ACountyCombatTarget* Target = GetWorld()->SpawnActor<ACountyCombatTarget>(TargetClass, TargetLocation, Facing, Parameters))
		{
			const FText TargetLabel = FText::Format(NSLOCTEXT("CountyRange", "TargetDistance", "{0} m"),
				FText::AsNumber(FMath::RoundToInt(RangeTargetDistancesCm[Index] / 100.0f)));
			Target->SetTargetConfiguration(TargetLabel,
				(bCompactTownHallArmory ? (Index == 1) : (Index == 2)) ? ECountyRangeTargetSurface::Metal : ECountyRangeTargetSurface::Paper);
			RangeTargets.Add(Target);
		}
	}

	if (TrainingCharacterClass)
	{
		const FVector DummyLocation = bCompactTownHallArmory
			? (GetActorLocation() + Forward * 1250.0f + Right * 380.0f + FVector::UpVector * 96.0f)
			: (GetActorLocation() + Forward * 7500.0f + Right * 620.0f + FVector::UpVector * 96.0f);
		TrainingCharacter = GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(TrainingCharacterClass, DummyLocation, Facing, Parameters);
		if (TrainingCharacter)
		{
			if (UCountyCombatLifeComponent* Life = TrainingCharacter->FindComponentByClass<UCountyCombatLifeComponent>())
			{
				Life->SetDevelopmentAutoRespawn(false);
			}
			if (UCountyHealthComponent* Health = TrainingCharacter->GetHealthComponent())
			{
				Health->SetInvulnerable(false);
			}
			TrainingCharacter->GetCharacterMovement()->DisableMovement();
		}
	}

	const FName AmmoTypes[] = {TEXT("training.pistol"), TEXT("training.shell"), TEXT("training.rifle"), TEXT("training.precision"), TEXT("training.auto")};
	const int32 AmmoCounts[] = {48, 24, 64, 25, 108};
	for (int32 Index = 0; Index < WeaponCount; ++Index)
	{
		const FVector AmmoLocation = GetActorLocation() + Forward * -490.0f + Right * ((Index - 2) * 105.0f) + FVector::UpVector * 129.0f;
		if (ACountyAmmoPickup* Pickup = GetWorld()->SpawnActor<ACountyAmmoPickup>(AmmoLocation, Facing, Parameters))
		{
			Pickup->AmmunitionType = AmmoTypes[Index];
			Pickup->RoundCount = AmmoCounts[Index];
			Pickup->ForceNetUpdate();
			RangeAmmoPickups.Add(Pickup);
			AmmoPickupInitialTransforms.Add(Pickup->GetActorTransform());
			AmmoPickupInitialCounts.Add(Pickup->RoundCount);
			AmmoPickupAmmunitionTypes.Add(Pickup->AmmunitionType);
		}
	}

	BuildRangeVisuals();
}

UCountyFirearmDefinition* ACountyTrainingRange::LoadWeaponDefinition(const int32 Index)
{
	if (WeaponDefinitionAssets.IsValidIndex(Index))
	{
		if (UCountyFirearmDefinition* Definition = WeaponDefinitionAssets[Index].LoadSynchronous())
		{
			LoadedWeaponDefinitions.AddUnique(Definition);
			return Definition;
		}
	}
	if (Index >= 0 && Index < UE_ARRAY_COUNT(WeaponAssetPaths))
	{
		if (UCountyFirearmDefinition* Definition = LoadObject<UCountyFirearmDefinition>(nullptr, WeaponAssetPaths[Index]))
		{
			LoadedWeaponDefinitions.AddUnique(Definition);
			return Definition;
		}
	}
	return CreateFallbackDefinition(Index);
}

UCountyFirearmDefinition* ACountyTrainingRange::CreateFallbackDefinition(const int32 Index)
{
	const ECountyFirearmCategory Categories[] = {
		ECountyFirearmCategory::Handgun, ECountyFirearmCategory::Shotgun, ECountyFirearmCategory::Rifle,
		ECountyFirearmCategory::ScopedRifle, ECountyFirearmCategory::AutomaticRifle
	};
	const TCHAR* Names[] = {TEXT("Handgun"), TEXT("Shotgun"), TEXT("Standard Rifle"), TEXT("Scoped Rifle"), TEXT("Automatic Rifle")};
	const TCHAR* DefinitionIds[] = {
		TEXT("training.handgun"), TEXT("training.shotgun"), TEXT("training.rifle"),
		TEXT("training.scoped_rifle"), TEXT("training.automatic_rifle")};
	const FName AmmoTypes[] = {TEXT("training.pistol"), TEXT("training.shell"), TEXT("training.rifle"), TEXT("training.precision"), TEXT("training.auto")};
	const int32 Magazines[] = {12, 6, 24, 5, 36};
	const int32 Damage[] = {24, 12, 28, 70, 18};
	const int32 Pellets[] = {1, 8, 1, 1, 1};
	const float FireIntervals[] = {0.28f, 0.78f, 0.18f, 1.05f, 0.09f};
	const float Ranges[] = {2000.0f, 1800.0f, 7500.0f, 15000.0f, 6500.0f};
	const float Spreads[] = {1.8f, 8.0f, 0.5f, 0.12f, 1.1f};
	const float Speeds[] = {27000.0f, 18000.0f, 35000.0f, 50000.0f, 32000.0f};
	if (Index < 0 || Index >= WeaponCount)
	{
		return nullptr;
	}

	UCountyFirearmDefinition* Definition = NewObject<UCountyFirearmDefinition>(this,
		FName(*FString::Printf(TEXT("RuntimeFallbackWeaponDefinition_%d"), Index)), RF_Transient);
	Definition->DefinitionId = FName(DefinitionIds[Index]);
	Definition->DisplayName = FText::FromString(Names[Index]);
	Definition->Category = Categories[Index];
	Definition->AmmunitionType = AmmoTypes[Index];
	Definition->MagazineCapacity = Magazines[Index];
	Definition->StartingReserveAmmo = Index == 1 ? 24 : (Index == 3 ? 25 : (Index == 4 ? 108 : 48));
	Definition->AvailableFireModes = Index == 4
		? TArray<ECountyFireMode>{ECountyFireMode::SemiAutomatic, ECountyFireMode::FullyAutomatic}
		: TArray<ECountyFireMode>{ECountyFireMode::SemiAutomatic};
	Definition->InitialFireModeIndex = Index == 4 ? 1 : 0;
	Definition->FireIntervalSeconds = FireIntervals[Index];
	Definition->ReloadDurationSeconds = Index == 1 ? 2.0f : (Index == 3 ? 2.2f : 1.55f);
	Definition->BaseDamage = Damage[Index];
	Definition->ProjectileSpeedCmPerSecond = Speeds[Index];
	Definition->ProjectileGravityScale = Index == 3 ? 0.02f : 0.0f;
	Definition->ProjectileLifetimeSeconds = 8.0f;
	Definition->EffectiveRangeCm = Ranges[Index];
	Definition->MinimumDamageScaleBeyondEffectiveRange = 0.35f;
	Definition->BaseSpreadDegrees = Spreads[Index];
	Definition->MovingSpreadDegrees = Index == 1 ? 2.5f : (Index == 3 ? 2.0f : 1.0f);
	Definition->AimedSpreadScale = Index == 3 ? 0.18f : (Index == 1 ? 0.60f : 0.35f);
	Definition->SustainedFireSpreadPerShotDegrees = Index == 4 ? 0.13f : 0.0f;
	Definition->ProjectilesPerShot = Pellets[Index];
	Definition->AimedFieldOfView = Index == 3 ? 70.0f : 65.0f;
	Definition->ScopeMagnification = Index == 3 ? 3.5f : 1.0f;
	Definition->MuzzleTransform = FTransform(FRotator::ZeroRotator,
		FVector(Index == 0 ? 68.0f : (Index == 3 ? 98.0f : (Index == 2 ? 84.0f : 79.0f)), 0.0f, 2.0f));
	Definition->SightAlignmentTransform = FTransform(FRotator::ZeroRotator,
		FVector(Index == 0 ? 24.0f : 35.0f, 0.0f, Index == 3 ? 9.0f : 7.0f));
	LoadedWeaponDefinitions.Add(Definition);
	return Definition;
}

void ACountyTrainingRange::ConfigureAsTownHallArmory()
{
	bCompactTownHallArmory = true;
	if (RangeFloor)
	{
		RangeFloor->SetRelativeLocation(FVector(650.0f, 0.0f, -8.0f));
		RangeFloor->SetRelativeScale3D(FVector(28.0f, 15.0f, 0.16f));
	}
	if (Backstop)
	{
		Backstop->SetRelativeLocation(FVector(2000.0f, 0.0f, 220.0f));
		Backstop->SetRelativeScale3D(FVector(1.5f, 14.0f, 4.4f));
	}
	if (RangeTitle)
	{
		RangeTitle->SetText(FText::FromString(TEXT("TOWN HALL ARMORY & TARGETS")));
		RangeTitle->SetWorldSize(52.0f);
	}
	for (int32 Index = 2; Index < DistanceMarkers.Num(); ++Index)
	{
		if (DistanceMarkers[Index])
		{
			DistanceMarkers[Index]->SetVisibility(false);
		}
	}
}

void ACountyTrainingRange::BuildRangeVisuals()
{
	if (!GetWorld())
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube)
	{
		FiringLine->SetStaticMesh(Cube);
	}
}

FText ACountyTrainingRange::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return FText::FromString(TEXT("E  Reset range, targets, equipment and ammunition"));
}

bool ACountyTrainingRange::Interact_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor))
	{
		return false;
	}
	APlayerController* PlayerController = Cast<APlayerController>(Interactor);
	if (!PlayerController)
	{
		if (APawn* Pawn = Cast<APawn>(Interactor))
		{
			PlayerController = Cast<APlayerController>(Pawn->GetController());
		}
	}
	if (!PlayerController)
	{
		return false;
	}
	if (UCountyEquipmentComponent* Equipment = PlayerController->FindComponentByClass<UCountyEquipmentComponent>())
	{
		Equipment->ResetForDevelopmentRange();
	}
	ResetRangeContents();
	return true;
}

bool ACountyTrainingRange::IsResetInteractionComponent(const UPrimitiveComponent* Component) const
{
	return Component != nullptr && (Component == ResetCollision.Get() || Component == ConsoleMesh.Get());
}

bool ACountyTrainingRange::IsRangeOwned(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	for (const TObjectPtr<ACountyCombatTarget>& Target : RangeTargets)
	{
		if (Target.Get() == Actor)
		{
			return true;
		}
	}
	for (const TObjectPtr<ACountyFirearm>& Weapon : RangeWeapons)
	{
		if (Weapon.Get() == Actor)
		{
			return true;
		}
	}
	for (const TObjectPtr<ACountyAmmoPickup>& Pickup : RangeAmmoPickups)
	{
		if (Pickup.Get() == Actor)
		{
			return true;
		}
	}
	return TrainingCharacter.Get() == Actor;
}

void ACountyTrainingRange::ResetRangeContents()
{
	if (!HasAuthority())
	{
		return;
	}
	for (ACountyCombatTarget* Target : RangeTargets)
	{
		if (IsValid(Target))
		{
			Target->ResetTarget();
		}
	}
	if (IsValid(TrainingCharacter))
	{
		if (UCountyCombatLifeComponent* Life = TrainingCharacter->FindComponentByClass<UCountyCombatLifeComponent>())
		{
			Life->ResetLifeForDevelopment();
		}
		TrainingCharacter->GetCharacterMovement()->DisableMovement();
	}
	for (int32 Index = 0; Index < RangeAmmoPickups.Num(); ++Index)
	{
		ACountyAmmoPickup* Pickup = RangeAmmoPickups[Index];
		if (!IsValid(Pickup))
		{
			const FTransform InitialTransform = AmmoPickupInitialTransforms.IsValidIndex(Index)
				? AmmoPickupInitialTransforms[Index]
				: FTransform::Identity;
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = this;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Pickup = GetWorld()->SpawnActor<ACountyAmmoPickup>(ACountyAmmoPickup::StaticClass(), InitialTransform, SpawnParameters);
			if (!Pickup)
			{
				continue;
			}
			RangeAmmoPickups[Index] = Pickup;
		}
		Pickup->RoundCount = AmmoPickupInitialCounts.IsValidIndex(Index) ? AmmoPickupInitialCounts[Index] : 30;
		Pickup->AmmunitionType = AmmoPickupAmmunitionTypes.IsValidIndex(Index)
			? AmmoPickupAmmunitionTypes[Index]
			: NAME_None;
		if (AmmoPickupInitialTransforms.IsValidIndex(Index))
		{
			Pickup->SetActorTransform(AmmoPickupInitialTransforms[Index]);
		}
		Pickup->ForceNetUpdate();
	}
}
