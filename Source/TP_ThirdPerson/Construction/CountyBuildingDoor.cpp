// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBuildingDoor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* MakeDoorColor(UObject* Outer, const FName Name, const FLinearColor Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Mat = Base ? UMaterialInstanceDynamic::Create(Base, Outer, Name) : nullptr)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			return Mat;
		}
		return Base;
	}
}

ACountyBuildingDoor::ACountyBuildingDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot"));
	SetRootComponent(Root);

	HingePivot = CreateDefaultSubobject<USceneComponent>(TEXT("HingePivot"));
	HingePivot->SetupAttachment(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	ThresholdMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThresholdMesh"));
	ThresholdMesh->SetupAttachment(Root);
	if (CubeMesh.Succeeded())
	{
		ThresholdMesh->SetStaticMesh(CubeMesh.Object);
	}
	ThresholdMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DoorLeaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorLeaf"));
	DoorLeaf->SetupAttachment(HingePivot);
	if (CubeMesh.Succeeded())
	{
		DoorLeaf->SetStaticMesh(CubeMesh.Object);
	}
	DoorLeaf->SetCollisionProfileName(TEXT("BlockAll"));

	GlassInset = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlassInset"));
	GlassInset->SetupAttachment(HingePivot);
	if (CubeMesh.Succeeded())
	{
		GlassInset->SetStaticMesh(CubeMesh.Object);
	}
	GlassInset->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HandleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandleMesh"));
	HandleMesh->SetupAttachment(HingePivot);
	if (CubeMesh.Succeeded())
	{
		HandleMesh->SetStaticMesh(CubeMesh.Object);
	}
	HandleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ConfigureDoor(112.0f, 224.0f, false, false);
}

void ACountyBuildingDoor::ConfigureDoor(const float WidthCm, const float HeightCm, const bool bCivicStyle, const bool bStartOpen)
{
	const float ClampedW = FMath::Clamp(WidthCm, 80.0f, 210.0f);
	const float ClampedH = FMath::Clamp(HeightCm, 180.0f, 280.0f);

	HingePivot->SetRelativeLocation(FVector(0.0f, -ClampedW * 0.5f, 0.0f));
	ThresholdMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.5f));
	ThresholdMesh->SetRelativeScale3D(FVector(0.24f, (ClampedW + 12.0f) / 100.0f, 0.05f));

	DoorLeaf->SetRelativeLocation(FVector(0.0f, ClampedW * 0.5f, ClampedH * 0.5f));
	DoorLeaf->SetRelativeScale3D(FVector(0.07f, ClampedW / 100.0f, ClampedH / 100.0f));

	GlassInset->SetRelativeLocation(FVector(0.0f, ClampedW * 0.5f, ClampedH * 0.66f));
	GlassInset->SetRelativeScale3D(FVector(0.085f, (ClampedW * 0.62f) / 100.0f, (ClampedH * 0.36f) / 100.0f));

	HandleMesh->SetRelativeLocation(FVector(0.0f, ClampedW * 0.86f, ClampedH * 0.45f));
	HandleMesh->SetRelativeScale3D(FVector(0.14f, 0.09f, 0.04f));

	if (GetWorld())
	{
		const FLinearColor WoodColor = bCivicStyle
			? FLinearColor(0.22f, 0.13f, 0.08f, 1.0f)
			: FLinearColor(0.32f, 0.21f, 0.13f, 1.0f);
		const FLinearColor GlassColor = bCivicStyle
			? FLinearColor(0.55f, 0.78f, 0.90f, 1.0f)
			: FLinearColor(0.28f, 0.38f, 0.44f, 1.0f);
		DoorLeaf->SetMaterial(0, MakeDoorColor(DoorLeaf, TEXT("DoorLeafMat"), WoodColor));
		GlassInset->SetMaterial(0, MakeDoorColor(GlassInset, TEXT("DoorGlassMat"), GlassColor));
		HandleMesh->SetMaterial(0, MakeDoorColor(HandleMesh, TEXT("DoorHandleMat"), FLinearColor(0.84f, 0.68f, 0.24f, 1.0f)));
		ThresholdMesh->SetMaterial(0, MakeDoorColor(ThresholdMesh, TEXT("DoorThresholdMat"), FLinearColor(0.24f, 0.24f, 0.26f, 1.0f)));
	}

	bIsOpen = bStartOpen;
	TargetSwingYaw = bIsOpen ? 92.0f : 0.0f;
	CurrentSwingYaw = TargetSwingYaw;
	HingePivot->SetRelativeRotation(FRotator(0.0f, CurrentSwingYaw, 0.0f));
}

void ACountyBuildingDoor::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!FMath::IsNearlyEqual(CurrentSwingYaw, TargetSwingYaw, 0.25f))
	{
		CurrentSwingYaw = FMath::FInterpTo(CurrentSwingYaw, TargetSwingYaw, DeltaTime, 9.5f);
		HingePivot->SetRelativeRotation(FRotator(0.0f, CurrentSwingYaw, 0.0f));
	}
}

FText ACountyBuildingDoor::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	return FText::FromString(bIsOpen ? TEXT("E  Close Door") : TEXT("E  Open Door"));
}

bool ACountyBuildingDoor::Interact_Implementation(AActor* /*Interactor*/)
{
	bIsOpen = !bIsOpen;
	TargetSwingYaw = bIsOpen ? 92.0f : 0.0f;
	if (!GIsAutomationTesting && GetWorld() && !IsRunningDedicatedServer())
	{
		const TCHAR* Path = bIsOpen
			? TEXT("/Game/County/Audio/SFX/SFX_DoorOpen.SFX_DoorOpen")
			: TEXT("/Game/County/Audio/SFX/SFX_DoorClose.SFX_DoorClose");
		if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, Path))
		{
			UGameplayStatics::PlaySoundAtLocation(GetWorld(), Wave, GetActorLocation(), 0.72f, FMath::FRandRange(0.94f, 1.06f));
		}
	}
	return true;
}
