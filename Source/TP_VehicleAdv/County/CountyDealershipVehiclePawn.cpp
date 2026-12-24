// Copyright Epic Games, Inc. All Rights Reserved.

#include "County/CountyDealershipVehiclePawn.h"

#include "CountyGameplayContracts/DealershipVehicleAssets.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ChaosVehicleWheel.h"
#include "Animation/AnimInstance.h"
#include "Components/ActorComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PhysicsEngine/PhysicsAsset.h"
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
	PrimaryActorTick.bCanEverTick = true;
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

void ACountyDealershipVehiclePawn::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdatePoseableWheelVisuals();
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
	bLicensedSkeletalVehicleBody = ApplyLicensedSkeletalVehicleBody();

	if (UChaosWheeledVehicleMovementComponent* Move = GetChaosVehicleMovement())
	{
		Move->EngineSetup.MaxTorque = FMath::Clamp(static_cast<float>(Horsepower) * 1.45f, 380.0f, 920.0f);
		Move->EngineSetup.MaxRPM = (Horsepower >= 420) ? 7200.0f : 5600.0f;
	}
	RebuildBodyVisuals();
}

bool ACountyDealershipVehiclePawn::ApplyLicensedSkeletalVehicleBody()
{
	const FCountyDealershipVehicleAssetDefinition* Definition = FindCountyDealershipVehicleAssetDefinition(FName(*ChassisHint));
	if (!Definition || !GetMesh())
	{
		return false;
	}

	USkeletalMesh* BodyMesh = Cast<USkeletalMesh>(Definition->SkeletalMesh.TryLoad());
	UPhysicsAsset* PhysicsAsset = Cast<UPhysicsAsset>(Definition->PhysicsAsset.TryLoad());
	UClass* AnimationClass = Definition->bUsePoseableSkeletalVisual
		? nullptr
		: LoadClass<UAnimInstance>(nullptr, *Definition->AnimationClass.ToString());
	UChaosWheeledVehicleMovementComponent* Movement = GetChaosVehicleMovement();
	TArray<UClass*> WheelClasses;
	WheelClasses.Reserve(Definition->Wheels.Num());
	for (const FCountyDealershipWheelAssetDefinition& Wheel : Definition->Wheels)
	{
		UClass* WheelClass = LoadClass<UChaosVehicleWheel>(nullptr, *Wheel.WheelClass.ToString());
		if (!WheelClass)
		{
			WheelClasses.Reset();
			break;
		}
		WheelClasses.Add(WheelClass);
	}
	bool bStaticVisualsReady = true;
	if (!Definition->bRenderSkeletalMesh)
	{
		bStaticVisualsReady = Cast<UStaticMesh>(Definition->StaticBodyMesh.TryLoad()) != nullptr;
		for (const FCountyDealershipWheelAssetDefinition& Wheel : Definition->Wheels)
		{
			bStaticVisualsReady &= Wheel.VisualMesh.IsValid() && Cast<UStaticMesh>(Wheel.VisualMesh.TryLoad()) != nullptr;
		}
	}
	if (!BodyMesh || !PhysicsAsset || (!Definition->bUsePoseableSkeletalVisual && !AnimationClass) || !Movement ||
		WheelClasses.Num() != Definition->Wheels.Num() || !bStaticVisualsReady)
	{
		UE_LOG(LogTemp, Warning, TEXT("Dealership body '%s' could not load its complete licensed vehicle setup; using the County fallback."), *ModelName);
		return false;
	}

	// Chaos, input, cameras, seats and authority remain owned by the County pawn.
	// Licensed source assets supply only the body, wheel collision setup and animation.
	GetMesh()->SetSkeletalMesh(BodyMesh);
	GetMesh()->SetPhysicsAsset(PhysicsAsset, true);
	if (Definition->bUsePoseableSkeletalVisual)
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		GetMesh()->SetAnimation(nullptr);
		GetMesh()->SetAnimInstanceClass(nullptr);
	}
	else
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(AnimationClass);
	}
	const bool bRenderPhysicsMesh = Definition->bRenderSkeletalMesh && !Definition->bUsePoseableSkeletalVisual;
	GetMesh()->SetVisibility(bRenderPhysicsMesh, false);
	GetMesh()->SetHiddenInGame(!bRenderPhysicsMesh, false);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(FName("Vehicle"));

	Movement->WheelSetups.SetNum(Definition->Wheels.Num());
	for (int32 Index = 0; Index < Definition->Wheels.Num(); ++Index)
	{
		Movement->WheelSetups[Index].WheelClass = WheelClasses[Index];
		Movement->WheelSetups[Index].BoneName = Definition->Wheels[Index].PhysicsBone;
		Movement->WheelSetups[Index].AdditionalOffset = FVector::ZeroVector;
	}
	Movement->bLegacyWheelFrictionPosition = Definition->bLegacyWheelFrictionPosition;
	switch (Definition->Differential)
	{
	case ECountyVehicleDifferential::FrontWheelDrive:
		Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::FrontWheelDrive;
		break;
	case ECountyVehicleDifferential::AllWheelDrive:
		Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::AllWheelDrive;
		break;
	default:
		Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;
		break;
	}
	Movement->DifferentialSetup.FrontRearSplit = 0.5f;
	Movement->Mass = Definition->MassKg;

	if (UStaticMeshComponent* LegacyChassis = GetChassis())
	{
		LegacyChassis->SetVisibility(false, false);
		LegacyChassis->SetHiddenInGame(true, false);
	}
	TArray<UStaticMeshComponent*> StaticMeshes;
	GetComponents<UStaticMeshComponent>(StaticMeshes);
	for (UStaticMeshComponent* Component : StaticMeshes)
	{
		if (Component && Component != GetChassis() && Component->GetName().Contains(TEXT("Tire")))
		{
			Component->SetVisibility(false, false);
			Component->SetHiddenInGame(true, false);
		}
	}

	Movement->RecreatePhysicsState();
	return true;
}

UStaticMeshComponent* ACountyDealershipVehiclePawn::AddLicensedVehicleVisualMesh(UStaticMesh* MeshAsset, const FName AttachBone)
{
	if (!MeshAsset || !GetMesh())
	{
		return nullptr;
	}
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
	Component->SetupAttachment(GetMesh(), AttachBone);
	Component->RegisterComponent();
	Component->SetStaticMesh(MeshAsset);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetVisibility(true, false);
	Component->SetHiddenInGame(false, false);
	BodyParts.Add(Component);
	return Component;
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
	if (PoseableVehicleVisual)
	{
		PoseableVehicleVisual->DestroyComponent();
		PoseableVehicleVisual = nullptr;
	}
	PoseableWheelReferenceTransforms.Reset();
	for (UStaticMeshComponent* P : BodyParts)
	{
		if (P) P->DestroyComponent();
	}
	BodyParts.Reset();
	if (bLicensedSkeletalVehicleBody)
	{
		if (GetChassis())
		{
			GetChassis()->SetVisibility(false, false);
			GetChassis()->SetHiddenInGame(true, false);
		}
		const FCountyDealershipVehicleAssetDefinition* Definition = FindCountyDealershipVehicleAssetDefinition(FName(*ChassisHint));
		if (Definition && Definition->bUsePoseableSkeletalVisual)
		{
			// The simulation mesh owns the physics asset. A separate poseable mesh
			// renders the incompatible UE 4 source skeleton, with wheel bones driven
			// from the same Chaos wheel instances used by the vehicle.
			GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			GetMesh()->SetVisibility(false, false);
			GetMesh()->SetHiddenInGame(true, false);

			PoseableVehicleVisual = NewObject<UPoseableMeshComponent>(this, NAME_None, RF_Transient);
			if (PoseableVehicleVisual)
			{
				PoseableVehicleVisual->SetupAttachment(GetMesh());
				PoseableVehicleVisual->SetSkinnedAssetAndUpdate(GetMesh()->GetSkeletalMeshAsset());
				PoseableVehicleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				PoseableVehicleVisual->SetCastShadow(true);
				PoseableVehicleVisual->RegisterComponent();
				PoseableVehicleVisual->SetVisibility(true, false);
				PoseableVehicleVisual->SetHiddenInGame(false, false);
				for (const FCountyDealershipWheelAssetDefinition& Wheel : Definition->Wheels)
				{
					const FName VisualBone = Wheel.VisualBone.IsNone() ? Wheel.PhysicsBone : Wheel.VisualBone;
					if (PoseableVehicleVisual->GetBoneIndex(VisualBone) != INDEX_NONE)
					{
						PoseableWheelReferenceTransforms.Add(
							VisualBone,
							PoseableVehicleVisual->GetBoneTransformByName(VisualBone, EBoneSpaces::ComponentSpace));
					}
				}
			}
		}
		else if (Definition && !Definition->bRenderSkeletalMesh)
		{
			// The skeletal chassis stays hidden but still drives Chaos and advances the
			// City Sample wheel bones that the static body and tire meshes follow.
			GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			GetMesh()->SetVisibility(false, false);
			GetMesh()->SetHiddenInGame(true, false);
			AddLicensedVehicleVisualMesh(Cast<UStaticMesh>(Definition->StaticBodyMesh.TryLoad()));
			for (const FCountyDealershipWheelAssetDefinition& Wheel : Definition->Wheels)
			{
				AddLicensedVehicleVisualMesh(Cast<UStaticMesh>(Wheel.VisualMesh.TryLoad()), Wheel.VisualBone);
			}
		}
		else
		{
			GetMesh()->SetVisibility(true, false);
			GetMesh()->SetHiddenInGame(false, false);
		}
		return;
	}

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
	if (ChassisHint == TEXT("Taxi") || ModelName.Contains(TEXT("Taxi")))
	{
		if (UStaticMesh* TaxiMesh = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Opening/Vehicles/SM_CountyTaxi.SM_CountyTaxi")))
		{
			// Render the Blender-authored 4-door yellow taxi with all 12 PBR materials intact.
			UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
			Body->SetupAttachment(GetMesh());
			Body->RegisterComponent();
			Body->SetStaticMesh(TaxiMesh);
			Body->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
			Body->SetRelativeRotation(FRotator::ZeroRotator);
			Body->SetRelativeScale3D(FVector(1.0f));
			Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Body->SetVisibility(true, false);
			Body->SetHiddenInGame(false, false);
			BodyParts.Add(Body);
			return;
		}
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

void ACountyDealershipVehiclePawn::UpdatePoseableWheelVisuals()
{
	if (!PoseableVehicleVisual || PoseableWheelReferenceTransforms.IsEmpty())
	{
		return;
	}

	const FCountyDealershipVehicleAssetDefinition* Definition = FindCountyDealershipVehicleAssetDefinition(FName(*ChassisHint));
	UChaosWheeledVehicleMovementComponent* Movement = GetChaosVehicleMovement();
	if (!Definition || !Movement)
	{
		return;
	}

	const int32 WheelCount = FMath::Min(Definition->Wheels.Num(), Movement->Wheels.Num());
	for (int32 Index = 0; Index < WheelCount; ++Index)
	{
		const FCountyDealershipWheelAssetDefinition& WheelSetup = Definition->Wheels[Index];
		const FName VisualBone = WheelSetup.VisualBone.IsNone() ? WheelSetup.PhysicsBone : WheelSetup.VisualBone;
		const FTransform* ReferenceTransform = PoseableWheelReferenceTransforms.Find(VisualBone);
		const UChaosVehicleWheel* Wheel = Movement->Wheels[Index];
		if (!ReferenceTransform || !Wheel)
		{
			continue;
		}

		FTransform WheelTransform = *ReferenceTransform;
		const FQuat WheelRotation(FRotator(Wheel->GetRotationAngle(), Wheel->GetSteerAngle(), 0.0f));
		WheelTransform.SetRotation(WheelRotation * WheelTransform.GetRotation());
		WheelTransform.AddToTranslation(-Wheel->GetSuspensionAxis() * Wheel->GetSuspensionOffset());
		PoseableVehicleVisual->SetBoneTransformByName(VisualBone, WheelTransform, EBoneSpaces::ComponentSpace);
	}
}
