// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyCargoVanPawn.h"

#include "Animation/AnimInstance.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "TP_VehicleAdv/TP_VehicleAdv.h"
#include "UObject/ConstructorHelpers.h"

ACountyCargoVanPawn::ACountyCargoVanPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PhysicsChassis(TEXT("/Game/Vehicles/OffroadCar/SKM_Offroad.SKM_Offroad"));
	if (PhysicsChassis.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(PhysicsChassis.Object);
		// Keep the shared Chaos skeleton for suspension and collision, while rendering the County van body below.
		GetMesh()->SetVisibility(false, false);
		GetMesh()->SetHiddenInGame(true, false);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> VehicleAnimation(TEXT("/Game/Vehicles/OffroadCar/Offroad_AnimBP"));
	if (VehicleAnimation.Succeeded())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(VehicleAnimation.Class);
	}

	BuildVanVisual();

	// A subtle, non-shadowing interior fill keeps the driver legible through the
	// existing translucent glass without adding visible props to the model.
	DriverCabinFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DriverCabinFillLight"));
	DriverCabinFillLight->SetupAttachment(GetRootComponent());
	DriverCabinFillLight->SetRelativeLocation(FVector(165.0f, -55.0f, 205.0f));
	DriverCabinFillLight->SetIntensity(7000.0f);
	DriverCabinFillLight->SetAttenuationRadius(500.0f);
	DriverCabinFillLight->SetCastShadows(false);

	ApplyCargoVanCockpitProfile();

	GetChaosVehicleMovement()->EngineSetup.MaxTorque = 430.0f;
	GetChaosVehicleMovement()->EngineSetup.MaxRPM = 4200.0f;
	static ConstructorHelpers::FObjectFinder<UCurveFloat> CargoVanTorqueCurve(
		TEXT("/Game/VehicleTemplate/Blueprints/OffroadCar/FC_OffroadCar_Torque.FC_OffroadCar_Torque"));
	if (CargoVanTorqueCurve.Succeeded())
	{
		GetChaosVehicleMovement()->EngineSetup.TorqueCurve.ExternalCurve = CargoVanTorqueCurve.Object;
	}
	GetChaosVehicleMovement()->ChassisHeight = 170.0f;
	GetChaosVehicleMovement()->CenterOfMassOverride = FVector(-15.0f, 0.0f, 48.0f);
	GetChaosVehicleMovement()->bEnableCenterOfMassOverride = true;
	GetMesh()->SetMassOverrideInKg(NAME_None, 3000.0f, true);
}

void ACountyCargoVanPawn::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCargoVanCockpitProfile();
}

void ACountyCargoVanPawn::ApplyCargoVanCockpitProfile()
{
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		// Quinn's skeletal asset faces along mesh-local +Y; its baked -90 degree mesh
		// offset converts that axis to the actor's +X forward direction.
		Seat->CockpitLayout.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(110.0f, -55.0f, 90.0f));
		Seat->CockpitLayout.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(110.0f, -235.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(110.0f, 235.0f, 0.0f))};
		Seat->CockpitLayout.PelvisContact = FVector(0.0f, 0.0f, 20.0f);
		Seat->CockpitLayout.SteeringWheelTransform = FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(150.0f, -48.0f, 130.0f));
		Seat->CockpitLayout.SteeringWheelOutsideDiameterCm = 26.0f;
		Seat->CockpitLayout.MinimumSteeringReachFraction = 0.62f;
		Seat->CockpitLayout.MaximumSteeringReachFraction = 0.94f;
		Seat->CockpitLayout.LeftPedalContact = FVector(170.0f, -65.0f, 70.0f);
		Seat->CockpitLayout.RightPedalContact = FVector(165.0f, -40.0f, 70.0f);
		Seat->CockpitLayout.LeftKneePole = FVector(150.0f, -58.0f, 103.0f);
		Seat->CockpitLayout.RightKneePole = FVector(140.0f, -48.0f, 103.0f);
		Seat->CockpitLayout.LeftElbowPole = FVector(140.0f, -90.0f, 145.0f);
		Seat->CockpitLayout.RightElbowPole = FVector(140.0f, -20.0f, 145.0f);
		Seat->CockpitLayout.FootwellMinimum = FVector(80.0f, -125.0f, 45.0f);
		Seat->CockpitLayout.FootwellMaximum = FVector(255.0f, 20.0f, 150.0f);
		Seat->CockpitLayout.DriverLegsMinimum = FVector(55.0f, -135.0f, 40.0f);
		Seat->CockpitLayout.DriverLegsMaximum = FVector(285.0f, 30.0f, 205.0f);
		Seat->CockpitLayout.CabinMinimum = FVector(35.0f, -150.0f, 45.0f);
		Seat->CockpitLayout.CabinMaximum = FVector(305.0f, 45.0f, 270.0f);
		// The imported wheel's ring spans local X/Z; local -Y is the face toward the
		// driver after the pivot's yaw conversion. Keep the grips on the rim and offset
		// them 2 cm toward the driver so the palms meet the front face of the wheel.
		Seat->CockpitLayout.LeftHandContact = FVector(10.9f, -2.0f, 6.3f);
		Seat->CockpitLayout.RightHandContact = FVector(-10.9f, -2.0f, 6.3f);
	}
	// The front camera is the driver's eye point. Keeping it at the seat datum puts
	// the wheel ahead of the lens; pitching down brings the wheel and hand contacts
	// into view instead of framing the hood from above.
	GetFrontSpringArm()->SetRelativeLocation(FVector(110.0f, -55.0f, 190.0f));
	GetFrontSpringArm()->SetRelativeRotation(FRotator(-35.0f, 0.0f, 0.0f));
	GetBackSpringArm()->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	GetBackSpringArm()->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
	GetBackSpringArm()->TargetArmLength = 740.0f;
	GetBackSpringArm()->SocketOffset.Z = 70.0f;
	ApplyCockpitLayoutToVehicle();
}

void ACountyCargoVanPawn::ApplyCockpitLayoutToVehicle()
{
	Super::ApplyCockpitLayoutToVehicle();
	if (VanSteeringWheelMesh && GetDriverSeat())
	{
		UStaticMesh* WheelMesh = VanSteeringWheelMesh->GetStaticMesh();
		const float SourceDiameter = WheelMesh ? WheelMesh->GetBoundingBox().GetSize().GetMax() : 0.0f;
		if (SourceDiameter > KINDA_SMALL_NUMBER)
		{
			const float WheelScale = GetDriverSeat()->CockpitLayout.SteeringWheelOutsideDiameterCm / SourceDiameter;
			VanSteeringWheelMesh->SetRelativeScale3D(FVector(WheelScale));
			VanSteeringWheelMesh->SetRelativeLocation(-WheelMesh->GetBoundingBox().GetCenter() * WheelScale);
		}
	}
}

UStaticMeshComponent* ACountyCargoVanPawn::AddVanMeshPart(
	const FName ComponentName,
	UStaticMesh* StaticMesh,
	UMaterialInterface* Material,
	const FTransform& RelativeTransform)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	Part->SetupAttachment(GetRootComponent());
	Part->SetRelativeTransform(RelativeTransform);
	Part->SetStaticMesh(StaticMesh);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(true);
	Part->SetCanEverAffectNavigation(false);
	if (Material)
	{
		Part->SetMaterial(0, Material);
	}
	VanVisualParts.Add(Part);
	return Part;
}

void ACountyCargoVanPawn::BuildVanVisual()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/body.body"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> InteriorMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/interior.interior"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DriverSideGlassMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/glass_side_L.glass_side_L"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PassengerSideGlassMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/glass_side_R.glass_side_R"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindshieldMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/glass_windscreen.glass_windscreen"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DriverMirrorMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/mirror_L.mirror_L"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PassengerMirrorMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/mirror_R.mirror_R"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SteeringWheelMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/steering_wheel_mesh.steering_wheel_mesh"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheelFLMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/wheel_FL_mesh.wheel_FL_mesh"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheelFRMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/wheel_FR_mesh.wheel_FR_mesh"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheelRLMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/wheel_RL_mesh.wheel_RL_mesh"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WheelRRMesh(TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/wheel_RR_mesh.wheel_RR_mesh"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanPaint.M_CountyCargoVanPaint"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Trim(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanTrim.M_CountyCargoVanTrim"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glass(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanGlass.M_CountyCargoVanGlass"));
	if (!BodyMesh.Succeeded() || !InteriorMesh.Succeeded())
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("County cargo van could not load its pinned Tevy body and interior meshes."));
		return;
	}

	const FRotator ImportAxisConversion(0.0f, -90.0f, 0.0f);
	const auto Add = [this, &ImportAxisConversion](const TCHAR* Name, const ConstructorHelpers::FObjectFinder<UStaticMesh>& MeshFinder, UMaterialInterface* Material)
	{
		return MeshFinder.Succeeded()
			? AddVanMeshPart(FName(Name), MeshFinder.Object, Material, FTransform(ImportAxisConversion, FVector::ZeroVector))
			: nullptr;
	};
	UMaterialInterface* BodyMaterial = Paint.Succeeded() ? Paint.Object : nullptr;
	UMaterialInterface* DarkMaterial = Trim.Succeeded() ? Trim.Object : nullptr;
	UMaterialInterface* GlassMaterial = Glass.Succeeded() ? Glass.Object.Get() : DarkMaterial;
	Add(TEXT("VanBody"), BodyMesh, BodyMaterial);
	Add(TEXT("VanInterior"), InteriorMesh, DarkMaterial);
	Add(TEXT("VanDriverSideGlass"), DriverSideGlassMesh, GlassMaterial);
	Add(TEXT("VanPassengerSideGlass"), PassengerSideGlassMesh, GlassMaterial);
	Add(TEXT("VanWindshield"), WindshieldMesh, GlassMaterial);
	Add(TEXT("VanDriverMirror"), DriverMirrorMesh, DarkMaterial);
	Add(TEXT("VanPassengerMirror"), PassengerMirrorMesh, DarkMaterial);

	if (GetSteeringWheelVisual())
	{
		GetSteeringWheelVisual()->SetVisibility(false, true);
		GetSteeringWheelVisual()->SetHiddenInGame(true, true);
	}
	if (SteeringWheelMesh.Succeeded())
	{
		VanSteeringWheelPivot = CreateDefaultSubobject<USceneComponent>(TEXT("VanSteeringWheelPivot"));
		VanSteeringWheelPivot->SetupAttachment(GetMesh());
		// Keep the scaled wheel forward of the driver so the shared reach constraint
		// yields relaxed elbow bend rather than folded arms around the rim.
		VanSteeringWheelPivot->SetRelativeTransform(FTransform(ImportAxisConversion, FVector(150.0f, -48.0f, 130.0f)));

		VanSteeringWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VanSteeringWheelMesh"));
		VanSteeringWheelMesh->SetupAttachment(VanSteeringWheelPivot);
		VanSteeringWheelMesh->SetStaticMesh(SteeringWheelMesh.Object);
		const FVector SourceWheelSize = SteeringWheelMesh.Object->GetBoundingBox().GetSize();
		const float SourceWheelOutsideDiameter = SourceWheelSize.GetMax();
		const float ProfileDiameterCm = GetDriverSeat()
			? GetDriverSeat()->CockpitLayout.SteeringWheelOutsideDiameterCm
			: SteeringWheelOutsideDiameterCm;
		const float WheelScale = SourceWheelOutsideDiameter > KINDA_SMALL_NUMBER
			? ProfileDiameterCm / SourceWheelOutsideDiameter
			: 1.0f;
		VanSteeringWheelMesh->SetRelativeScale3D(FVector(WheelScale));
		VanSteeringWheelMesh->SetRelativeLocation(-SteeringWheelMesh.Object->GetBoundingBox().GetCenter() * WheelScale);
		VanSteeringWheelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		VanSteeringWheelMesh->SetCastShadow(true);
		if (DarkMaterial)
		{
			VanSteeringWheelMesh->SetMaterial(0, DarkMaterial);
		}
	}

	const auto AddWheel = [this, DarkMaterial, &ImportAxisConversion](
		const FName ComponentName, const FName WheelBone, const ConstructorHelpers::FObjectFinder<UStaticMesh>& MeshFinder)
	{
		if (!MeshFinder.Succeeded())
		{
			return;
		}
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
		Wheel->SetupAttachment(GetMesh(), WheelBone);
		Wheel->SetStaticMesh(MeshFinder.Object);
		Wheel->SetRelativeRotation(ImportAxisConversion);
		const FVector Center = MeshFinder.Object->GetBoundingBox().GetCenter();
		Wheel->SetRelativeLocation(-ImportAxisConversion.RotateVector(Center));
		Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheel->SetCastShadow(true);
		if (DarkMaterial)
		{
			Wheel->SetMaterial(0, DarkMaterial);
		}
		VanWheelVisuals.Add(Wheel);
	};
	AddWheel(TEXT("VanWheelVisual_FL"), TEXT("VisWheel_FL"), WheelFLMesh);
	AddWheel(TEXT("VanWheelVisual_FR"), TEXT("VisWheel_FR"), WheelFRMesh);
	AddWheel(TEXT("VanWheelVisual_RL"), TEXT("VisWheel_BL"), WheelRLMesh);
	AddWheel(TEXT("VanWheelVisual_RR"), TEXT("VisWheel_BR"), WheelRRMesh);
}

void ACountyCargoVanPawn::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The wheel visuals are attached to the shared Chaos skeleton; keep them visible when the physics mesh is hidden.
	for (UStaticMeshComponent* Tire : VanWheelVisuals)
	{
		if (IsValid(Tire))
		{
			Tire->SetVisibility(true, false);
		}
	}
}
