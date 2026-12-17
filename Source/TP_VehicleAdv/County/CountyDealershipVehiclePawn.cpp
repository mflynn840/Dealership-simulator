// Copyright Epic Games, Inc. All Rights Reserved.

#include "County/CountyDealershipVehiclePawn.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* MakeCarPaintMat(UObject* Outer, const FName Name, const FLinearColor Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Dyn = Base ? UMaterialInstanceDynamic::Create(Base, Outer, Name) : nullptr)
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
			return Dyn;
		}
		return Base;
	}
}

ACountyDealershipVehiclePawn::ACountyDealershipVehiclePawn()
{
	// This native dealership variant does not inherit the starter-car Blueprint's
	// component defaults. Chaos still needs the authored skinned chassis for wheel
	// bones and physics even though the model-specific body is rendered as static meshes.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PhysicsChassis(
		TEXT("/Game/Vehicles/OffroadCar/SKM_Offroad.SKM_Offroad"));
	if (PhysicsChassis.Succeeded() && GetMesh())
	{
		GetMesh()->SetSkeletalMesh(PhysicsChassis.Object);
		GetMesh()->SetVisibility(false, false);
		GetMesh()->SetHiddenInGame(true, false);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> VehicleAnimation(
		TEXT("/Game/Vehicles/OffroadCar/Offroad_AnimBP"));
	if (VehicleAnimation.Succeeded() && GetMesh())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(VehicleAnimation.Class);
	}

	ApplyOffroadCockpitProfile();
}

void ACountyDealershipVehiclePawn::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RebuildBodyVisuals();
}

void ACountyDealershipVehiclePawn::ConfigureModelVariant(
	const FString& InModelName,
	const FString& InChassisHint,
	const FLinearColor& InPaintColor,
	const int32 InHorsepower)
{
	ModelName = InModelName;
	ChassisHint = InChassisHint;
	PaintColor = InPaintColor;
	Horsepower = InHorsepower;

	if (UChaosWheeledVehicleMovementComponent* Move = GetChaosVehicleMovement())
	{
		Move->EngineSetup.MaxTorque = FMath::Clamp(static_cast<float>(Horsepower) * 1.45f, 380.0f, 920.0f);
		Move->EngineSetup.MaxRPM = (Horsepower >= 420) ? 7200.0f : 5600.0f;
	}
	RebuildBodyVisuals();
}

UStaticMeshComponent* ACountyDealershipVehiclePawn::AddBodyBox(
	const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, UStaticMesh* OverrideMesh, const FRotator& RelRot)
{
	UStaticMesh* MeshAsset = OverrideMesh ? OverrideMesh : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(GetMesh());
	Part->RegisterComponent();
	if (MeshAsset) Part->SetStaticMesh(MeshAsset);
	Part->SetRelativeLocation(RelLoc);
	Part->SetRelativeRotation(RelRot);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (!OverrideMesh)
	{
		Part->SetMaterial(0, MakeCarPaintMat(Part, TEXT("DealershipCarMat"), Color));
	}
	else if (UMaterialInstanceDynamic* Dyn = Part->CreateDynamicMaterialInstance(0))
	{
		Dyn->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Dyn->SetVectorParameterValue(TEXT("PaintColor"), Color);
	}
	BodyParts.Add(Part);
	return Part;
}

void ACountyDealershipVehiclePawn::RebuildBodyVisuals()
{
	for (UStaticMeshComponent* P : BodyParts)
	{
		if (P) P->DestroyComponent();
	}
	BodyParts.Reset();

	const bool bIsBuggy = (ChassisHint == TEXT("OffroadBuggy"));
	if (GetChassis())
	{
		GetChassis()->SetVisibility(bIsBuggy, false);
		GetChassis()->SetHiddenInGame(!bIsBuggy, false);
	}
	if (bIsBuggy)
	{
		return;
	}

	// Hide raw offroad buggy mesh visually when dressing as Sedan/Pickup/SUV/Sports/Cruiser
	UStaticMesh* SportsMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
	UStaticMesh* VanMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/body.body"));

	if ((ChassisHint == TEXT("SportsCar") || ChassisHint == TEXT("Cruiser")) && SportsMesh)
	{
		AddBodyBox(FVector(0.0f, 0.0f, 18.0f), FVector(1.0f), PaintColor, SportsMesh, FRotator::ZeroRotator);
		if (ChassisHint == TEXT("Cruiser"))
		{
			AddBodyBox(FVector(-12.0f, -24.0f, 148.0f), FVector(0.22f, 0.55f, 0.14f), FLinearColor(0.95f, 0.12f, 0.12f, 1.0f));
			AddBodyBox(FVector(-12.0f,  24.0f, 148.0f), FVector(0.22f, 0.55f, 0.14f), FLinearColor(0.10f, 0.42f, 1.00f, 1.0f));
		}
		else if (Horsepower >= 500)
		{
			AddBodyBox(FVector(-185.0f, 0.0f, 114.0f), FVector(0.32f, 1.68f, 0.08f), FLinearColor(0.10f, 0.10f, 0.12f, 1.0f));
		}
		return;
	}
	if (ChassisHint == TEXT("CargoVan") && VanMesh)
	{
		AddBodyBox(FVector(0.0f, 0.0f, 12.0f), FVector(0.95f), PaintColor, VanMesh, FRotator::ZeroRotator);
		return;
	}

	// Custom sculpted Sedan, Rancher 4x4 Pickup, Overland SUV
	const FLinearColor GlassCol(0.16f, 0.25f, 0.34f, 1.0f);
	const FLinearColor TrimCol(0.10f, 0.11f, 0.13f, 1.0f);
	const FLinearColor HeadlightCol(0.98f, 0.96f, 0.85f, 1.0f);

	// Lower body shell + front/rear bumpers + headlights
	AddBodyBox(FVector(0.0f, 0.0f, 64.0f), FVector(4.35f, 1.88f, 0.68f), PaintColor);
	AddBodyBox(FVector(216.0f, 0.0f, 44.0f), FVector(0.20f, 1.90f, 0.26f), TrimCol);
	AddBodyBox(FVector(-216.0f, 0.0f, 44.0f), FVector(0.20f, 1.90f, 0.26f), TrimCol);
	AddBodyBox(FVector(218.0f, -66.0f, 70.0f), FVector(0.08f, 0.32f, 0.16f), HeadlightCol);
	AddBodyBox(FVector(218.0f,  66.0f, 70.0f), FVector(0.08f, 0.32f, 0.16f), HeadlightCol);

	if (ChassisHint == TEXT("Pickup"))
	{
		// Extended cab + open rear pickup bed + rollbar
		AddBodyBox(FVector(32.0f, 0.0f, 126.0f), FVector(1.58f, 1.66f, 0.64f), PaintColor);
		AddBodyBox(FVector(36.0f, 0.0f, 124.0f), FVector(1.42f, 1.70f, 0.44f), GlassCol);
		AddBodyBox(FVector(-128.0f, -84.0f, 98.0f), FVector(1.65f, 0.14f, 0.42f), PaintColor);
		AddBodyBox(FVector(-128.0f,  84.0f, 98.0f), FVector(1.65f, 0.14f, 0.42f), PaintColor);
		AddBodyBox(FVector(-208.0f, 0.0f, 98.0f), FVector(0.14f, 1.66f, 0.42f), PaintColor);
		AddBodyBox(FVector(-52.0f, -72.0f, 134.0f), FVector(0.12f, 0.12f, 0.62f), TrimCol);
		AddBodyBox(FVector(-52.0f,  72.0f, 134.0f), FVector(0.12f, 0.12f, 0.62f), TrimCol);
	}
	else if (ChassisHint == TEXT("SUV"))
	{
		// Full cabin SUV + roof rack bars
		AddBodyBox(FVector(-24.0f, 0.0f, 128.0f), FVector(2.85f, 1.68f, 0.66f), PaintColor);
		AddBodyBox(FVector(-20.0f, 0.0f, 126.0f), FVector(2.65f, 1.72f, 0.44f), GlassCol);
		AddBodyBox(FVector(-24.0f, -68.0f, 166.0f), FVector(2.40f, 0.08f, 0.08f), TrimCol);
		AddBodyBox(FVector(-24.0f,  68.0f, 166.0f), FVector(2.40f, 0.08f, 0.08f), TrimCol);
	}
	else
	{
		// Sleek Civic Sedan cabin
		AddBodyBox(FVector(-12.0f, 0.0f, 120.0f), FVector(2.05f, 1.62f, 0.56f), PaintColor);
		AddBodyBox(FVector(-10.0f, 0.0f, 118.0f), FVector(1.88f, 1.66f, 0.38f), GlassCol);
	}
}
