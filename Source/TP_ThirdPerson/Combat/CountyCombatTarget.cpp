// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatTarget.h"

#include "Combat/CountyDamageTypes.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACountyCombatTarget::ACountyCombatTarget()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BasicShapeMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto MakeTintedMaterial = [this, BasicShapeMaterial](const FName Name, const FLinearColor Color) -> UMaterialInterface*
	{
		UMaterialInstanceDynamic* Material = BasicShapeMaterial
			? UMaterialInstanceDynamic::Create(BasicShapeMaterial, this, Name)
			: nullptr;
		if (Material)
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
		return Material;
	};

	StandMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stand"));
	StandMesh->SetupAttachment(SceneRoot);
	StandMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	StandMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 70.0f));
	StandMesh->SetRelativeScale3D(FVector(0.08f, 0.08f, 0.70f));
	StandMesh->SetMaterial(0, MakeTintedMaterial(TEXT("TargetStandMaterial"), FLinearColor(0.12f, 0.18f, 0.22f)));
	if (CubeMesh.Succeeded())
	{
		StandMesh->SetStaticMesh(CubeMesh.Object);
	}

	BackboardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backboard"));
	BackboardMesh->SetupAttachment(SceneRoot);
	BackboardMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	BackboardMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
	BackboardMesh->SetRelativeScale3D(FVector(0.06f, 0.62f, 0.62f));
	BackboardMesh->SetMaterial(0, MakeTintedMaterial(TEXT("TargetBoardMaterial"), FLinearColor(0.045f, 0.065f, 0.08f)));
	if (CubeMesh.Succeeded())
	{
		BackboardMesh->SetStaticMesh(CubeMesh.Object);
	}

	TargetFaceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetFace"));
	TargetFaceMesh->SetupAttachment(BackboardMesh);
	TargetFaceMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	TargetFaceMesh->SetRelativeLocation(FVector(-54.0f, 0.0f, 0.0f));
	TargetFaceMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	TargetFaceMesh->SetRelativeScale3D(FVector(0.68f, 0.68f, 0.06f));
	TargetFaceMesh->SetMaterial(0, MakeTintedMaterial(TEXT("TargetFaceMaterial"), FLinearColor(0.84f, 0.86f, 0.80f)));
	if (CylinderMesh.Succeeded())
	{
		TargetFaceMesh->SetStaticMesh(CylinderMesh.Object);
	}

	TargetRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetRing"));
	TargetRingMesh->SetupAttachment(BackboardMesh);
	TargetRingMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	TargetRingMesh->SetRelativeLocation(FVector(-58.0f, 0.0f, 0.0f));
	TargetRingMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	TargetRingMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.06f));
	TargetRingMesh->SetMaterial(0, MakeTintedMaterial(TEXT("TargetRingMaterial"), FLinearColor(0.92f, 0.34f, 0.15f)));
	TargetRingMesh->SetStaticMesh(CylinderMesh.Succeeded() ? CylinderMesh.Object : nullptr);

	TargetCenterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetCenter"));
	TargetCenterMesh->SetupAttachment(BackboardMesh);
	TargetCenterMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	TargetCenterMesh->SetRelativeLocation(FVector(-62.0f, 0.0f, 0.0f));
	TargetCenterMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	TargetCenterMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 0.06f));
	TargetCenterMesh->SetMaterial(0, MakeTintedMaterial(TEXT("TargetCenterMaterial"), FLinearColor(0.08f, 0.56f, 0.70f)));
	TargetCenterMesh->SetStaticMesh(CylinderMesh.Succeeded() ? CylinderMesh.Object : nullptr);

	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("Health"));

	TargetLabelComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TargetDistanceLabel"));
	TargetLabelComponent->SetupAttachment(BackboardMesh);
	TargetLabelComponent->SetRelativeLocation(FVector(-66.0f, 0.0f, 70.0f));
	TargetLabelComponent->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	TargetLabelComponent->SetRelativeScale3D(FVector(1.0f, 1.5f, 1.5f));
	TargetLabelComponent->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	TargetLabelComponent->SetWorldSize(24.0f);
	TargetLabelComponent->SetTextRenderColor(FColor(45, 60, 67));
	TargetLabelComponent->SetText(TargetLabel);
}

void ACountyCombatTarget::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyCombatTarget, TargetLabel);
	DOREPLIFETIME(ACountyCombatTarget, SurfaceType);
	DOREPLIFETIME(ACountyCombatTarget, bTargetDisabled);
}

void ACountyCombatTarget::BeginPlay()
{
	Super::BeginPlay();
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddUniqueDynamic(this, &ACountyCombatTarget::OnTargetHealthChanged);
		HealthComponent->OnDeath.AddUniqueDynamic(this, &ACountyCombatTarget::OnTargetDeath);
	}
	ApplyTargetConfiguration();
	ApplyTargetDisabledState();
}


void ACountyCombatTarget::SetTargetConfiguration(const FText& NewLabel, const ECountyRangeTargetSurface NewSurface)
{
	if (!HasAuthority())
	{
		return;
	}
	TargetLabel = NewLabel;
	SurfaceType = NewSurface;
	ApplyTargetConfiguration();
	ForceNetUpdate();
}

void ACountyCombatTarget::ApplyTargetConfiguration()
{
	UpdateTargetLabel();
	if (!RuntimePhysicalMaterial)
	{
		RuntimePhysicalMaterial = NewObject<UPhysicalMaterial>(this, TEXT("TargetSurfaceMaterial"));
	}
	if (!RuntimePhysicalMaterial)
	{
		return;
	}
	switch (SurfaceType)
	{
	case ECountyRangeTargetSurface::Metal: RuntimePhysicalMaterial->SurfaceType = SurfaceType1; break;
	case ECountyRangeTargetSurface::Wood: RuntimePhysicalMaterial->SurfaceType = SurfaceType3; break;
	case ECountyRangeTargetSurface::Concrete: RuntimePhysicalMaterial->SurfaceType = SurfaceType2; break;
	case ECountyRangeTargetSurface::Paper: RuntimePhysicalMaterial->SurfaceType = SurfaceType7; break;
	case ECountyRangeTargetSurface::Reactive: RuntimePhysicalMaterial->SurfaceType = SurfaceType8; break;
	default: RuntimePhysicalMaterial->SurfaceType = SurfaceType_Default; break;
	}
	BackboardMesh->SetPhysMaterialOverride(RuntimePhysicalMaterial);
	TargetFaceMesh->SetPhysMaterialOverride(RuntimePhysicalMaterial);
	TargetRingMesh->SetPhysMaterialOverride(RuntimePhysicalMaterial);
	TargetCenterMesh->SetPhysMaterialOverride(RuntimePhysicalMaterial);
}

void ACountyCombatTarget::ResetTarget()
{
	if (HasAuthority() && HealthComponent)
	{
		HealthComponent->ResetHealth();
		bTargetDisabled = false;
		ApplyTargetDisabledState();
		ForceNetUpdate();
	}
}

void ACountyCombatTarget::UpdateTargetLabel()
{
	if (!TargetLabelComponent)
	{
		return;
	}
	if (bTargetDisabled)
	{
		TargetLabelComponent->SetText(FText::FromString(FString::Printf(TEXT("%s  [DOWN]"), *TargetLabel.ToString())));
		TargetLabelComponent->SetTextRenderColor(FColor(220, 60, 60));
		return;
	}
	if (HealthComponent && HealthComponent->GetCurrentHealth() < HealthComponent->GetMaximumHealth())
	{
		TargetLabelComponent->SetText(FText::FromString(FString::Printf(
			TEXT("%s  [%d/%d]"), *TargetLabel.ToString(),
			HealthComponent->GetCurrentHealth(), HealthComponent->GetMaximumHealth())));
		TargetLabelComponent->SetTextRenderColor(FColor(235, 165, 45));
		return;
	}
	TargetLabelComponent->SetText(TargetLabel);
	TargetLabelComponent->SetTextRenderColor(FColor(45, 60, 67));
}

void ACountyCombatTarget::RestoreTargetRotation()
{
	if (!bTargetDisabled && BackboardMesh)
	{
		BackboardMesh->SetRelativeRotation(FRotator::ZeroRotator);
	}
}

void ACountyCombatTarget::OnTargetHealthChanged(const FCountyHealthChange& Change)
{
	UpdateTargetLabel();
	if (!bTargetDisabled && Change.CurrentHealth < Change.PreviousHealth && BackboardMesh && GetWorld())
	{
		BackboardMesh->SetRelativeRotation(FRotator(-14.0f, 0.0f, 0.0f));
		GetWorld()->GetTimerManager().SetTimer(
			HitReactionTimer, this, &ACountyCombatTarget::RestoreTargetRotation, 0.11f, false);
	}
}

void ACountyCombatTarget::OnTargetDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	(void)FatalDamageEvent;
	bTargetDisabled = true;
	ApplyTargetDisabledState();
	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

void ACountyCombatTarget::OnRep_TargetDisabled()
{
	ApplyTargetDisabledState();
}

void ACountyCombatTarget::OnRep_TargetConfiguration()
{
	ApplyTargetConfiguration();
}

void ACountyCombatTarget::ApplyTargetDisabledState()
{
	SetActorEnableCollision(!bTargetDisabled);
	SetActorHiddenInGame(bTargetDisabled && SurfaceType == ECountyRangeTargetSurface::Reactive);
	if (BackboardMesh)
	{
		if (bTargetDisabled)
		{
			if (GetWorld())
			{
				GetWorld()->GetTimerManager().ClearTimer(HitReactionTimer);
			}
			BackboardMesh->SetRelativeLocation(FVector(28.0f, 0.0f, 108.0f));
			BackboardMesh->SetRelativeRotation(FRotator(-84.0f, 0.0f, 0.0f));
		}
		else
		{
			BackboardMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 145.0f));
			BackboardMesh->SetRelativeRotation(FRotator::ZeroRotator);
		}
	}
	UpdateTargetLabel();
}

