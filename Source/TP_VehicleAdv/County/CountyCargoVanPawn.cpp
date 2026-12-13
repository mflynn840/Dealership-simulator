// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyCargoVanPawn.h"

#include "Animation/AnimInstance.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> TireMesh(TEXT("/Game/Vehicles/OffroadCar/SM_Offroad_Tire.SM_Offroad_Tire"));
	if (TireMesh.Succeeded())
	{
		const TArray<FName> TireBones = {TEXT("VisWheel_FL"), TEXT("VisWheel_FR"), TEXT("VisWheel_BL"), TEXT("VisWheel_BR")};
		for (int32 Index = 0; Index < TireBones.Num(); ++Index)
		{
			const FName ComponentName(*FString::Printf(TEXT("VanWheelVisual_%d"), Index));
			UStaticMeshComponent* Tire = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
			Tire->SetupAttachment(GetMesh(), TireBones[Index]);
			Tire->SetStaticMesh(TireMesh.Object);
			Tire->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Tire->SetCastShadow(true);
			if (Index == 1 || Index == 3)
			{
				Tire->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
			}
			VanWheelVisuals.Add(Tire);
		}
	}

	BuildVanVisual();

	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		// Quinn's skeletal mesh has a baked -90 degree forward-axis offset. Keep the
		// actor offset that makes the rendered mesh face the van's +X forward axis.
		Seat->DriverSeatRelativeTransform = FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(130.0f, -55.0f, 90.0f));
		Seat->PelvisReferenceVehicleLocal = FVector(130.0f, -55.0f, 110.0f);
		Seat->LeftFootPedalTargetVehicleLocal = FVector(190.0f, -72.0f, 96.0f);
		Seat->RightFootPedalTargetVehicleLocal = FVector(190.0f, -40.0f, 96.0f);
		Seat->LeftKneePoleVehicleLocal = FVector(182.0f, -75.0f, 125.0f);
		Seat->RightKneePoleVehicleLocal = FVector(182.0f, -38.0f, 125.0f);
		Seat->LeftElbowPoleVehicleLocal = FVector(170.0f, -90.0f, 145.0f);
		Seat->RightElbowPoleVehicleLocal = FVector(170.0f, -20.0f, 145.0f);
		Seat->FootWellMinimumVehicleLocal = FVector(95.0f, -125.0f, 72.0f);
		Seat->FootWellMaximumVehicleLocal = FVector(255.0f, 15.0f, 165.0f);
		Seat->DriverLegsMinimumVehicleLocal = FVector(70.0f, -130.0f, 65.0f);
		Seat->DriverLegsMaximumVehicleLocal = FVector(270.0f, 20.0f, 190.0f);
		Seat->CabinMinimumVehicleLocal = FVector(35.0f, -150.0f, 45.0f);
		Seat->CabinMaximumVehicleLocal = FVector(305.0f, 45.0f, 270.0f);
	}

	// Place the wheel in Quinn's measured arm reach and keep it clear of the dash face.
	GetSteeringWheelVisual()->SetRelativeLocation(FVector(150.0f, -55.0f, 159.5f));
	GetSteeringWheelVisual()->SetRelativeScale3D(FVector::OneVector);
	GetFrontSpringArm()->SetRelativeLocation(FVector(130.0f, -55.0f, 194.0f));
	GetBackSpringArm()->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
	GetBackSpringArm()->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
	GetBackSpringArm()->TargetArmLength = 740.0f;
	GetBackSpringArm()->SocketOffset.Z = 70.0f;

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

UStaticMeshComponent* ACountyCargoVanPawn::AddVanBox(
	const FName ComponentName,
	const FVector& Location,
	const FVector& SizeCm,
	UMaterialInterface* Material,
	const FRotator& Rotation)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	Part->SetupAttachment(GetRootComponent());
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(SizeCm / 100.0f);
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanPaint.M_CountyCargoVanPaint"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Trim(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanTrim.M_CountyCargoVanTrim"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glass(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanGlass.M_CountyCargoVanGlass"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Light(TEXT("/Game/County/Vehicles/Materials/M_CountyCargoVanLight.M_CountyCargoVanLight"));
	if (!CubeMesh.Succeeded())
	{
		return;
	}

	const auto Add = [this](const TCHAR* Name, const FVector& Position, const FVector& Size, UMaterialInterface* Material)
	{
		UStaticMeshComponent* Part = AddVanBox(FName(Name), Position, Size, Material);
		Part->SetStaticMesh(CubeMesh.Object);
		return Part;
	};
	UMaterialInterface* BodyMaterial = Paint.Succeeded() ? Paint.Object : nullptr;
	UMaterialInterface* DarkMaterial = Trim.Succeeded() ? Trim.Object : nullptr;
	UMaterialInterface* GlassMaterial = Glass.Succeeded() ? Glass.Object.Get() : DarkMaterial;
	UMaterialInterface* LampMaterial = Light.Succeeded() ? Light.Object.Get() : BodyMaterial;

	// The box is assembled as reusable panels so doors, windows, trim, and cabin fit can be tuned per van.
	Add(TEXT("CargoRoof"), FVector(-70.0f, 0.0f, 278.0f), FVector(400.0f, 220.0f, 24.0f), BodyMaterial);
	Add(TEXT("CargoFloor"), FVector(-70.0f, 0.0f, 88.0f), FVector(400.0f, 220.0f, 22.0f), DarkMaterial);
	Add(TEXT("CargoRear"), FVector(-273.0f, 0.0f, 183.0f), FVector(18.0f, 220.0f, 190.0f), BodyMaterial);
	Add(TEXT("CargoLeftSide"), FVector(-78.0f, -108.0f, 183.0f), FVector(372.0f, 16.0f, 190.0f), BodyMaterial);
	Add(TEXT("CargoRightSide"), FVector(-78.0f, 108.0f, 183.0f), FVector(372.0f, 16.0f, 190.0f), BodyMaterial);
	Add(TEXT("CabinFloor"), FVector(151.0f, 0.0f, 88.0f), FVector(250.0f, 216.0f, 22.0f), DarkMaterial);
	Add(TEXT("CabinRoof"), FVector(153.0f, 0.0f, 278.0f), FVector(258.0f, 220.0f, 24.0f), BodyMaterial);
	Add(TEXT("Hood"), FVector(265.0f, 0.0f, 153.0f), FVector(105.0f, 210.0f, 50.0f), BodyMaterial);
	Add(TEXT("FrontBumper"), FVector(320.0f, 0.0f, 73.0f), FVector(34.0f, 235.0f, 30.0f), DarkMaterial);
	Add(TEXT("FrontGrille"), FVector(322.0f, 0.0f, 122.0f), FVector(8.0f, 75.0f, 48.0f), DarkMaterial);
	Add(TEXT("Windshield"), FVector(222.0f, 0.0f, 220.0f), FVector(8.0f, 190.0f, 85.0f), GlassMaterial);
	Add(TEXT("WindshieldHeader"), FVector(221.0f, 0.0f, 270.0f), FVector(18.0f, 212.0f, 17.0f), BodyMaterial);
	Add(TEXT("CabinFirewall"), FVector(54.0f, 0.0f, 180.0f), FVector(18.0f, 216.0f, 170.0f), DarkMaterial);

	for (const float Side : {-1.0f, 1.0f})
	{
		const float Y = 111.0f * Side;
		const FString Suffix = Side < 0.0f ? TEXT("Driver") : TEXT("Passenger");
		Add(*FString::Printf(TEXT("%sDoorLower"), *Suffix), FVector(153.0f, Y, 132.0f), FVector(188.0f, 16.0f, 90.0f), BodyMaterial);
		Add(*FString::Printf(TEXT("%sDoorWindow"), *Suffix), FVector(153.0f, Y, 216.0f), FVector(128.0f, 5.0f, 67.0f), GlassMaterial);
		Add(*FString::Printf(TEXT("%sWindowFrontPillar"), *Suffix), FVector(221.0f, Y, 216.0f), FVector(18.0f, 18.0f, 118.0f), BodyMaterial);
		Add(*FString::Printf(TEXT("%sWindowRearPillar"), *Suffix), FVector(84.0f, Y, 216.0f), FVector(17.0f, 18.0f, 118.0f), BodyMaterial);
		Add(*FString::Printf(TEXT("%sMirror"), *Suffix), FVector(210.0f, 132.0f * Side, 188.0f), FVector(32.0f, 24.0f, 28.0f), DarkMaterial);
		Add(*FString::Printf(TEXT("%sDoorHandle"), *Suffix), FVector(114.0f, 122.0f * Side, 143.0f), FVector(24.0f, 8.0f, 6.0f), DarkMaterial);
		Add(*FString::Printf(TEXT("%sWheelArchTopFront"), *Suffix), FVector(108.0f, 117.0f * Side, 131.0f), FVector(118.0f, 12.0f, 22.0f), DarkMaterial);
		Add(*FString::Printf(TEXT("%sWheelArchTopRear"), *Suffix), FVector(-125.0f, 117.0f * Side, 131.0f), FVector(118.0f, 12.0f, 22.0f), DarkMaterial);
	}

	Add(TEXT("RearDoorSeam"), FVector(-284.0f, 0.0f, 181.0f), FVector(4.0f, 5.0f, 174.0f), DarkMaterial);
	Add(TEXT("RearStep"), FVector(-290.0f, 0.0f, 73.0f), FVector(42.0f, 150.0f, 14.0f), DarkMaterial);
	Add(TEXT("FrontLampLeft"), FVector(323.0f, -82.0f, 148.0f), FVector(8.0f, 38.0f, 24.0f), LampMaterial);
	Add(TEXT("FrontLampRight"), FVector(323.0f, 82.0f, 148.0f), FVector(8.0f, 38.0f, 24.0f), LampMaterial);
	Add(TEXT("RearLampLeft"), FVector(-286.0f, -94.0f, 165.0f), FVector(10.0f, 24.0f, 68.0f), LampMaterial);
	Add(TEXT("RearLampRight"), FVector(-286.0f, 94.0f, 165.0f), FVector(10.0f, 24.0f, 68.0f), LampMaterial);
	Add(TEXT("CabDashboard"), FVector(220.0f, -44.0f, 160.0f), FVector(48.0f, 198.0f, 48.0f), DarkMaterial);
	Add(TEXT("DriverSeatCushion"), FVector(125.0f, -55.0f, 87.0f), FVector(76.0f, 66.0f, 15.0f), DarkMaterial);
	Add(TEXT("DriverSeatBack"), FVector(91.0f, -55.0f, 135.0f), FVector(18.0f, 66.0f, 86.0f), DarkMaterial);
	Add(TEXT("PassengerSeatCushion"), FVector(125.0f, 55.0f, 87.0f), FVector(76.0f, 66.0f, 15.0f), DarkMaterial);
	Add(TEXT("PassengerSeatBack"), FVector(91.0f, 55.0f, 135.0f), FVector(18.0f, 66.0f, 86.0f), DarkMaterial);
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
