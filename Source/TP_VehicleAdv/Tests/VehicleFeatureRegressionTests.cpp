#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvPlayerController.h"
#include "TP_VehicleAdvUI.h"
#include "TP_VehicleAdvGameMode.h"
#include "County/CountyCargoVanPawn.h"
#include "County/CountyDealershipVehiclePawn.h"
#include "County/CountyStarterCarPawn.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ChaosVehicleWheel.h"
#include "TransmissionSystem.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "GameFramework/GameUserSettings.h"
#include "InputAction.h"
#include "CountySimUI/GraphicsSettingsWidget.h"
#include "Construction/CountyBusinessActors.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "CountyGameplayContracts/DealershipVehicleAssets.h"

namespace
{
	FVector GetBonePositionInVehicleSpace(UPoseableMeshComponent* PoseMesh, const USkeletalMeshComponent* VehicleMesh, const FName BoneName)
	{
		return VehicleMesh->GetComponentTransform().InverseTransformPosition(
			PoseMesh->GetComponentTransform().TransformPosition(
				PoseMesh->GetBoneTransformByName(BoneName, EBoneSpaces::ComponentSpace).GetLocation()));
	}

	float GetHandContactErrorCm(UPoseableMeshComponent* PoseMesh, const USceneComponent* SteeringWheel,
		const FName HandBoneName, const FVector& WheelLocalContact)
	{
		if (!PoseMesh || !SteeringWheel || !PoseMesh->DoesSocketExist(HandBoneName))
		{
			return TNumericLimits<float>::Max();
		}
		const FVector HandWorld = PoseMesh->GetComponentTransform().TransformPosition(
			PoseMesh->GetBoneTransformByName(HandBoneName, EBoneSpaces::ComponentSpace).GetLocation());
		return FVector::Distance(HandWorld, SteeringWheel->GetComponentTransform().TransformPosition(WheelLocalContact));
	}

	float GetJointAngleDegrees(const FVector& Root, const FVector& Joint, const FVector& End)
	{
		const FVector UpperSegment = (Root - Joint).GetSafeNormal();
		const FVector LowerSegment = (End - Joint).GetSafeNormal();
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
			FVector::DotProduct(UpperSegment, LowerSegment), -1.0f, 1.0f)));
	}

	bool IsInsideVehicleBounds(const FVector& Position, const FVector& Minimum, const FVector& Maximum)
	{
		return Position.X >= Minimum.X && Position.X <= Maximum.X &&
			Position.Y >= Minimum.Y && Position.Y <= Maximum.Y &&
			Position.Z >= Minimum.Z && Position.Z <= Maximum.Z;
	}

	FVector GetPelvisAnchorInCockpit(const FCountyVehicleCockpitLayout& Layout, const FVector SeatAdjustment = FVector::ZeroVector)
	{
		return Layout.DriverSeatTransform.TransformPosition(Layout.PelvisContact + SeatAdjustment);
	}

	AActor* SpawnPawnBlockingBox(UWorld* World, const FVector& Location, const FVector& HalfExtent)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.ObjectFlags |= RF_Transient;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* Blocker = World ? World->SpawnActor<AActor>(AActor::StaticClass(), Location, FRotator::ZeroRotator, SpawnParameters) : nullptr;
		if (!Blocker)
		{
			return nullptr;
		}

		UBoxComponent* Box = NewObject<UBoxComponent>(Blocker, TEXT("ExitPathBlocker"));
		Blocker->SetRootComponent(Box);
		Blocker->AddInstanceComponent(Box);
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionObjectType(ECC_WorldStatic);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Box->RegisterComponent();
	Box->SetWorldLocation(Location);
	Box->UpdateBounds();
	Box->UpdateOverlaps();
	Blocker->SetActorLocation(Location);
	Blocker->SetActorEnableCollision(true);
		return Blocker;
	}

	FVector GetAuthoredExitProbe(const ATP_VehicleAdvPawn* Vehicle, const ACharacter* Character,
		const UVehicleSeatComponent* Seat, const int32 ExitIndex)
	{
		const USceneComponent* CockpitFrame = Vehicle->GetMesh();
		if (!CockpitFrame || !Seat->CockpitLayout.DriverExitTransforms.IsValidIndex(ExitIndex))
		{
			return FVector::ZeroVector;
		}
		FVector ExitLocation = CockpitFrame->GetComponentTransform().TransformPosition(
			Seat->CockpitLayout.DriverExitTransforms[ExitIndex].GetLocation());
		ExitLocation.Z = Vehicle->GetActorLocation().Z + Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		return ExitLocation;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyVehicleControlsTest,
	"EnterpriseCounty.Vehicle.ControlsAndCameraToggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyVehicleControlsTest::RunTest(const FString& Parameters)
{
	const FProperty* ControllerVehicleReference = FindFProperty<FProperty>(ATP_VehicleAdvPlayerController::StaticClass(),
		FName(TEXT("VehiclePawn")));
	TestNotNull(TEXT("The controller's active vehicle reference is tracked by Unreal's garbage collector"),
		ControllerVehicleReference);
	TestTrue(TEXT("The active vehicle reference is transient runtime state"),
		ControllerVehicleReference && ControllerVehicleReference->HasAnyPropertyFlags(CPF_Transient));

	const ATP_VehicleAdvPlayerController* ControllerDefaults = GetDefault<ATP_VehicleAdvPlayerController>();
	TestNotNull(TEXT("The shared vehicle keyboard/gamepad mapping context is configured"),
		ControllerDefaults->GetVehicleDefaultMappingContext());
	TestNotNull(TEXT("The shared vehicle mouse-look mapping context is configured"),
		ControllerDefaults->GetVehicleMouseLookMappingContext());

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	UInputAction* BrakeAction = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/VehicleTemplate/Input/Actions/IA_Brake.IA_Brake"));
	TestNotNull(TEXT("The vehicle brake action is available"), BrakeAction);
	TestTrue(TEXT("Held S is not limited by press/release-only action triggers"), BrakeAction && BrakeAction->Triggers.IsEmpty());

	UClass* VehicleClass = LoadClass<ATP_VehicleAdvPawn>(nullptr,
		TEXT("/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C"));
	if (!TestNotNull(TEXT("The project-owned county vehicle Blueprint is available"), VehicleClass))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATP_VehicleAdvPawn* Vehicle = World->SpawnActor<ATP_VehicleAdvPawn>(
		VehicleClass,
		FVector(0.0f, 0.0f, 50000.0f),
		FRotator::ZeroRotator,
		SpawnParameters);
	if (!TestNotNull(TEXT("The project-owned vehicle Blueprint spawns"), Vehicle))
	{
		return false;
	}
	Vehicle->DispatchBeginPlay();
	TestNotNull(TEXT("The vehicle base configures the steering action"), Vehicle->GetSteeringAction());
	TestNotNull(TEXT("The vehicle base configures the throttle action"), Vehicle->GetThrottleAction());
	TestNotNull(TEXT("The vehicle base configures the brake/reverse action"), Vehicle->GetBrakeAction());
	TestNotNull(TEXT("The vehicle base configures the camera-look action"), Vehicle->GetLookAroundAction());

	UChaosWheeledVehicleMovementComponent* Movement = Vehicle->GetChaosVehicleMovement();
	if (!TestNotNull(TEXT("The vehicle has a Chaos wheeled movement component"), Movement))
	{
		Vehicle->Destroy();
		return false;
	}

	Vehicle->DoSteering(0.4f);
	TestTrue(TEXT("Steering input reaches Chaos movement"), FMath::IsNearlyEqual(Movement->GetSteeringInput(), 0.4f));
	TestTrue(TEXT("A spawned vehicle starts secured in park"), Movement->IsParked());
	TestTrue(TEXT("The transmission uses automatic forward gears"), Movement->GetUseAutoGears());
	TestTrue(TEXT("Chaos automatic reverse is enabled"), Movement->bReverseAsBrake && Movement->bThrottleAsBrake && Movement->TransmissionSetup.bUseAutoReverse);
	TestEqual(TEXT("Every car receives the six-speed automatic profile"), Movement->TransmissionSetup.ForwardGearRatios.Num(), 6);
	TestTrue(TEXT("The automatic upshift threshold is below engine redline"),
		Movement->TransmissionSetup.ChangeUpRPM < Movement->EngineSetup.MaxRPM);
	TestTrue(TEXT("The automatic gearbox has separated upshift and downshift thresholds"),
		Movement->TransmissionSetup.ChangeDownRPM < Movement->TransmissionSetup.ChangeUpRPM);
	TestTrue(TEXT("The automatic upshift threshold is reachable below the buggy's tested RPM ceiling"),
		Movement->TransmissionSetup.ChangeUpRPM <= 0.75f * Movement->EngineSetup.MaxRPM);
	TestTrue(TEXT("The configured target top speed is 150 mph"), FMath::IsNearlyEqual(Vehicle->GetTargetTopSpeedMPH(), 150.0f));
	TestTrue(TEXT("The buggy uses its model-specific 670 Nm powertrain profile"),
		FMath::IsNearlyEqual(Vehicle->GetChaosVehicleMovement()->EngineSetup.MaxTorque, 670.0f));
	TestTrue(TEXT("The shared driver animation uses the measured bent-arm sample"),
		Vehicle->GetDriverSeat() && FMath::IsNearlyEqual(Vehicle->GetDriverSeat()->SeatedDriverPoseTimeSeconds, 0.5f));
	const FProperty* TargetTopSpeedProperty = FindFProperty<FProperty>(FVehicleAutomaticTransmissionProfile::StaticStruct(),
		GET_MEMBER_NAME_CHECKED(FVehicleAutomaticTransmissionProfile, TargetTopSpeedMPH));
	TestTrue(TEXT("The vehicle target-speed editor range permits the 150 mph design target"),
		TargetTopSpeedProperty && FCString::Atof(*TargetTopSpeedProperty->GetMetaData(TEXT("ClampMax"))) >= 150.0f);
	TestTrue(TEXT("The automatic upshift uses engine output before the effective redline"),
		Movement->TransmissionSetup.ChangeUpRPM < Movement->EngineSetup.MaxRPM);
	const UTP_VehicleAdvUI* VehicleHUDDefaults = GetDefault<UTP_VehicleAdvUI>();
	TestTrue(TEXT("The vehicle HUD conversion matches the County Blueprint's MPH label"),
		VehicleHUDDefaults && VehicleHUDDefaults->IsSpeedDisplayMPH());
	TestTrue(TEXT("The vehicle HUD converts 1000 cm/s to 22.3694 mph"),
		VehicleHUDDefaults && FMath::IsNearlyEqual(VehicleHUDDefaults->ConvertSpeedToDisplayUnits(1000.0f), 22.3694f, 0.001f));
	float LargestConfiguredWheelRadiusCm = 0.0f;
	const FVector VehicleMeshScale = Vehicle->GetMesh()->GetComponentScale().GetAbs();
	const float VehicleWheelRadiusScale = FMath::Max3(VehicleMeshScale.X, VehicleMeshScale.Y, VehicleMeshScale.Z);
	for (const FChaosWheelSetup& WheelSetup : Movement->WheelSetups)
	{
		if (WheelSetup.WheelClass)
		{
			LargestConfiguredWheelRadiusCm = FMath::Max(LargestConfiguredWheelRadiusCm,
				WheelSetup.WheelClass->GetDefaultObject<UChaosVehicleWheel>()->WheelRadius * VehicleWheelRadiusScale);
		}
	}
	if (LargestConfiguredWheelRadiusCm > 0.0f)
	{
		const float TopWheelRPM = Movement->EngineSetup.MaxRPM /
			(Movement->TransmissionSetup.ForwardGearRatios.Last() * Movement->TransmissionSetup.FinalRatio);
		const float TheoreticalTopSpeedMPH = TopWheelRPM / 60.0f * 2.0f * PI * LargestConfiguredWheelRadiusCm / 44.704f;
		TestTrue(FString::Printf(TEXT("Top gear is calibrated to the 150 mph redline target (%.1f mph)"), TheoreticalTopSpeedMPH),
			FMath::IsNearlyEqual(TheoreticalTopSpeedMPH, Vehicle->GetTargetTopSpeedMPH(), 0.5f));
		TestTrue(TEXT("The shared automatic reverse gear is present and geared for low-speed control"),
			Movement->TransmissionSetup.ReverseGearRatios.Num() == 1 &&
			Movement->TransmissionSetup.ReverseGearRatios[0] >= 8.0f);
		if (Movement->TransmissionSetup.ReverseGearRatios.Num() == 1)
		{
			const float ReverseWheelRPM = Movement->EngineSetup.MaxRPM /
				(Movement->TransmissionSetup.ReverseGearRatios[0] * Movement->TransmissionSetup.FinalRatio);
			const float TheoreticalReverseSpeedMPH = ReverseWheelRPM / 60.0f * 2.0f * PI * LargestConfiguredWheelRadiusCm / 44.704f;
			TestTrue(FString::Printf(TEXT("The buggy's redline-limited reverse speed is at most 20 mph (%.1f mph)"), TheoreticalReverseSpeedMPH),
				TheoreticalReverseSpeedMPH <= 20.0f);
		}
	}
	Chaos::FSimpleTransmissionConfig PhysicsTransmissionConfig = Movement->TransmissionSetup.GetPhysicsTransmissionConfig();
	Chaos::FSimpleTransmissionSim TransmissionSimulation(&PhysicsTransmissionConfig);
	TransmissionSimulation.SetGear(1, true);
	TransmissionSimulation.SetEngineRPM(Movement->TransmissionSetup.ChangeUpRPM + 1.0f);
	TransmissionSimulation.Simulate(0.016f);
	TestEqual(TEXT("Sustained throttle RPM requests an automatic 1-to-2 upshift"), TransmissionSimulation.GetTargetGear(), 2);
	TestEqual(TEXT("The gearbox observes its configured torque-interruption shift time"), TransmissionSimulation.GetCurrentGear(), 0);
	TransmissionSimulation.Simulate(Movement->TransmissionSetup.GearChangeTime + 0.01f);
	TestEqual(TEXT("The upshift completes into second gear"), TransmissionSimulation.GetCurrentGear(), 2);
	for (int32 ExpectedGear = 3; ExpectedGear <= Movement->TransmissionSetup.ForwardGearRatios.Num(); ++ExpectedGear)
	{
		TransmissionSimulation.SetEngineRPM(Movement->TransmissionSetup.ChangeUpRPM + 1.0f);
		TransmissionSimulation.Simulate(0.016f);
		TestEqual(FString::Printf(TEXT("Sustained automatic throttle requests an upshift into gear %d"), ExpectedGear),
			TransmissionSimulation.GetTargetGear(), ExpectedGear);
		TransmissionSimulation.Simulate(Movement->TransmissionSetup.GearChangeTime + 0.01f);
		TestEqual(FString::Printf(TEXT("The automatic shift completes into gear %d"), ExpectedGear),
			TransmissionSimulation.GetCurrentGear(), ExpectedGear);
	}
	TransmissionSimulation.SetEngineRPM(Movement->TransmissionSetup.ChangeDownRPM - 1.0f);
	TransmissionSimulation.Simulate(0.016f);
	TestEqual(TEXT("Low engine RPM requests an automatic downshift from top gear"), TransmissionSimulation.GetTargetGear(),
		Movement->TransmissionSetup.ForwardGearRatios.Num() - 1);
	TestEqual(TEXT("The downshift observes the same torque-interruption interval"), TransmissionSimulation.GetCurrentGear(), 0);
	TransmissionSimulation.Simulate(Movement->TransmissionSetup.GearChangeTime + 0.01f);
	TestEqual(TEXT("The automatic downshift completes from top gear"), TransmissionSimulation.GetCurrentGear(),
		Movement->TransmissionSetup.ForwardGearRatios.Num() - 1);
	Vehicle->DoThrottle(0.7f);
	TestTrue(TEXT("Throttle input reaches Chaos movement"), FMath::IsNearlyEqual(Movement->GetThrottleInput(), 0.7f));
	TestFalse(TEXT("W releases the parking lock"), Movement->IsParked());
	TestTrue(TEXT("Throttle releases the service brake"), FMath::IsNearlyZero(Movement->GetBrakeInput()));
	Vehicle->DoBrake(0.35f);
	TestTrue(TEXT("S reaches Chaos as a service-brake input"), FMath::IsNearlyEqual(Movement->GetBrakeInput(), 0.35f));
	TestTrue(TEXT("S never overlaps forward throttle"), FMath::IsNearlyZero(Movement->GetThrottleInput()));
	Vehicle->DoBrakeStop();
	TestTrue(TEXT("Releasing S clears the service brake"), FMath::IsNearlyZero(Movement->GetBrakeInput()));
	Vehicle->DoThrottle(0.7f);
	TestTrue(TEXT("W resumes forward throttle after S is released"), FMath::IsNearlyEqual(Movement->GetThrottleInput(), 0.7f));
	TestTrue(TEXT("The car has a modeled steering wheel"), Vehicle->GetSteeringWheelVisual() != nullptr);
	TestTrue(TEXT("The buggy cockpit camera sits behind and above the steering wheel with downward framing"),
		Vehicle->GetFrontSpringArm()->GetRelativeLocation().X < Vehicle->GetSteeringWheelVisual()->GetRelativeLocation().X &&
		Vehicle->GetFrontSpringArm()->GetRelativeLocation().Z > Vehicle->GetSteeringWheelVisual()->GetRelativeLocation().Z + 20.0f &&
		Vehicle->GetFrontSpringArm()->GetRelativeRotation().Pitch <= -15.0f);
	TestTrue(TEXT("The steering wheel has a smooth segmented rim, spokes, and hub"),
		Vehicle->GetSteeringWheelVisual() && Vehicle->GetSteeringWheelVisual()->GetInstanceCount() >= 28);
	if (Vehicle->GetSteeringWheelVisual())
	{
		constexpr int32 RimSegmentCount = 24;
		const FBox CylinderBounds = Vehicle->GetSteeringWheelVisual()->GetStaticMesh()->GetBoundingBox();
		const FVector CylinderHalfExtent = CylinderBounds.GetExtent();
		float MaximumRimRadius = 0.0f;
		for (int32 SegmentIndex = 0; SegmentIndex < RimSegmentCount; ++SegmentIndex)
		{
			FTransform SegmentTransform;
			if (Vehicle->GetSteeringWheelVisual()->GetInstanceTransform(SegmentIndex, SegmentTransform, false))
			{
				const FVector SegmentCenter = SegmentTransform.GetLocation();
				const FVector SegmentScale = SegmentTransform.GetScale3D();
				const float TubeRadius = FMath::Max(
					SegmentScale.X * CylinderHalfExtent.X, SegmentScale.Y * CylinderHalfExtent.Y);
				MaximumRimRadius = FMath::Max(MaximumRimRadius,
					FVector2D(SegmentCenter.Y, SegmentCenter.Z).Size() + TubeRadius);
			}
		}
		const float RenderedDiameter = 2.0f * MaximumRimRadius;
		TestEqual(TEXT("The buggy rebuilds one 24-segment rim, three spokes, and a hub"),
			Vehicle->GetSteeringWheelVisual()->GetInstanceCount(), 28);
		TestTrue(FString::Printf(TEXT("Buggy steering wheel fits the 26 cm light-vehicle target (measured bounds %.1f cm)"), RenderedDiameter),
			RenderedDiameter >= 25.5f && RenderedDiameter <= 26.5f);
	}
	TestTrue(TEXT("Cockpit camera overrides motion blur to zero"),
		Vehicle->GetFollowCamera()->PostProcessSettings.bOverride_MotionBlurAmount &&
		FMath::IsNearlyZero(Vehicle->GetFollowCamera()->PostProcessSettings.MotionBlurAmount));
	TestTrue(TEXT("Chase camera overrides motion blur to zero"),
		Vehicle->GetBackCamera()->PostProcessSettings.bOverride_MotionBlurAmount &&
		FMath::IsNearlyZero(Vehicle->GetBackCamera()->PostProcessSettings.MotionBlurAmount));

	Vehicle->DoSteering(0.5f);
	Vehicle->Tick(0.016f);
	TestFalse(TEXT("Steering input rotates the visible steering wheel"),
		FMath::IsNearlyZero(Vehicle->GetSteeringWheelVisual()->GetRelativeRotation().Roll));
	const float FirstVisualWheelStep = Vehicle->GetSteeringWheelVisual()->GetRelativeRotation().Roll;
	TestTrue(TEXT("The visual steering wheel eases toward input instead of snapping"),
		FMath::Abs(FirstVisualWheelStep) <= 300.0f * 0.016f + 0.1f);
	const FQuat SteeringWheelDelta = Vehicle->GetSteeringWheelVisual()->GetRelativeRotation().Quaternion();
	FVector SteeringWheelRotationAxis = FVector::ZeroVector;
	float SteeringWheelRotationAngleRadians = 0.0f;
	(SteeringWheelDelta).ToAxisAndAngle(SteeringWheelRotationAxis, SteeringWheelRotationAngleRadians);
	const float SignedSteeringWheelAngle = FMath::RadiansToDegrees(SteeringWheelRotationAngleRadians) *
		FVector::DotProduct(SteeringWheelRotationAxis, Vehicle->GetDriverSteeringWheelRotationAxisLocal());
	const FVector BuggyWheelAxisInVehicle = Vehicle->GetDriverSteeringWheelComponent()->GetRelativeRotation()
		.RotateVector(Vehicle->GetDriverSteeringWheelRotationAxisLocal()).GetSafeNormal();
	TestTrue(FString::Printf(TEXT("Positive right-steering input turns the buggy wheel clockwise from the driver's viewpoint (signed angle %.2f degrees)"),
		SignedSteeringWheelAngle), SignedSteeringWheelAngle * FVector::DotProduct(BuggyWheelAxisInVehicle, FVector::ForwardVector) < 0.0f);
	for (int32 Frame = 0; Frame < 5; ++Frame)
	{
		Vehicle->Tick(0.016f);
	}
	TestTrue(TEXT("The visual steering wheel smoothly follows sustained steering input"),
		FMath::Abs(Vehicle->GetSteeringWheelVisual()->GetRelativeRotation().Roll) > FMath::Abs(FirstVisualWheelStep));
	Vehicle->UpdateSpeedPresentation(80.0f);
	TestTrue(TEXT("Chase camera widens at 80 km/h for a stronger speed cue"),
		Vehicle->GetBackCamera()->FieldOfView > 92.0f);
	TestTrue(TEXT("Cockpit camera widens at 80 km/h"),
		Vehicle->GetFollowCamera()->FieldOfView > 90.0f);
	Vehicle->GetBackSpringArm()->SetRelativeRotation(FRotator(-12.0f, 35.0f, 0.0f));
	Vehicle->UpdateChaseCameraAlignment(0.0f, 1.0f);
	TestTrue(TEXT("The chase camera keeps its orbit while stopped"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 35.0f));
	TestTrue(TEXT("The chase camera retains its downward framing while stopped"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Pitch, -12.0f));
	Vehicle->UpdateChaseCameraAlignment(-500.0f, 1.0f);
	TestTrue(TEXT("Reverse movement does not recenter the chase camera"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 35.0f));
	Vehicle->UpdateChaseCameraAlignment(500.0f, 0.2f);
	TestTrue(TEXT("The first forward movement recenters the chase camera once"),
		FMath::IsNearlyZero(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw));
	TestTrue(TEXT("Forward recentering preserves downward camera framing"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Pitch, -12.0f));
	Vehicle->DoLookAround(22.0f);
	Vehicle->UpdateChaseCameraAlignment(500.0f, 0.2f);
	TestTrue(TEXT("Mouse orbit remains responsive while driving forward"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 22.0f));
	Vehicle->UpdateChaseCameraAlignment(0.0f, 0.2f);
	Vehicle->GetBackSpringArm()->SetRelativeRotation(FRotator(-8.0f, 17.0f, 0.0f));
	Vehicle->UpdateChaseCameraAlignment(500.0f, 0.2f);
	TestTrue(TEXT("Starting forward again recenters only on the new transition"),
		FMath::IsNearlyZero(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw));
	TestTrue(TEXT("A later recenter also preserves the user's camera pitch"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Pitch, -8.0f));

	Vehicle->DoToggleCamera();
	TestTrue(TEXT("C camera toggle selects the forward cockpit camera"), Vehicle->GetFollowCamera()->IsActive());
	TestFalse(TEXT("Cockpit view deactivates the chase camera"), Vehicle->GetBackCamera()->IsActive());
	Vehicle->DoLookAround(15.0f);
	TestTrue(TEXT("Mouse orbit also rotates the active cockpit camera"),
		FMath::IsNearlyEqual(Vehicle->GetFrontSpringArm()->GetRelativeRotation().Yaw, 15.0f));
	Vehicle->DoToggleCamera();
	TestFalse(TEXT("Second camera toggle leaves cockpit view"), Vehicle->GetFollowCamera()->IsActive());
	TestTrue(TEXT("Second camera toggle restores the chase camera"), Vehicle->GetBackCamera()->IsActive());
	Vehicle->DoLookAround(10.0f);
	TestTrue(TEXT("Mouse orbit resumes on the chase camera after switching back"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 10.0f));

	UInputMappingContext* VehicleMouseLook = LoadObject<UInputMappingContext>(nullptr,
		TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_MouseLook.IMC_Vehicle_MouseLook"));
	UInputAction* VehicleLookAction = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/VehicleTemplate/Input/Actions/IA_LookAround.IA_LookAround"));
	bool bMouseXOrbitMappingFound = false;
	if (VehicleMouseLook && VehicleLookAction)
	{
		for (const FEnhancedActionKeyMapping& Mapping : VehicleMouseLook->GetMappings())
		{
			bMouseXOrbitMappingFound |= Mapping.Action == VehicleLookAction && Mapping.Key == EKeys::MouseX;
		}
	}
	TestTrue(TEXT("Vehicle mouse-look context maps Mouse X to the vehicle look action"), bMouseXOrbitMappingFound);

	Vehicle->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyDealershipVariantChassisTest,
	"EnterpriseCounty.Vehicle.DealershipVariantHasChaosPhysicsChassis",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyDealershipVariantChassisTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyDealershipVehiclePawn* Vehicle = World->SpawnActor<ACountyDealershipVehiclePawn>(
		ACountyDealershipVehiclePawn::StaticClass(), FVector(0.0, 0.0, 200.0), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The native dealership vehicle variant spawns"), Vehicle))
	{
		return false;
	}

	USkeletalMesh* PhysicsChassis = Vehicle->GetMesh() ? Vehicle->GetMesh()->GetSkeletalMeshAsset() : nullptr;
	TestNotNull(TEXT("Chaos wheel simulation has a skinned chassis mesh"), PhysicsChassis);
	if (PhysicsChassis)
	{
		TestEqual(TEXT("The dealership variant reuses the authored offroad physics chassis"),
			PhysicsChassis->GetName(), FString(TEXT("SKM_Offroad")));
		TestNotNull(TEXT("The physics chassis retains its wheel collision asset"), PhysicsChassis->GetPhysicsAsset());
	}
	TestNotNull(TEXT("The dealership vehicle owns a Chaos wheeled movement component"), Vehicle->GetChaosVehicleMovement().Get());
	Vehicle->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyDealershipLicensedVehicleAssetsTest,
	"EnterpriseCounty.Vehicle.DealershipLicensedVehicleAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyDealershipLicensedVehicleAssetsTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	const TArray<FCountyDealershipVehicleAssetDefinition>& Definitions = GetCountyDealershipVehicleAssetDefinitions();
	TestEqual(TEXT("Six Vehicle Variety Pack and eleven City Sample bodies are mapped"), Definitions.Num(), 17);
	TSet<FName> UniqueHints;
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyDealershipVehiclePawn* Vehicle = World->SpawnActor<ACountyDealershipVehiclePawn>(
		ACountyDealershipVehiclePawn::StaticClass(), FVector(0.0f, 0.0f, 250.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("A temporary dealership vehicle is available for source setup checks"), Vehicle))
	{
		return false;
	}

	for (const FCountyDealershipVehicleAssetDefinition& Definition : Definitions)
	{
		TestTrue(FString::Printf(TEXT("Chassis hint %s is unique"), *Definition.ChassisHint.ToString()),
			!UniqueHints.Contains(Definition.ChassisHint));
		UniqueHints.Add(Definition.ChassisHint);

		USkeletalMesh* SourceMesh = Cast<USkeletalMesh>(Definition.SkeletalMesh.TryLoad());
		UPhysicsAsset* SourcePhysics = Cast<UPhysicsAsset>(Definition.PhysicsAsset.TryLoad());
		UClass* SourceAnimation = Definition.bUsePoseableSkeletalVisual
			? nullptr
			: LoadClass<UAnimInstance>(nullptr, *Definition.AnimationClass.ToString());
		TestNotNull(FString::Printf(TEXT("%s skeletal chassis loads"), *Definition.ChassisHint.ToString()), SourceMesh);
		TestNotNull(FString::Printf(TEXT("%s physics asset loads"), *Definition.ChassisHint.ToString()), SourcePhysics);
		if (!Definition.bUsePoseableSkeletalVisual)
		{
			TestNotNull(FString::Printf(TEXT("%s vehicle animation loads"), *Definition.ChassisHint.ToString()), SourceAnimation);
		}
		if (!SourceMesh || !SourcePhysics || (!Definition.bUsePoseableSkeletalVisual && !SourceAnimation))
		{
			continue;
		}

		TestTrue(FString::Printf(TEXT("%s configures four or six wheels"), *Definition.ChassisHint.ToString()),
			Definition.Wheels.Num() == 4 || Definition.Wheels.Num() == 6);
		for (const FCountyDealershipWheelAssetDefinition& Wheel : Definition.Wheels)
		{
			TestTrue(FString::Printf(TEXT("%s has physics wheel bone %s"), *Definition.ChassisHint.ToString(), *Wheel.PhysicsBone.ToString()),
				SourceMesh->GetRefSkeleton().FindBoneIndex(Wheel.PhysicsBone) != INDEX_NONE);
			TestNotNull(FString::Printf(TEXT("%s wheel class %s loads"), *Definition.ChassisHint.ToString(), *Wheel.WheelClass.ToString()),
				LoadClass<UChaosVehicleWheel>(nullptr, *Wheel.WheelClass.ToString()));
			if (Wheel.VisualMesh.IsValid())
			{
				TestNotNull(FString::Printf(TEXT("%s wheel visual %s loads"), *Definition.ChassisHint.ToString(), *Wheel.VisualMesh.ToString()),
					Cast<UStaticMesh>(Wheel.VisualMesh.TryLoad()));
				TestTrue(FString::Printf(TEXT("%s visual wheel bone %s exists"), *Definition.ChassisHint.ToString(), *Wheel.VisualBone.ToString()),
					SourceMesh->GetRefSkeleton().FindBoneIndex(Wheel.VisualBone) != INDEX_NONE);
			}
		}
		if (Definition.StaticBodyMesh.IsValid())
		{
			TestNotNull(FString::Printf(TEXT("%s static body visual loads"), *Definition.ChassisHint.ToString()),
				Cast<UStaticMesh>(Definition.StaticBodyMesh.TryLoad()));
		}

		Vehicle->ConfigureModelVariant(Definition.ChassisHint.ToString(), Definition.ChassisHint.ToString(), FLinearColor::White, 330);
		TestTrue(FString::Printf(TEXT("%s applies the expected Chaos mesh"), *Definition.ChassisHint.ToString()),
			Vehicle->GetMesh()->GetSkeletalMeshAsset() == SourceMesh);
		if (Definition.bUsePoseableSkeletalVisual)
		{
			UPoseableMeshComponent* PoseableVisual = Vehicle->GetPoseableVehicleVisual();
			TestNotNull(FString::Printf(TEXT("%s creates a poseable body visual"), *Definition.ChassisHint.ToString()), PoseableVisual);
			if (PoseableVisual)
			{
				TestTrue(FString::Printf(TEXT("%s poseable visual uses its licensed mesh"), *Definition.ChassisHint.ToString()),
					PoseableVisual->GetSkinnedAsset() == SourceMesh);
				TestTrue(FString::Printf(TEXT("%s poseable visual is rendered"), *Definition.ChassisHint.ToString()), PoseableVisual->IsVisible());
			}
		}
		else
		{
			TestTrue(FString::Printf(TEXT("%s creates its compatible runtime animation instance"), *Definition.ChassisHint.ToString()),
				Vehicle->GetMesh()->GetAnimInstance() && Vehicle->GetMesh()->GetAnimInstance()->GetClass() == SourceAnimation);
		}
		TestTrue(FString::Printf(TEXT("%s applies the source mass"), *Definition.ChassisHint.ToString()),
			FMath::IsNearlyEqual(Vehicle->GetChaosVehicleMovement()->Mass, Definition.MassKg));
		TestEqual(FString::Printf(TEXT("%s applies every source wheel"), *Definition.ChassisHint.ToString()),
			Vehicle->GetChaosVehicleMovement()->WheelSetups.Num(), Definition.Wheels.Num());
		TestEqual(FString::Printf(TEXT("%s applies the source collision asset"), *Definition.ChassisHint.ToString()),
			Vehicle->GetMesh()->GetPhysicsAsset(), SourcePhysics);
		if (!Definition.bRenderSkeletalMesh)
		{
			TestTrue(FString::Printf(TEXT("%s advances hidden wheel bones for its static visual meshes"), *Definition.ChassisHint.ToString()),
				Vehicle->GetMesh()->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones);
		}
	}

	Vehicle->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyVehicleSeatTest,
	"EnterpriseCounty.Vehicle.EnterExitAndPreserveFootCamera",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyVehicleSeatTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	UClass* VehicleClass = LoadClass<ATP_VehicleAdvPawn>(nullptr,
		TEXT("/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C"));
	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (!TestNotNull(TEXT("The owned starter vehicle class is loadable"), VehicleClass) ||
		!TestNotNull(TEXT("The on-foot player class is loadable"), CharacterClass))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATP_VehicleAdvPawn* Vehicle = World->SpawnActor<ATP_VehicleAdvPawn>(
		VehicleClass, FVector(0.0f, 0.0f, 50000.0f), FRotator::ZeroRotator, SpawnParameters);
	ATP_ThirdPersonCharacter* Character = World->SpawnActor<ATP_ThirdPersonCharacter>(
		CharacterClass, FVector(400.0f, 0.0f, 50000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The vehicle test actor spawns"), Vehicle) || !TestNotNull(TEXT("The character test actor spawns"), Character))
	{
		if (IsValid(Vehicle)) { Vehicle->Destroy(); }
		if (IsValid(Character)) { Character->Destroy(); }
		return false;
	}

	UVehicleSeatComponent* Seat = Vehicle->GetDriverSeat();
	if (!TestNotNull(TEXT("The vehicle owns its reusable driver seat component"), Seat))
	{
		Vehicle->Destroy();
		Character->Destroy();
		return false;
	}
	TestTrue(TEXT("The vehicle implements the shared interface instead of requiring a model cast"),
		Vehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()));
	TestTrue(TEXT("The character implements the shared occupant contract"),
		Character->GetClass()->ImplementsInterface(UCountyVehicleOccupantInterface::StaticClass()));
	const FVector CharacterStart = Character->GetActorLocation();
	Character->SetActorLocation(Vehicle->GetActorLocation() + Vehicle->GetActorForwardVector()
		* (CountyGameplayContracts::Vehicle::DriverInteractionRangeCm + 50.0f));
	TestFalse(TEXT("The vehicle rejects a driver approaching from beyond its interaction range"),
		CountyGameplayContracts::Vehicle::CanAcceptDriver(Vehicle, Character));
	Character->SetActorLocation(CharacterStart);
	TestTrue(TEXT("The vehicle accepts a compatible driver inside its interaction range"),
		CountyGameplayContracts::Vehicle::CanAcceptDriver(Vehicle, Character));
	USceneComponent* ContractCockpitFrame = CountyGameplayContracts::Vehicle::GetCockpitFrame(Vehicle);
	USceneComponent* ContractWheelFrame = CountyGameplayContracts::Vehicle::GetSteeringWheelFrame(Vehicle);
	const FCountyVehicleCockpitLayout ContractLayout = CountyGameplayContracts::Vehicle::GetCockpitLayout(Vehicle);
	ICountyVehicleInterface* NativeVehicleInterface = Cast<ICountyVehicleInterface>(Vehicle);
	const UFunction* CockpitFrameFunction = Vehicle->FindFunction(FName(TEXT("GetVehicleCockpitFrame")));
	TestNotNull(TEXT("The Blueprint vehicle retains its inherited native interface address"), NativeVehicleInterface);
	TestTrue(TEXT("The native interface getter returns the vehicle body frame"), NativeVehicleInterface &&
		NativeVehicleInterface->GetVehicleCockpitFrame_Implementation() == Vehicle->GetMesh());
	TestTrue(FString::Printf(TEXT("The vehicle exposes its body frame (returned %s, expected %s, function owner %s)"),
		*GetNameSafe(ContractCockpitFrame), *GetNameSafe(Vehicle->GetMesh()),
		*GetNameSafe(CockpitFrameFunction ? CockpitFrameFunction->GetOuter() : nullptr)), ContractCockpitFrame == Vehicle->GetMesh());
	TestTrue(FString::Printf(TEXT("The vehicle exposes its live wheel frame (returned %s, expected %s)"),
		*GetNameSafe(ContractWheelFrame), *GetNameSafe(Vehicle->GetDriverSteeringWheelComponent())),
		ContractWheelFrame == Vehicle->GetDriverSteeringWheelComponent());
	TestTrue(TEXT("The live wheel pivot uses the same cockpit-frame transform that fit screening evaluates"),
		ContractWheelFrame && ContractWheelFrame->GetRelativeTransform().Equals(ContractLayout.SteeringWheelTransform, 0.1f));
	TestTrue(TEXT("The interface and reusable seat component expose the same model-authored cockpit layout"),
		ContractLayout.SteeringWheelOutsideDiameterCm == Seat->CockpitLayout.SteeringWheelOutsideDiameterCm &&
		ContractLayout.DriverSeatTransform.Equals(Seat->CockpitLayout.DriverSeatTransform) &&
		ContractLayout.DriverExitTransforms.Num() == 2 &&
		ContractLayout.DriverExitTransforms.Num() == Seat->CockpitLayout.DriverExitTransforms.Num() &&
		ContractLayout.PelvisContact.Equals(Seat->CockpitLayout.PelvisContact) &&
		ContractLayout.LeftPedalContact.Equals(Seat->CockpitLayout.LeftPedalContact) &&
		ContractLayout.RightPedalContact.Equals(Seat->CockpitLayout.RightPedalContact) &&
		ContractLayout.CabinMinimum.Equals(Seat->CockpitLayout.CabinMinimum) &&
		ContractLayout.CabinMaximum.Equals(Seat->CockpitLayout.CabinMaximum));
	const FCountyVehicleCockpitFitReport DefaultFit = Seat->EvaluateOccupantFit(Character);
	TestTrue(TEXT("The current driver profile is compatible with the buggy cockpit envelope"), DefaultFit.IsCompatible());
	TestTrue(TEXT("The fit report enforces a positive shoulder-to-grip extension"), DefaultFit.MinimumArmReachMarginCm >= 0.0f);
	TestTrue(TEXT("The fit report preserves room to bend the elbow instead of locking the arm"), DefaultFit.MaximumArmReachMarginCm >= 0.0f);
	TestTrue(TEXT("The cockpit uses the shared minimum steering-reach fraction"),
		FMath::IsNearlyEqual(Seat->CockpitLayout.MinimumSteeringReachFraction, 0.62f) &&
		FMath::IsNearlyEqual(Seat->CockpitLayout.MaximumSteeringReachFraction, 0.94f));
	TestTrue(TEXT("The fit adjustment remains inside authored seat travel"),
		DefaultFit.RecommendedSeatAdjustment.X >= Seat->CockpitLayout.SeatAdjustmentMinimum.X &&
		DefaultFit.RecommendedSeatAdjustment.X <= Seat->CockpitLayout.SeatAdjustmentMaximum.X &&
		DefaultFit.RecommendedSeatAdjustment.Z >= Seat->CockpitLayout.SeatAdjustmentMinimum.Z &&
		DefaultFit.RecommendedSeatAdjustment.Z <= Seat->CockpitLayout.SeatAdjustmentMaximum.Z);
	TestTrue(TEXT("The fit adjustment remains inside authored pedal travel"),
		DefaultFit.RecommendedPedalAdjustment.X >= Seat->CockpitLayout.PedalAdjustmentMinimum.X &&
		DefaultFit.RecommendedPedalAdjustment.X <= Seat->CockpitLayout.PedalAdjustmentMaximum.X &&
		DefaultFit.RecommendedPedalAdjustment.Z >= Seat->CockpitLayout.PedalAdjustmentMinimum.Z &&
		DefaultFit.RecommendedPedalAdjustment.Z <= Seat->CockpitLayout.PedalAdjustmentMaximum.Z);
	const FCountyVehicleCockpitLayout ValidBuggyLayout = Seat->CockpitLayout;
	const bool bOriginalBuggyFootView = CountyGameplayContracts::Occupant::IsFirstPersonOnFoot(Character);
	const bool bOriginalBuggyMeshVisibility = Character->GetMesh()->IsVisible();
	USceneComponent* OriginalBuggyAttachParent = Character->GetRootComponent()->GetAttachParent();
	Seat->CockpitLayout.CabinMaximum.Z = GetPelvisAnchorInCockpit(Seat->CockpitLayout).Z + 20.0f;
	TestFalse(TEXT("An incompatible buggy rejects the seat attempt before changing the character"), Seat->TryEnter(Character));
	TestTrue(TEXT("Rejected buggy seating preserves attachment, visibility, and foot-camera preference"),
		Seat->GetOccupant() == nullptr && Character->GetRootComponent()->GetAttachParent() == OriginalBuggyAttachParent &&
		Character->GetMesh()->IsVisible() == bOriginalBuggyMeshVisibility &&
		CountyGameplayContracts::Occupant::IsFirstPersonOnFoot(Character) == bOriginalBuggyFootView);
	Seat->CockpitLayout = ValidBuggyLayout;
	FCountyCharacterVehicleFitMetrics SmallAdult;
	SmallAdult.StandingHeightCm = 155.0f;
	SmallAdult.SeatedHeadAbovePelvisCm = 74.0f;
	SmallAdult.ShoulderAbovePelvisCm = 45.0f;
	SmallAdult.ShoulderWidthCm = 39.0f;
	SmallAdult.HipWidthCm = 36.0f;
	SmallAdult.UpperArmLengthCm = 29.0f;
	SmallAdult.ForearmLengthCm = 24.0f;
	SmallAdult.ThighLengthCm = 38.0f;
	SmallAdult.LowerLegLengthCm = 38.0f;
	SmallAdult.FootLengthCm = 23.0f;
	FCountyCharacterVehicleFitMetrics LargeAdult;
	LargeAdult.StandingHeightCm = 195.0f;
	LargeAdult.SeatedHeadAbovePelvisCm = 94.0f;
	LargeAdult.ShoulderAbovePelvisCm = 57.0f;
	LargeAdult.ShoulderWidthCm = 58.0f;
	LargeAdult.HipWidthCm = 52.0f;
	LargeAdult.UpperArmLengthCm = 36.0f;
	LargeAdult.ForearmLengthCm = 30.0f;
	LargeAdult.ThighLengthCm = 48.0f;
	LargeAdult.LowerLegLengthCm = 48.0f;
	LargeAdult.FootLengthCm = 29.0f;
	TestTrue(TEXT("The buggy fit contract accepts the lower supported adult body profile"),
		Seat->CockpitLayout.EvaluateFit(SmallAdult).IsCompatible());
	TestTrue(TEXT("The buggy fit contract accepts the upper supported adult body profile"),
		Seat->CockpitLayout.EvaluateFit(LargeAdult).IsCompatible());
	FCountyVehicleCockpitLayout RotatedSeatLayout = Seat->CockpitLayout;
	RotatedSeatLayout.DriverSeatTransform.SetRotation(FRotator(0.0f, 5.0f, 0.0f).Quaternion());
	TestTrue(TEXT("Fit screening follows the seat's rotated body axes inside the shared vehicle frame"),
		RotatedSeatLayout.EvaluateFit(SmallAdult).IsCompatible());
	FCountyVehicleCockpitLayout WheelTooCloseLayout = Seat->CockpitLayout;
	WheelTooCloseLayout.SteeringWheelTransform.SetLocation(FVector(10.0f, -30.0f, 127.0f));
	const FCountyVehicleCockpitFitReport WheelTooCloseFit = WheelTooCloseLayout.EvaluateFit(SmallAdult);
	TestFalse(TEXT("A steering wheel inside the minimum shoulder-to-grip reach is rejected"),
		WheelTooCloseFit.IsCompatible());
	TestFalse(TEXT("The fit report identifies insufficient steering reach"), WheelTooCloseFit.bSteeringReachValid);
	FCountyCharacterVehicleFitMetrics OversizedDriver = LargeAdult;
	OversizedDriver.SeatedHeadAbovePelvisCm = 220.0f;
	TestFalse(TEXT("A driver outside the supported cabin envelope is rejected before entry"),
		Seat->CockpitLayout.EvaluateFit(OversizedDriver).IsCompatible());
	FCountyVehicleCockpitLayout InvalidLayout = Seat->CockpitLayout;
	InvalidLayout.CabinMaximum.X = InvalidLayout.CabinMinimum.X;
	TestFalse(TEXT("Malformed or reversed cabin bounds invalidate a vehicle profile"),
		InvalidLayout.EvaluateFit(SmallAdult).bProfileValid);
	FCountyVehicleCockpitLayout ScaledSeatFrame = Seat->CockpitLayout;
	ScaledSeatFrame.DriverSeatTransform.SetScale3D(FVector(1.0f, 1.1f, 1.0f));
	TestFalse(TEXT("A cockpit profile cannot use seat scaling to distort the occupant"),
		ScaledSeatFrame.EvaluateFit(SmallAdult).bProfileValid);
	FCountyVehicleCockpitLayout NarrowShoulderCabin = Seat->CockpitLayout;
	NarrowShoulderCabin.CabinMinimum.Y = -53.0f;
	NarrowShoulderCabin.CabinMaximum.Y = -7.0f;
	TestFalse(TEXT("The contract rejects a shoulder profile with insufficient cross-cabin clearance"),
		NarrowShoulderCabin.EvaluateFit(LargeAdult).bShoulderClearanceValid);
	FCountyCharacterVehicleFitMetrics BroadHipDriver = SmallAdult;
	BroadHipDriver.HipWidthCm = 58.0f;
	TestFalse(TEXT("The contract rejects a broad hip profile even when its shoulders fit"),
		NarrowShoulderCabin.EvaluateFit(BroadHipDriver).bHipClearanceValid);
	FCountyVehicleCockpitLayout OutOfCabinHandLayout = Seat->CockpitLayout;
	OutOfCabinHandLayout.LeftHandContact.X = 200.0f;
	TestFalse(TEXT("The contract rejects a steering grip outside the model's cabin envelope"),
		OutOfCabinHandLayout.EvaluateFit(SmallAdult).IsCompatible());
	FCountyVehicleCockpitLayout TooShortFootwellLayout = Seat->CockpitLayout;
	TooShortFootwellLayout.FootwellMaximum.X = 72.0f;
	TestFalse(TEXT("The contract accounts for foot length beyond the ankle contact in the pedal cubby"),
		TooShortFootwellLayout.EvaluateFit(SmallAdult).IsCompatible());
	FCountyVehicleCockpitLayout OutOfEnvelopeKneeLayout = Seat->CockpitLayout;
	OutOfEnvelopeKneeLayout.LeftKneePole.X = OutOfEnvelopeKneeLayout.DriverLegsMaximum.X
		+ OutOfEnvelopeKneeLayout.PedalAdjustmentMaximum.X + 1.0f;
	TestFalse(TEXT("The contract rejects a knee pole outside the vehicle's lower-body envelope"),
		OutOfEnvelopeKneeLayout.EvaluateFit(SmallAdult).IsCompatible());
	TestTrue(TEXT("The County starter car uses its model-specific widened-cubby class"), Cast<ACountyStarterCarPawn>(Vehicle) != nullptr);
	TestTrue(TEXT("The buggy keeps its pedal targets inside its lowered, widened footwell"),
		Seat->CockpitLayout.LeftPedalContact.Z >= Seat->CockpitLayout.FootwellMinimum.Z &&
		Seat->CockpitLayout.RightPedalContact.Z >= Seat->CockpitLayout.FootwellMinimum.Z);
	TestTrue(TEXT("The spawned Blueprint applies the measured buggy bent-knee profile"),
		FVector::Distance(Seat->CockpitLayout.SteeringWheelTransform.GetLocation(), FVector(55.0f, -30.0f, 115.0f)) < 1.0f &&
		FVector::Distance(Seat->CockpitLayout.LeftPedalContact, FVector(80.0f, -50.0f, 50.0f)) < 1.0f &&
		FVector::Distance(Seat->CockpitLayout.RightPedalContact, FVector(70.0f, -20.0f, 50.0f)) < 1.0f &&
		FVector::Distance(Seat->CockpitLayout.LeftKneePole, FVector(35.0f, -35.0f, 85.0f)) < 1.0f &&
		FVector::Distance(Seat->CockpitLayout.RightKneePole, FVector(65.0f, -5.0f, 85.0f)) < 1.0f);
	TestTrue(TEXT("The buggy has an enlarged raised footwell for adult feet and knee travel"),
		Seat->CockpitLayout.FootwellMaximum.X >= 145.0f && Seat->CockpitLayout.FootwellMaximum.Z >= 125.0f);
	TestTrue(TEXT("The buggy steering wheel sits forward of the driver seat for natural arm extension"),
		Seat->CockpitLayout.SteeringWheelTransform.GetLocation().X -
			Seat->CockpitLayout.DriverSeatTransform.GetLocation().X >= 45.0f);
	TestTrue(TEXT("The buggy pedal targets do not pull either foot outside the driver's lower-body envelope"),
		FMath::Abs(Seat->CockpitLayout.LeftPedalContact.Y - GetPelvisAnchorInCockpit(Seat->CockpitLayout).Y) <= 25.0f &&
		FMath::Abs(Seat->CockpitLayout.RightPedalContact.Y - GetPelvisAnchorInCockpit(Seat->CockpitLayout).Y) <= 15.0f);
	TestNotNull(TEXT("The buggy configures a reusable seated animation"), Seat->SeatedDriverAnimation.Get());
	TestTrue(TEXT("The shared wheel presentation stays within the no-regrip hand range"),
		FMath::IsNearlyEqual(Vehicle->MaxVisualSteeringWheelAngleDegrees, 60.0f) &&
		Vehicle->VisualSteeringWheelTurnRateDegreesPerSecond > 0.0f);
	TestFalse(TEXT("Seat pose telemetry is off by default and does not enable debug drawing"),
		Seat->bLogSeatPoseDiagnostics || Seat->bDrawSeatPoseDebug);
	TestTrue(TEXT("The seat uses the retargeted Quaternius driving loop on Quinn's skeleton"),
		Seat->SeatedDriverAnimation && Seat->SeatedDriverAnimation->GetName() == TEXT("AS_QuaterniusDrivingLoop_Quinn") &&
		Seat->SeatedDriverAnimation->GetSkeleton() == Character->GetMesh()->GetSkeletalMeshAsset()->GetSkeleton());
	TestTrue(TEXT("The buggy configures its pelvis reference inside the body"),
		GetPelvisAnchorInCockpit(Seat->CockpitLayout).Z >= Seat->CockpitLayout.CabinMinimum.Z &&
		GetPelvisAnchorInCockpit(Seat->CockpitLayout).Z <= Seat->CockpitLayout.CabinMaximum.Z);
	TestTrue(TEXT("The buggy places the wheel ahead of the seat without crowding the driver's torso"),
		FVector::Distance(Vehicle->GetSteeringWheelVisual()->GetRelativeLocation(), FVector(55.0f, -30.0f, 115.0f)) < 1.0f &&
		GetPelvisAnchorInCockpit(Seat->CockpitLayout).Z >= 80.0f);
	TestTrue(TEXT("The buggy stores pelvis contact as a cushion-relative anchor above its seat datum"),
		FVector::Distance(Seat->CockpitLayout.PelvisContact, FVector(0.0f, 0.0f, 22.0f)) < 1.0f);
	TestTrue(TEXT("The buggy cockpit camera uses the calibrated driver eye-line offset"),
		FVector::Distance(Vehicle->GetFrontSpringArm()->GetRelativeLocation(), FVector(25.0f, -30.0f, 145.0f)) < 1.0f);
	TestTrue(TEXT("Seat transitions wait until the vehicle is nearly stopped"), Seat->MaximumSeatTransitionSpeed <= 25.0f);
	TArray<UStaticMeshComponent*> StarterCarComponents;
	Vehicle->GetComponents<UStaticMeshComponent>(StarterCarComponents);
	int32 FootwellPanelCount = 0;
	for (const UStaticMeshComponent* Component : StarterCarComponents)
	{
		FootwellPanelCount += Component && Component->GetName().StartsWith(TEXT("CountyDriverFootwell")) ? 1 : 0;
	}
	TestEqual(TEXT("The buggy has no added box panels cluttering the vehicle"), FootwellPanelCount, 0);

	Character->SetFootCameraMode(true, false);
	ICountyVehicleOccupantInterface* NativeOccupantInterface = Cast<ICountyVehicleOccupantInterface>(Character);
	TestNotNull(TEXT("The Blueprint character retains its inherited native occupant interface address"), NativeOccupantInterface);
	TestTrue(TEXT("The native occupant getter returns the active character mesh"), NativeOccupantInterface &&
		NativeOccupantInterface->GetVehicleOccupantMesh_Implementation() == Character->GetMesh());
	TestTrue(TEXT("The occupant contract exposes the active character skeletal mesh"),
		CountyGameplayContracts::Occupant::GetMesh(Character) == Character->GetMesh());
	TestTrue(TEXT("E can attach the nearby character to the driver seat"), Seat->TryEnter(Character));
	TestTrue(TEXT("The same character is the seat occupant"), Seat->GetOccupant() == Character);
	TestTrue(TEXT("The character attaches through the vehicle's declared cockpit frame"),
		Character->GetRootComponent()->GetAttachParent() == CountyGameplayContracts::Vehicle::GetCockpitFrame(Vehicle));
	TestFalse(TEXT("The seated character does not block vehicle collision"), Character->GetActorEnableCollision());
	TestFalse(TEXT("The seated driver keeps the third-person chase camera presentation"), Character->IsFirstPersonView());
	TestTrue(TEXT("The seated actor faces the vehicle's forward direction"),
		FVector::DotProduct(Character->GetActorForwardVector(), Vehicle->GetMesh()->GetForwardVector()) > 0.98f);
	TestTrue(TEXT("Quinn's mesh-local +Y facing axis points through the windshield"),
		FVector::DotProduct(Character->GetMesh()->GetRightVector(), Vehicle->GetMesh()->GetForwardVector()) > 0.98f);
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	USkeletalMeshComponent* AnimationSource = Seat->GetDriverAnimationSourceMesh();
	UCountyCharacterAppearanceComponent* Appearance = Character->GetAppearanceComponent();
	TestNotNull(TEXT("Entering creates a separate seated driver pose"), DriverPose);
	TestNotNull(TEXT("The seat evaluates its seated sequence on a hidden skeletal mesh"), AnimationSource);
	TestNotNull(TEXT("The player keeps the reusable appearance component while driving"), Appearance);
	TestTrue(TEXT("The appearance retargets from the active vehicle seat animation"), Appearance &&
		Appearance->IsVehiclePosePresentationActive() && Appearance->GetVehiclePoseSource() == AnimationSource &&
		Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsVisible());
	TestFalse(TEXT("The IK-only driver pose is hidden while the retargeted appearance is rendered"),
		DriverPose && DriverPose->IsVisible());
	TestFalse(TEXT("The standing animation mesh is hidden while seated"), Character->GetMesh()->IsVisible());
	TestTrue(TEXT("The hidden pose source plays the configured animation"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && AnimationSource->GetSingleNodeInstance()->GetCurrentAsset() == Seat->SeatedDriverAnimation &&
		AnimationSource->GetAnimationMode() == EAnimationMode::AnimationSingleNode);
	TestTrue(TEXT("The seated base pose is frozen so body motion cannot twitch the driver"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && !AnimationSource->GetSingleNodeInstance()->IsPlaying() &&
		FMath::IsNearlyZero(AnimationSource->GetSingleNodeInstance()->GetPlayRate()));

	const FTransform StableSeatTransform = Character->GetActorTransform();
	Seat->UpdateDriverPose();
	Seat->UpdateDriverPose();
	Seat->UpdateDriverPose();
	TestTrue(TEXT("Repeated seat pose updates do not move the attached character root"),
		Character->GetActorTransform().Equals(StableSeatTransform, 0.01f));
	const FVector LeftHandBeforeSteer = DriverPose
		? DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation()
		: FVector::ZeroVector;
	const FVector RightHandBeforeSteer = DriverPose
		? DriverPose->GetBoneTransformByName(TEXT("hand_r"), EBoneSpaces::ComponentSpace).GetLocation()
		: FVector::ZeroVector;
	const FVector LeftHandBeforeSteerInVehicle = DriverPose
		? GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("hand_l"))
		: FVector::ZeroVector;
	const FVector RightHandBeforeSteerInVehicle = DriverPose
		? GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("hand_r"))
		: FVector::ZeroVector;
	if (DriverPose)
	{
		const FQuat SourceSpineRotation = AnimationSource->GetBoneTransform(
			FName(TEXT("spine_03")), RTS_Component).GetRotation();
		const FQuat SeatedSpineRotation = DriverPose->GetBoneTransformByName(
			TEXT("spine_03"), EBoneSpaces::ComponentSpace).GetRotation();
		TestTrue(TEXT("The IK driver pose copies the actual seated animation spine"),
			SourceSpineRotation.AngularDistance(SeatedSpineRotation) < FMath::DegreesToRadians(1.0f));
		const FVector PelvisInVehicle = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), Seat->PelvisBoneName);
		TestTrue(TEXT("The solved pelvis rests at the composed cushion-relative cockpit anchor"),
			FVector::Distance(PelvisInVehicle, GetPelvisAnchorInCockpit(Seat->CockpitLayout,
				Seat->CockpitLayout.CurrentSeatAdjustment)) < 3.0f);
		const FVector HeadInVehicle = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("head"));
		TestTrue(FString::Printf(TEXT("The buggy driver keeps at least 62 cm from pelvis to crown (measured %.1f cm)"),
			HeadInVehicle.Z - PelvisInVehicle.Z), HeadInVehicle.Z - PelvisInVehicle.Z >= 62.0f);
		TestTrue(TEXT("The buggy driver's head stays inside the open cockpit envelope"),
			IsInsideVehicleBounds(HeadInVehicle, Seat->CockpitLayout.CabinMinimum, Seat->CockpitLayout.CabinMaximum));
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_r"));
		const FVector LeftKnee = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("calf_l"));
		const FVector RightKnee = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("calf_r"));
		const FVector LeftPedalTarget = (Seat->CockpitLayout.LeftPedalContact + Seat->CockpitLayout.CurrentPedalAdjustment)
			.ComponentMax(Seat->CockpitLayout.FootwellMinimum).ComponentMin(Seat->CockpitLayout.FootwellMaximum);
		const FVector RightPedalTarget = (Seat->CockpitLayout.RightPedalContact + Seat->CockpitLayout.CurrentPedalAdjustment)
			.ComponentMax(Seat->CockpitLayout.FootwellMinimum).ComponentMin(Seat->CockpitLayout.FootwellMaximum);
		TestTrue(TEXT("The left foot rests at its fit-adjusted pedal target inside the cabin"),
			FVector::Distance(LeftFoot, LeftPedalTarget) < 4.0f);
		TestTrue(TEXT("The right foot rests at its fit-adjusted pedal target inside the cabin"),
			FVector::Distance(RightFoot, RightPedalTarget) < 4.0f);
		TestTrue(TEXT("Both feet stay within the model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->CockpitLayout.FootwellMinimum, Seat->CockpitLayout.FootwellMaximum) &&
			IsInsideVehicleBounds(RightFoot, Seat->CockpitLayout.FootwellMinimum, Seat->CockpitLayout.FootwellMaximum));
		const float BuggyKneeYMinimum = FMath::Min(LeftPedalTarget.Y, PelvisInVehicle.Y) - 3.0f;
		const float BuggyKneeYMaximum = FMath::Max(LeftPedalTarget.Y, PelvisInVehicle.Y) + 3.0f;
		TestTrue(FString::Printf(TEXT("Buggy left knee stays between the seat and pedal path (Y %.1f cm)"), LeftKnee.Y),
			LeftKnee.Y >= BuggyKneeYMinimum && LeftKnee.Y <= BuggyKneeYMaximum);
		TestTrue(FString::Printf(TEXT("Buggy knees sit near pelvis and pedal height (L %s R %s pelvis %s feet %s/%s)"),
			*LeftKnee.ToCompactString(), *RightKnee.ToCompactString(), *PelvisInVehicle.ToCompactString(),
			*LeftFoot.ToCompactString(), *RightFoot.ToCompactString()),
			LeftKnee.Z <= PelvisInVehicle.Z + 8.0f && RightKnee.Z <= PelvisInVehicle.Z + 8.0f &&
			LeftKnee.Z >= LeftFoot.Z - 10.0f && RightKnee.Z >= RightFoot.Z - 10.0f);
		const FVector LeftThigh = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("thigh_l"));
		const FVector RightThigh = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("thigh_r"));
		const float LeftKneeAngle = GetJointAngleDegrees(LeftThigh, LeftKnee, LeftFoot);
		const float RightKneeAngle = GetJointAngleDegrees(RightThigh, RightKnee, RightFoot);
		TestTrue(FString::Printf(TEXT("Buggy seated knee angles are naturally bent (left %.1f, right %.1f degrees)"),
			LeftKneeAngle, RightKneeAngle),
			LeftKneeAngle >= 85.0f && LeftKneeAngle <= 140.0f &&
			RightKneeAngle >= 85.0f && RightKneeAngle <= 140.0f);
		TestTrue(TEXT("Both buggy hands stay on their wheel contacts before steering"),
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);
		TestTrue(TEXT("Both legs and steering arms can reach their contacts without stretching"), Seat->bDriverPoseTargetsReachable);
		for (const FName LegBone : {FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")),
			FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r"))})
		{
			TestTrue(FString::Printf(TEXT("%s remains inside the car's lower-cabin envelope"), *LegBone.ToString()),
				IsInsideVehicleBounds(GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), LegBone),
					Seat->CockpitLayout.DriverLegsMinimum, Seat->CockpitLayout.DriverLegsMaximum));
		}
	}
	Vehicle->DoSteering(0.65f);
	Vehicle->Tick(0.016f);
	Seat->UpdateDriverPose();
	if (DriverPose)
	{
		const FVector LeftHandAfterFirstRightSteer = GetBonePositionInVehicleSpace(
			DriverPose, Vehicle->GetMesh(), TEXT("hand_l"));
		const FVector RightHandAfterFirstRightSteer = GetBonePositionInVehicleSpace(
			DriverPose, Vehicle->GetMesh(), TEXT("hand_r"));
		TestTrue(TEXT("Right steering lifts the buggy driver's left hand along the wheel rim"),
			LeftHandAfterFirstRightSteer.Z > LeftHandBeforeSteerInVehicle.Z);
		TestTrue(TEXT("Right steering lowers the buggy driver's right hand along the wheel rim"),
			RightHandAfterFirstRightSteer.Z < RightHandBeforeSteerInVehicle.Z);
		FVector PreviousLeftHand = LeftHandBeforeSteer;
		FVector PreviousRightHand = RightHandBeforeSteer;
		float MaximumLeftHandStep = 0.0f;
		float MaximumRightHandStep = 0.0f;
		for (int32 Frame = 0; Frame < 20; ++Frame)
		{
			Vehicle->Tick(0.016f);
			Seat->UpdateDriverPose();
			const FVector LeftHandNow = DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation();
			const FVector RightHandNow = DriverPose->GetBoneTransformByName(TEXT("hand_r"), EBoneSpaces::ComponentSpace).GetLocation();
			MaximumLeftHandStep = FMath::Max(MaximumLeftHandStep, FVector::Distance(PreviousLeftHand, LeftHandNow));
			MaximumRightHandStep = FMath::Max(MaximumRightHandStep, FVector::Distance(PreviousRightHand, RightHandNow));
			PreviousLeftHand = LeftHandNow;
			PreviousRightHand = RightHandNow;
		}
		TestTrue(TEXT("The driver's left hand follows steering wheel rotation"), FVector::Distance(LeftHandBeforeSteer, PreviousLeftHand) > 1.0f);
		TestTrue(TEXT("The driver's right hand follows steering wheel rotation"), FVector::Distance(RightHandBeforeSteer, PreviousRightHand) > 1.0f);
		TestTrue(TEXT("At a moderate right-turn angle, the buggy driver's left hand stays on the rising side of the wheel"),
			GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("hand_l")).Z > LeftHandBeforeSteerInVehicle.Z + 2.0f);
		TestTrue(TEXT("At a moderate right-turn angle, the buggy driver's right hand stays on the lowering side of the wheel"),
			GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("hand_r")).Z < RightHandBeforeSteerInVehicle.Z - 2.0f);
		TestTrue(FString::Printf(TEXT("The driver's left hand moves smoothly without IK jumps (max step %.2f cm)"), MaximumLeftHandStep), MaximumLeftHandStep < 4.0f);
		TestTrue(FString::Printf(TEXT("The driver's right hand moves smoothly without IK jumps (max step %.2f cm)"), MaximumRightHandStep), MaximumRightHandStep < 4.0f);
		TestTrue(TEXT("Both buggy hands continue following the rotated steering-wheel contacts"),
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);

		Vehicle->DoSteering(-0.65f);
		for (int32 Frame = 0; Frame < 30; ++Frame)
		{
			Vehicle->Tick(0.016f);
			Seat->UpdateDriverPose();
		}
		const FVector LeftHandAfterLeftSteer = GetBonePositionInVehicleSpace(
			DriverPose, Vehicle->GetMesh(), TEXT("hand_l"));
		const FVector RightHandAfterLeftSteer = GetBonePositionInVehicleSpace(
			DriverPose, Vehicle->GetMesh(), TEXT("hand_r"));
		TestTrue(TEXT("Left steering lowers the buggy driver's left hand along the wheel rim"),
			LeftHandAfterLeftSteer.Z < LeftHandBeforeSteerInVehicle.Z - 2.0f);
		TestTrue(TEXT("Left steering raises the buggy driver's right hand along the wheel rim"),
			RightHandAfterLeftSteer.Z > RightHandBeforeSteerInVehicle.Z + 2.0f);
		TestTrue(TEXT("Both hands remain attached to the rim after changing steering direction"),
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Vehicle->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);
	}

	AActor* PositiveSideBlocker = SpawnPawnBlockingBox(World,
		GetAuthoredExitProbe(Vehicle, Character, Seat, 0), FVector(48.0f, 48.0f, 120.0f));
	AActor* NegativeSideBlocker = SpawnPawnBlockingBox(World,
		GetAuthoredExitProbe(Vehicle, Character, Seat, 1), FVector(48.0f, 48.0f, 120.0f));
	TestNotNull(TEXT("The first authored door exit can be blocked for fallback coverage"), PositiveSideBlocker);
	TestNotNull(TEXT("The second authored door exit can be blocked for fallback coverage"), NegativeSideBlocker);
	const FVector PositiveSideExit = GetAuthoredExitProbe(Vehicle, Character, Seat, 0);
	const FVector NegativeSideExit = GetAuthoredExitProbe(Vehicle, Character, Seat, 1);
	FCollisionQueryParams ExitBlockerTestParams(SCENE_QUERY_STAT(VehicleExitAutomationBlockers), false);
	ExitBlockerTestParams.AddIgnoredActor(Vehicle);
	ExitBlockerTestParams.AddIgnoredActor(Character);
	const FCollisionShape CharacterCapsule = FCollisionShape::MakeCapsule(
		Character->GetCapsuleComponent()->GetScaledCapsuleRadius(), Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	TestTrue(TEXT("The first authored exit fixture blocks a character-sized exit capsule"), World->OverlapBlockingTestByChannel(
		PositiveSideExit, FQuat::Identity, ECC_Pawn, CharacterCapsule, ExitBlockerTestParams));
	TestTrue(TEXT("The second authored exit fixture blocks a character-sized exit capsule"), World->OverlapBlockingTestByChannel(
		NegativeSideExit, FQuat::Identity, ECC_Pawn, CharacterCapsule, ExitBlockerTestParams));
	TestTrue(TEXT("E exits the stopped vehicle"), Seat->TryExit(Character));
	TestTrue(TEXT("Two blocked authored door exits use a bounded clear fallback"),
		FVector::Distance(Character->GetActorLocation(), PositiveSideExit) > 90.0f &&
		FVector::Distance(Character->GetActorLocation(), NegativeSideExit) > 90.0f &&
		FVector::Distance(Character->GetActorLocation(), Vehicle->GetActorLocation()) < 700.0f);
	if (PositiveSideBlocker) { PositiveSideBlocker->Destroy(); }
	if (NegativeSideBlocker) { NegativeSideBlocker->Destroy(); }
	TestNull(TEXT("The seat is unoccupied after exit"), Seat->GetOccupant());
	TestNull(TEXT("The character is detached after exit"), Character->GetAttachParentActor());
	TestTrue(TEXT("Exiting restores the appearance retarget to the normal on-foot animation source"), Appearance &&
		!Appearance->IsVehiclePosePresentationActive() && Appearance->GetVehiclePoseSource() == nullptr &&
		Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsVisible());
	TestTrue(TEXT("On-foot collision is restored after exit"), Character->GetActorEnableCollision());
	TestTrue(TEXT("The previous first-person preference is restored on exit"), Character->IsFirstPersonView());
	TestNull(TEXT("The temporary seated pose is removed after exit"), Seat->GetDriverPoseMesh());
	TestTrue(TEXT("The original animation source stays hidden behind the restored on-foot appearance"),
		!Character->GetMesh()->IsVisible() && Appearance->GetPresentationMesh()->IsVisible());
	TestNull(TEXT("The hidden seated animation source is removed after exit"), Seat->GetDriverAnimationSourceMesh());
	Vehicle->RequestSafeDriverExitStop_Implementation();
	Vehicle->DoBrake(1.0f);
	TestFalse(TEXT("The egress service brake cannot select automatic reverse"), Vehicle->GetChaosVehicleMovement()->bReverseAsBrake);
	TestTrue(TEXT("A pending egress stop keeps full service brake and zero throttle"),
		FMath::IsNearlyEqual(Vehicle->GetChaosVehicleMovement()->GetBrakeInput(), 1.0f) &&
		FMath::IsNearlyZero(Vehicle->GetChaosVehicleMovement()->GetThrottleInput()));
	Vehicle->SecureAfterDriverExit();
	TestTrue(TEXT("The exited vehicle remains in park"), Vehicle->GetChaosVehicleMovement()->IsParked());
	TestTrue(TEXT("Normal automatic brake-to-reverse behavior is restored after the vehicle is secured"),
		Vehicle->GetChaosVehicleMovement()->bReverseAsBrake);
	TestTrue(TEXT("The exited vehicle keeps the parking brake applied"), Vehicle->GetChaosVehicleMovement()->GetHandbrakeInput());
	TestTrue(TEXT("The exited vehicle has no residual throttle"), FMath::IsNearlyZero(Vehicle->GetChaosVehicleMovement()->GetThrottleInput()));
	TestTrue(TEXT("The exited vehicle holds the service brake to prevent rolling"),
		FMath::IsNearlyEqual(Vehicle->GetChaosVehicleMovement()->GetBrakeInput(), 1.0f));
	TestTrue(TEXT("The exited vehicle centers its steering input"), FMath::IsNearlyZero(Vehicle->GetChaosVehicleMovement()->GetSteeringInput()));

	Vehicle->Destroy();
	for (const TPair<FString, FString>& VehicleAsset : {
		TPair<FString, FString>(TEXT("/Script/TP_VehicleAdv.CountyCargoVanPawn"), TEXT("County cargo van")),
		TPair<FString, FString>(TEXT("/Game/VehicleTemplate/Blueprints/SportsCar/BP_SportsCar_Pawn.BP_SportsCar_Pawn_C"), TEXT("sports car")),
		TPair<FString, FString>(TEXT("/Game/VehicleTemplate/Blueprints/OffroadCar/BP_OffroadCar_Pawn.BP_OffroadCar_Pawn_C"), TEXT("off-road car"))})
	{
		UClass* OtherVehicleClass = LoadClass<ATP_VehicleAdvPawn>(nullptr, *VehicleAsset.Key);
		TestNotNull(FString::Printf(TEXT("The %s Blueprint class loads"), *VehicleAsset.Value), OtherVehicleClass);
		const float SpawnZ = VehicleAsset.Value == TEXT("sports car") ? 60000.0f : 65000.0f;
		ATP_VehicleAdvPawn* OtherVehicle = OtherVehicleClass
			? World->SpawnActor<ATP_VehicleAdvPawn>(OtherVehicleClass, FVector(0.0f, 0.0f, SpawnZ), FRotator::ZeroRotator, SpawnParameters)
			: nullptr;
		if (TestNotNull(FString::Printf(TEXT("The %s Blueprint spawns"), *VehicleAsset.Value), OtherVehicle))
		{
			OtherVehicle->DispatchBeginPlay();
			const UVehicleSeatComponent* OtherSeat = OtherVehicle->GetDriverSeat();
			const UChaosWheeledVehicleMovementComponent* OtherMovement = OtherVehicle->GetChaosVehicleMovement();
			TestNotNull(FString::Printf(TEXT("The %s exposes the shared driver seat"), *VehicleAsset.Value), OtherSeat);
			TestTrue(FString::Printf(TEXT("The %s inherits the shared vehicle interaction interface"), *VehicleAsset.Value),
				OtherVehicle->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()));
			if (OtherSeat)
			{
				const FCountyVehicleCockpitFitReport Fit = OtherSeat->EvaluateOccupantFit(Character);
				TestTrue(FString::Printf(TEXT("The %s layout fits the active player rig and its measured steering-reach window"), *VehicleAsset.Value),
					Fit.IsCompatible());
				TestTrue(FString::Printf(TEXT("The %s wheel pivot matches its authored interface anchor"), *VehicleAsset.Value),
					OtherVehicle->GetDriverSteeringWheelComponent() &&
					OtherVehicle->GetDriverSteeringWheelComponent()->GetRelativeTransform().Equals(
						OtherSeat->CockpitLayout.SteeringWheelTransform, 0.1f));
				TestTrue(FString::Printf(TEXT("The %s uses the shared 62 percent minimum steering-reach rule"), *VehicleAsset.Value),
					FMath::IsNearlyEqual(OtherSeat->CockpitLayout.MinimumSteeringReachFraction, 0.62f) &&
					FMath::IsNearlyEqual(OtherSeat->CockpitLayout.MaximumSteeringReachFraction, 0.94f));
			}
			TestTrue(FString::Printf(TEXT("The %s uses automatic forward gears and reverse"), *VehicleAsset.Value),
				OtherMovement && OtherMovement->GetUseAutoGears() && OtherMovement->TransmissionSetup.bUseAutoReverse);
			TestEqual(FString::Printf(TEXT("The %s has six forward gears"), *VehicleAsset.Value),
				OtherMovement ? OtherMovement->TransmissionSetup.ForwardGearRatios.Num() : 0, 6);
			TestTrue(FString::Printf(TEXT("The %s has a 150 mph gearing target"), *VehicleAsset.Value),
				FMath::IsNearlyEqual(OtherVehicle->GetTargetTopSpeedMPH(), 150.0f));
			OtherVehicle->Destroy();
		}
	}
	Character->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountySandboxOwnershipTest,
	"EnterpriseCounty.Sandbox.ProjectOwnedMapAndVehicleDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountySandboxOwnershipTest::RunTest(const FString& Parameters)
{
	UWorld* CountyMap = LoadObject<UWorld>(nullptr,
		TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox"));
	if (!TestNotNull(TEXT("The project-owned expanded driving sandbox map is available"), CountyMap))
	{
		return false;
	}

	TArray<FString> ProjectOwnedMaps;
	const FString CountyMapDirectory = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("County/Maps"));
	IFileManager::Get().FindFilesRecursive(ProjectOwnedMaps, *CountyMapDirectory, TEXT("*.umap"), true, false);
	TestEqual(TEXT("County owns only the playable default and its one-time opening map"), ProjectOwnedMaps.Num(), 2);
	const bool bHasDrivingSandbox = ProjectOwnedMaps.ContainsByPredicate([](const FString& MapPath)
	{
		return MapPath.EndsWith(TEXT("Lvl_CountyDrivingSandbox.umap"));
	});
	const bool bHasOpeningMap = ProjectOwnedMaps.ContainsByPredicate([](const FString& MapPath)
	{
		return MapPath.EndsWith(TEXT("Lvl_OpeningCinematic.umap"));
	});
	TestTrue(TEXT("The county driving sandbox remains present as the playable map"), bHasDrivingSandbox);
	TestTrue(TEXT("The standalone opening cinematic map is present without replacing the county map"), bHasOpeningMap);

	AWorldSettings* WorldSettings = CountyMap->GetWorldSettings();
	if (!TestNotNull(TEXT("The sandbox has world settings"), WorldSettings))
	{
		return false;
	}

	UClass* CountyGameModeClass = WorldSettings->DefaultGameMode;
	if (!TestNotNull(TEXT("The sandbox selects its project-owned game mode"), CountyGameModeClass))
	{
		return false;
	}
	TestTrue(TEXT("The map uses a project-owned game mode"),
		CountyGameModeClass->GetPathName().StartsWith(TEXT("/Game/County/Blueprints/")));

	AGameModeBase* GameModeDefaults = Cast<AGameModeBase>(CountyGameModeClass->GetDefaultObject());
	if (!TestNotNull(TEXT("The project-owned game mode defaults are available"), GameModeDefaults))
	{
		return false;
	}
	TestTrue(TEXT("The project-owned game mode spawns the project-owned starter car"),
		GameModeDefaults->DefaultPawnClass &&
		GameModeDefaults->DefaultPawnClass->GetPathName().StartsWith(TEXT("/Game/County/Vehicles/")));
	TestTrue(TEXT("The project-owned game mode selects the project-owned controller"),
		GameModeDefaults->PlayerControllerClass &&
		GameModeDefaults->PlayerControllerClass->GetPathName().StartsWith(TEXT("/Game/County/Blueprints/")));
	const ATP_VehicleAdvGameMode* CountyVehicleGameMode = Cast<ATP_VehicleAdvGameMode>(GameModeDefaults);
	TestNotNull(TEXT("The sandbox uses the shared vehicle-aware GameMode"), CountyVehicleGameMode);
	if (CountyVehicleGameMode)
	{
		TestTrue(TEXT("The GameMode configures the cargo van as its second available vehicle"),
			CountyVehicleGameMode->GetAdditionalVehiclePawnClass() == ACountyCargoVanPawn::StaticClass());
		const FVector SecondVehicleOffset = CountyVehicleGameMode->GetAdditionalVehicleLocalOffset();
		TestTrue(TEXT("The second vehicle has lateral clearance so its cabin and driver seat do not overlap the starter car"),
			FMath::IsNearlyZero(SecondVehicleOffset.X) && SecondVehicleOffset.Y >= 700.0f && FMath::IsNearlyZero(SecondVehicleOffset.Z));
	}

	UClass* VehicleClass = LoadClass<ATP_VehicleAdvPawn>(nullptr,
		TEXT("/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C"));
	if (!TestNotNull(TEXT("The project-owned vehicle class is loadable from the sandbox"), VehicleClass))
	{
		return false;
	}

	const ATP_VehicleAdvPawn* VehicleDefaults = Cast<ATP_VehicleAdvPawn>(VehicleClass->GetDefaultObject());
	TestNotNull(TEXT("The project-owned vehicle has a cockpit camera"),
		VehicleDefaults ? VehicleDefaults->GetFollowCamera() : nullptr);
	TestNotNull(TEXT("The project-owned vehicle has an independent chase camera"),
		VehicleDefaults ? VehicleDefaults->GetBackCamera() : nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyCargoVanModelTest,
	"EnterpriseCounty.Vehicle.CargoVanModelAndChaosConfiguration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyCargoVanModelTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyCargoVanPawn* Van = World->SpawnActor<ACountyCargoVanPawn>(ACountyCargoVanPawn::StaticClass(),
		FVector(0.0f, 0.0f, 50000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The County cargo van model spawns"), Van))
	{
		return false;
	}
	Van->DispatchBeginPlay();

	TestNotNull(TEXT("The cargo van has a Chaos wheeled movement component"), Van->GetChaosVehicleMovement().Get());
	TestTrue(TEXT("The cargo van starts in park instead of rolling in neutral"), Van->GetChaosVehicleMovement()->IsParked());
	TestTrue(TEXT("The cargo van uses automatic forward gears"), Van->GetChaosVehicleMovement()->GetUseAutoGears());
	TestEqual(TEXT("The cargo van has six configured automatic forward gears"), Van->GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios.Num(), 6);
	TestTrue(TEXT("The cargo van uses the shared low-speed automatic reverse gear"),
		Van->GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios.Num() == 1 &&
		Van->GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios[0] >= 8.0f);
	float LargestVanWheelRadiusCm = 0.0f;
	const FVector VanMeshScale = Van->GetMesh()->GetComponentScale().GetAbs();
	const float VanWheelRadiusScale = FMath::Max3(VanMeshScale.X, VanMeshScale.Y, VanMeshScale.Z);
	for (const FChaosWheelSetup& WheelSetup : Van->GetChaosVehicleMovement()->WheelSetups)
	{
		if (WheelSetup.WheelClass)
		{
			LargestVanWheelRadiusCm = FMath::Max(LargestVanWheelRadiusCm,
				WheelSetup.WheelClass->GetDefaultObject<UChaosVehicleWheel>()->WheelRadius * VanWheelRadiusScale);
		}
	}
	if (LargestVanWheelRadiusCm > 0.0f && Van->GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios.Num() == 1)
	{
		const float VanReverseWheelRPM = Van->GetChaosVehicleMovement()->EngineSetup.MaxRPM /
			(Van->GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios[0] *
				Van->GetChaosVehicleMovement()->TransmissionSetup.FinalRatio);
		const float VanTheoreticalReverseMPH = VanReverseWheelRPM / 60.0f * 2.0f * PI * LargestVanWheelRadiusCm / 44.704f;
		TestTrue(FString::Printf(TEXT("Van redline-limited reverse speed is at most 20 mph (%.1f mph)"), VanTheoreticalReverseMPH),
			VanTheoreticalReverseMPH <= 20.0f);
	}
	TestTrue(TEXT("The van shifts below its 4200 RPM redline"),
		Van->GetChaosVehicleMovement()->TransmissionSetup.ChangeUpRPM < Van->GetChaosVehicleMovement()->EngineSetup.MaxRPM);
	TestTrue(TEXT("The van automatic transmission is calibrated to the 150 mph target"), FMath::IsNearlyEqual(Van->GetTargetTopSpeedMPH(), 150.0f));
	TestTrue(TEXT("The cargo van has a populated engine torque curve so Chaos mechanical simulation stays enabled"),
		Van->GetChaosVehicleMovement()->EngineSetup.TorqueCurve.GetRichCurveConst() &&
		!Van->GetChaosVehicleMovement()->EngineSetup.TorqueCurve.GetRichCurveConst()->IsEmpty());
	TestNotNull(TEXT("The cargo van has the shared reusable driver seat component"), Van->GetDriverSeat());
	const FCountyVehicleCockpitLayout VanContractLayout = CountyGameplayContracts::Vehicle::GetCockpitLayout(Van);
	TestTrue(TEXT("The van interface returns its exact seat component cockpit profile"),
		VanContractLayout.DriverSeatTransform.Equals(Van->GetDriverSeat()->CockpitLayout.DriverSeatTransform) &&
		VanContractLayout.DriverExitTransforms.Num() == 2 &&
		VanContractLayout.SteeringWheelOutsideDiameterCm == Van->GetDriverSeat()->CockpitLayout.SteeringWheelOutsideDiameterCm &&
		VanContractLayout.LeftPedalContact.Equals(Van->GetDriverSeat()->CockpitLayout.LeftPedalContact) &&
		VanContractLayout.CabinMinimum.Equals(Van->GetDriverSeat()->CockpitLayout.CabinMinimum) &&
		VanContractLayout.CabinMaximum.Equals(Van->GetDriverSeat()->CockpitLayout.CabinMaximum));
	FCountyCharacterVehicleFitMetrics SmallVanDriver;
	SmallVanDriver.StandingHeightCm = 155.0f;
	SmallVanDriver.SeatedHeadAbovePelvisCm = 74.0f;
	SmallVanDriver.ShoulderAbovePelvisCm = 45.0f;
	SmallVanDriver.ShoulderWidthCm = 39.0f;
	SmallVanDriver.HipWidthCm = 36.0f;
	SmallVanDriver.UpperArmLengthCm = 29.0f;
	SmallVanDriver.ForearmLengthCm = 24.0f;
	SmallVanDriver.ThighLengthCm = 38.0f;
	SmallVanDriver.LowerLegLengthCm = 38.0f;
	SmallVanDriver.FootLengthCm = 23.0f;
	FCountyCharacterVehicleFitMetrics LargeVanDriver;
	LargeVanDriver.StandingHeightCm = 195.0f;
	LargeVanDriver.SeatedHeadAbovePelvisCm = 94.0f;
	LargeVanDriver.ShoulderAbovePelvisCm = 57.0f;
	LargeVanDriver.ShoulderWidthCm = 58.0f;
	LargeVanDriver.HipWidthCm = 52.0f;
	LargeVanDriver.UpperArmLengthCm = 36.0f;
	LargeVanDriver.ForearmLengthCm = 30.0f;
	LargeVanDriver.ThighLengthCm = 48.0f;
	LargeVanDriver.LowerLegLengthCm = 48.0f;
	LargeVanDriver.FootLengthCm = 29.0f;
	TestTrue(TEXT("The van fit screen accepts the lower supported adult profile"),
		VanContractLayout.EvaluateFit(SmallVanDriver).IsCompatible());
	TestTrue(TEXT("The van fit screen accepts the upper supported adult profile"),
		VanContractLayout.EvaluateFit(LargeVanDriver).IsCompatible());
	TestFalse(TEXT("The cargo van physics mesh stays hidden behind its own rendered body"), Van->GetMesh()->IsVisible());
	TestEqual(TEXT("The cargo van retains four configured Chaos wheel setups"), Van->GetChaosVehicleMovement()->WheelSetups.Num(), 4);
	TArray<UStaticMeshComponent*> StaticParts;
	Van->GetComponents<UStaticMeshComponent>(StaticParts);
	TestTrue(TEXT("The cargo van uses the imported cab, body, glazing, wheel and trim assemblies"), StaticParts.Num() >= 12);
	const UStaticMeshComponent* VanBody = nullptr;
	const UStaticMeshComponent* VanInterior = nullptr;
	const UStaticMeshComponent* DriverSideGlass = nullptr;
	const UStaticMeshComponent* VanSteeringWheelMesh = nullptr;
	const UStaticMeshComponent* VanFrontLeftWheel = nullptr;
	for (const UStaticMeshComponent* Part : StaticParts)
	{
		if (Part->GetFName() == FName(TEXT("VanBody"))) { VanBody = Part; }
		if (Part->GetFName() == FName(TEXT("VanInterior"))) { VanInterior = Part; }
		if (Part->GetFName() == FName(TEXT("VanDriverSideGlass"))) { DriverSideGlass = Part; }
		if (Part->GetFName() == FName(TEXT("VanSteeringWheelMesh"))) { VanSteeringWheelMesh = Part; }
		if (Part->GetFName() == FName(TEXT("VanWheelVisual_FL"))) { VanFrontLeftWheel = Part; }
	}
	TestNotNull(TEXT("The van renders the licensed body source mesh"), VanBody);
	TestNotNull(TEXT("The van uses a modeled cabin interior rather than a hollow box"), VanInterior);
	TestNotNull(TEXT("The driver-side window is a separate source mesh"), DriverSideGlass);
	TestNotNull(TEXT("The van uses its own scaled steering-wheel mesh"), VanSteeringWheelMesh);
	TestNotNull(TEXT("The van uses its imported front tire on the Chaos wheel bone"), VanFrontLeftWheel);
	if (VanBody && VanBody->GetStaticMesh())
	{
		const FVector BodySize = VanBody->GetStaticMesh()->GetBoundingBox().GetSize();
		TestTrue(FString::Printf(TEXT("The imported body preserves full-van length and adult cabin height (%.0f x %.0f x %.0f cm)"),
			BodySize.X, BodySize.Y, BodySize.Z), BodySize.Y > 550.0f && BodySize.Z > 200.0f);
	}
	TestTrue(TEXT("The driver's side glass is fitted over the seated head line"), DriverSideGlass &&
		DriverSideGlass->GetStaticMesh() && DriverSideGlass->GetStaticMesh()->GetBoundingBox().GetSize().Y > 80.0f);
	TestTrue(TEXT("The imported driver wheel is attached to the shared model-space pivot"),
		Van->GetDriverSteeringWheelComponent() && Van->GetDriverSteeringWheelComponent() != Van->GetSteeringWheelVisual() &&
		FVector::Distance(Van->GetDriverSteeringWheelComponent()->GetRelativeLocation(), FVector(150.0f, -48.0f, 130.0f)) < 1.0f);
	if (VanSteeringWheelMesh && VanSteeringWheelMesh->GetStaticMesh())
	{
		const FVector MeshSize = VanSteeringWheelMesh->GetStaticMesh()->GetBoundingBox().GetSize();
		const float RenderedDiameter = FMath::Max3(MeshSize.X, MeshSize.Y, MeshSize.Z) * VanSteeringWheelMesh->GetRelativeScale3D().GetMax();
		TestTrue(FString::Printf(TEXT("Imported cargo-van steering wheel fits the 26 cm target (%.1f cm)"), RenderedDiameter),
			RenderedDiameter >= 25.5f && RenderedDiameter <= 26.5f);
	}
	TestTrue(TEXT("The van positions its driver seat for the larger cabin"), Van->GetDriverSeat()->CockpitLayout.DriverSeatTransform.GetLocation().X > 100.0f);
	TestTrue(TEXT("The van keeps enough shoulder-to-wheel space for the shared reach constraint"),
		Van->GetDriverSeat()->CockpitLayout.SteeringWheelTransform.GetLocation().X -
			Van->GetDriverSeat()->CockpitLayout.DriverSeatTransform.GetLocation().X >= 40.0f);
	const FVector VanCockpitCameraLocation = Van->GetFrontSpringArm()->GetRelativeLocation();
	TestTrue(TEXT("The van's cockpit camera clears the driver's head and stays behind the steering wheel"),
		FMath::IsNearlyEqual(VanCockpitCameraLocation.X,
			Van->GetDriverSeat()->CockpitLayout.DriverSeatTransform.GetLocation().X, 1.0f) &&
		VanCockpitCameraLocation.X < Van->GetDriverSeat()->CockpitLayout.SteeringWheelTransform.GetLocation().X &&
		VanCockpitCameraLocation.Z > Van->GetDriverSeat()->CockpitLayout.DriverSeatTransform.GetLocation().Z + 90.0f);
	TestTrue(TEXT("The van places pedal targets inside its vehicle-local raised footwell"),
		Van->GetDriverSeat()->CockpitLayout.LeftPedalContact.Z >= Van->GetDriverSeat()->CockpitLayout.FootwellMinimum.Z &&
		Van->GetDriverSeat()->CockpitLayout.LeftPedalContact.Z <= Van->GetDriverSeat()->CockpitLayout.FootwellMaximum.Z);
	TestTrue(TEXT("The van footwell provides raised clearance for driver feet and bent knees"),
		Van->GetDriverSeat()->CockpitLayout.FootwellMaximum.X >= 250.0f &&
		Van->GetDriverSeat()->CockpitLayout.FootwellMaximum.Z >= 145.0f);
	TestNotNull(TEXT("The van configures its own seated base animation"), Van->GetDriverSeat()->SeatedDriverAnimation.Get());
	TestTrue(TEXT("The van configures its pelvis above the footwell and inside its cabin"),
		GetPelvisAnchorInCockpit(Van->GetDriverSeat()->CockpitLayout).Z > Van->GetDriverSeat()->CockpitLayout.FootwellMaximum.Z * 0.5f &&
		GetPelvisAnchorInCockpit(Van->GetDriverSeat()->CockpitLayout).Z < Van->GetDriverSeat()->CockpitLayout.CabinMaximum.Z);
	TestTrue(TEXT("The van pelvis gives the driver a raised, upright seated anchor"),
		GetPelvisAnchorInCockpit(Van->GetDriverSeat()->CockpitLayout).Z >= 110.0f);
	TestTrue(TEXT("The van stores pelvis contact relative to the seat cushion datum"),
		FVector::Distance(Van->GetDriverSeat()->CockpitLayout.PelvisContact, FVector(0.0f, 0.0f, 20.0f)) < 1.0f);
	TestTrue(TEXT("The van uses its own measured bent-knee profile"),
		FVector::Distance(Van->GetDriverSeat()->CockpitLayout.LeftPedalContact, FVector(170.0f, -65.0f, 70.0f)) < 1.0f &&
		FVector::Distance(Van->GetDriverSeat()->CockpitLayout.RightPedalContact, FVector(165.0f, -40.0f, 70.0f)) < 1.0f &&
		FVector::Distance(Van->GetDriverSeat()->CockpitLayout.LeftKneePole, FVector(150.0f, -58.0f, 103.0f)) < 1.0f &&
		FVector::Distance(Van->GetDriverSeat()->CockpitLayout.RightKneePole, FVector(140.0f, -48.0f, 103.0f)) < 1.0f);
	TestTrue(TEXT("The van foot targets stay close to the driver seat centerline"),
		FMath::Abs(Van->GetDriverSeat()->CockpitLayout.LeftPedalContact.Y -
			GetPelvisAnchorInCockpit(Van->GetDriverSeat()->CockpitLayout).Y) <= 15.0f &&
		FMath::Abs(Van->GetDriverSeat()->CockpitLayout.RightPedalContact.Y -
			GetPelvisAnchorInCockpit(Van->GetDriverSeat()->CockpitLayout).Y) <= 15.0f);
	TestFalse(TEXT("The van does not render a duplicate procedural steering wheel"), Van->GetSteeringWheelVisual()->IsVisible());

	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	ATP_ThirdPersonCharacter* Character = World->SpawnActor<ATP_ThirdPersonCharacter>(CharacterClass,
		FVector(400.0f, 0.0f, 50000.0f), FRotator::ZeroRotator, SpawnParameters);
	if (!TestNotNull(TEXT("The shared player character loads for the van seat test"), Character))
	{
		Van->Destroy();
		return false;
	}

	UVehicleSeatComponent* Seat = Van->GetDriverSeat();
	TestTrue(TEXT("The van implements the generic vehicle contract"),
		Van->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()));
	TestTrue(TEXT("The van screens the active character before attempting a seat transition"),
		Seat->EvaluateOccupantFit(Character).IsCompatible());
	const FCountyVehicleCockpitLayout ValidVanLayout = Seat->CockpitLayout;
	const bool bOriginalVanFootView = CountyGameplayContracts::Occupant::IsFirstPersonOnFoot(Character);
	const bool bOriginalVanMeshVisibility = Character->GetMesh()->IsVisible();
	USceneComponent* OriginalVanAttachParent = Character->GetRootComponent()->GetAttachParent();
	Seat->CockpitLayout.CabinMaximum.Z = GetPelvisAnchorInCockpit(Seat->CockpitLayout).Z + 20.0f;
	TestFalse(TEXT("An incompatible van rejects the seat attempt before changing the character"), Seat->TryEnter(Character));
	TestTrue(TEXT("Rejected van seating preserves attachment, visibility, and foot-camera preference"),
		Seat->GetOccupant() == nullptr && Character->GetRootComponent()->GetAttachParent() == OriginalVanAttachParent &&
		Character->GetMesh()->IsVisible() == bOriginalVanMeshVisibility &&
		CountyGameplayContracts::Occupant::IsFirstPersonOnFoot(Character) == bOriginalVanFootView);
	Seat->CockpitLayout = ValidVanLayout;
	TestNotNull(TEXT("The native van inherits the shared steering action"), Van->GetSteeringAction());
	TestNotNull(TEXT("The native van inherits the shared throttle action"), Van->GetThrottleAction());
	TestNotNull(TEXT("The native van inherits the shared brake/reverse action"), Van->GetBrakeAction());
	TestNotNull(TEXT("The native van inherits the shared mouse-look action"), Van->GetLookAroundAction());
	TestTrue(TEXT("The shared seat component attaches the player to the van"), Seat->TryEnter(Character));
	TestTrue(TEXT("The van occupant attaches to the declared cockpit frame"),
		Character->GetRootComponent()->GetAttachParent() == CountyGameplayContracts::Vehicle::GetCockpitFrame(Van));
	TestTrue(TEXT("The seated van driver actor faces the vehicle's forward direction"),
		FVector::DotProduct(Character->GetActorForwardVector(), Van->GetMesh()->GetForwardVector()) > 0.98f);
	TestTrue(TEXT("Quinn's mesh-local +Y facing axis points through the van windshield"),
		FVector::DotProduct(Character->GetMesh()->GetRightVector(), Van->GetMesh()->GetForwardVector()) > 0.98f);
	TestTrue(TEXT("Van cockpit framing keeps the wheel ahead and below the camera"),
		Van->GetFrontSpringArm()->GetRelativeLocation().X < Van->GetDriverSteeringWheelComponent()->GetRelativeLocation().X &&
		Van->GetFrontSpringArm()->GetRelativeLocation().Z > Van->GetDriverSteeringWheelComponent()->GetRelativeLocation().Z &&
		Van->GetFrontSpringArm()->GetRelativeRotation().Pitch >= -40.0f &&
		Van->GetFrontSpringArm()->GetRelativeRotation().Pitch <= -30.0f);
	Seat->UpdateDriverPose();
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	USkeletalMeshComponent* AnimationSource = Seat->GetDriverAnimationSourceMesh();
	UCountyCharacterAppearanceComponent* Appearance = Character->GetAppearanceComponent();
	TestNotNull(TEXT("The cargo van displays the seated driver pose"), DriverPose);
	TestTrue(TEXT("The van retargets its appearance body from the active seated source"), Appearance &&
		Appearance->IsVehiclePosePresentationActive() && Appearance->GetVehiclePoseSource() == AnimationSource &&
		Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsVisible() &&
		DriverPose && !DriverPose->IsVisible());
	TestTrue(TEXT("The cargo van evaluates the same configured seated sequence on the shared skeleton"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && AnimationSource->GetSingleNodeInstance()->GetCurrentAsset() == Seat->SeatedDriverAnimation);
	TestTrue(TEXT("The cargo van uses the same frozen base pose to prevent driver twitch"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && !AnimationSource->GetSingleNodeInstance()->IsPlaying() &&
		FMath::IsNearlyZero(AnimationSource->GetSingleNodeInstance()->GetPlayRate()));
	if (DriverPose)
	{
		const FVector PelvisInVehicle = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), Seat->PelvisBoneName);
		TestTrue(TEXT("Van-specific seat configuration anchors the pelvis on its cushion"),
			FVector::Distance(PelvisInVehicle, GetPelvisAnchorInCockpit(Seat->CockpitLayout,
				Seat->CockpitLayout.CurrentSeatAdjustment)) < 3.0f);
		if (DriverSideGlass && DriverSideGlass->GetStaticMesh())
		{
			const FVector HeadInVehicle = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("head"));
			const FBox GlassBox = DriverSideGlass->GetStaticMesh()->GetBoundingBox().TransformBy(DriverSideGlass->GetRelativeTransform());
			TestTrue(TEXT("The driver's measured head position falls within the imported side-window opening"),
				HeadInVehicle.X >= GlassBox.Min.X && HeadInVehicle.X <= GlassBox.Max.X &&
				HeadInVehicle.Z >= GlassBox.Min.Z && HeadInVehicle.Z <= GlassBox.Max.Z);
			TestTrue(FString::Printf(TEXT("The retargeted driver pose keeps at least 62 cm from pelvis to crown (measured %.1f cm)"),
				HeadInVehicle.Z - PelvisInVehicle.Z), HeadInVehicle.Z - PelvisInVehicle.Z >= 62.0f);
		}
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_r"));
		const FVector LeftKnee = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("calf_l"));
		const FVector RightKnee = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("calf_r"));
		const FVector LeftPedalTarget = (Seat->CockpitLayout.LeftPedalContact + Seat->CockpitLayout.CurrentPedalAdjustment)
			.ComponentMax(Seat->CockpitLayout.FootwellMinimum).ComponentMin(Seat->CockpitLayout.FootwellMaximum);
		const FVector RightPedalTarget = (Seat->CockpitLayout.RightPedalContact + Seat->CockpitLayout.CurrentPedalAdjustment)
			.ComponentMax(Seat->CockpitLayout.FootwellMinimum).ComponentMin(Seat->CockpitLayout.FootwellMaximum);
		TestTrue(TEXT("Van driver left foot reaches its fit-adjusted pedal target inside the cabin"),
			FVector::Distance(LeftFoot, LeftPedalTarget) < 4.0f);
		TestTrue(TEXT("Van driver right foot reaches its fit-adjusted pedal target inside the cabin"),
			FVector::Distance(RightFoot, RightPedalTarget) < 4.0f);
		TestTrue(TEXT("Both van feet stay inside the raised model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->CockpitLayout.FootwellMinimum, Seat->CockpitLayout.FootwellMaximum) &&
			IsInsideVehicleBounds(RightFoot, Seat->CockpitLayout.FootwellMinimum, Seat->CockpitLayout.FootwellMaximum));
		const float VanKneeYMinimum = FMath::Min(LeftPedalTarget.Y, PelvisInVehicle.Y) - 3.0f;
		const float VanKneeYMaximum = FMath::Max(LeftPedalTarget.Y, PelvisInVehicle.Y) + 3.0f;
		TestTrue(FString::Printf(TEXT("Van left knee stays between the seat and pedal path (Y %.1f cm)"), LeftKnee.Y),
			LeftKnee.Y >= VanKneeYMinimum && LeftKnee.Y <= VanKneeYMaximum);
		TestTrue(FString::Printf(TEXT("Van knees remain near pelvis and pedal height (L %s R %s pelvis %s feet %s/%s)"),
			*LeftKnee.ToCompactString(), *RightKnee.ToCompactString(), *PelvisInVehicle.ToCompactString(),
			*LeftFoot.ToCompactString(), *RightFoot.ToCompactString()),
			LeftKnee.Z <= PelvisInVehicle.Z + 8.0f && RightKnee.Z <= PelvisInVehicle.Z + 8.0f &&
			LeftKnee.Z >= LeftFoot.Z - 10.0f && RightKnee.Z >= RightFoot.Z - 10.0f);
		const FVector LeftThigh = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("thigh_l"));
		const FVector RightThigh = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("thigh_r"));
		const float LeftKneeAngle = GetJointAngleDegrees(LeftThigh, LeftKnee, LeftFoot);
		const float RightKneeAngle = GetJointAngleDegrees(RightThigh, RightKnee, RightFoot);
		TestTrue(FString::Printf(TEXT("Van seated knee angles are naturally bent (left %.1f, right %.1f degrees)"),
			LeftKneeAngle, RightKneeAngle),
			LeftKneeAngle >= 85.0f && LeftKneeAngle <= 140.0f &&
			RightKneeAngle >= 85.0f && RightKneeAngle <= 140.0f);
		TestTrue(TEXT("Both van hands stay on their wheel contacts before steering"),
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);
		TestTrue(TEXT("Van leg and arm contacts are reachable without stretching"), Seat->bDriverPoseTargetsReachable);
		for (const FName LegBone : {FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")),
			FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r"))})
		{
			TestTrue(FString::Printf(TEXT("Van %s remains inside the lower-cabin envelope"), *LegBone.ToString()),
				IsInsideVehicleBounds(GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), LegBone),
					Seat->CockpitLayout.DriverLegsMinimum, Seat->CockpitLayout.DriverLegsMaximum));
		}
		const FVector LeftHandAtCenter = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_l"));
		const FVector RightHandAtCenter = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_r"));
		const FQuat VanWheelRotationBeforeSteer = Van->GetDriverSteeringWheelComponent()->GetRelativeRotation().Quaternion();
		Van->DoSteering(0.5f);
		for (int32 Frame = 0; Frame < 20; ++Frame)
		{
			Van->Tick(0.016f);
			Seat->UpdateDriverPose();
		}
		const FVector LeftHandWhileSteeringInVehicle = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_l"));
		const FVector RightHandWhileSteeringInVehicle = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_r"));
		const FQuat VanWheelSteeringDelta = VanWheelRotationBeforeSteer.Inverse() *
			Van->GetDriverSteeringWheelComponent()->GetRelativeRotation().Quaternion();
		FVector VanWheelRotationAxis = FVector::ZeroVector;
		float VanWheelAngleRadians = 0.0f;
		VanWheelSteeringDelta.ToAxisAndAngle(VanWheelRotationAxis, VanWheelAngleRadians);
		const float VanSignedWheelAngle = FMath::RadiansToDegrees(VanWheelAngleRadians) *
			FVector::DotProduct(VanWheelRotationAxis, Van->GetDriverSteeringWheelRotationAxisLocal());
		const FVector VanWheelAxisWorld = Van->GetDriverSteeringWheelComponent()->GetComponentTransform()
			.TransformVectorNoScale(Van->GetDriverSteeringWheelRotationAxisLocal()).GetSafeNormal();
		TestTrue(TEXT("Positive right steering turns the van wheel clockwise from its driver's view"),
			VanSignedWheelAngle * FVector::DotProduct(VanWheelAxisWorld, Van->GetMesh()->GetForwardVector()) < 0.0f);
		TestTrue(TEXT("A moderate right turn lifts the van driver's left hand"),
			LeftHandWhileSteeringInVehicle.Z > LeftHandAtCenter.Z + 2.0f);
		TestTrue(TEXT("Right steering lowers the van driver's right hand"),
			RightHandWhileSteeringInVehicle.Z < RightHandAtCenter.Z - 2.0f);
		TestTrue(TEXT("Van driver's hand follows its own steering wheel in the same steering direction"),
			FVector::Distance(LeftHandAtCenter, LeftHandWhileSteeringInVehicle) > 1.0f);
		TestTrue(TEXT("Van driver's hand moves smoothly with wheel steering"),
			FVector::Distance(LeftHandAtCenter, LeftHandWhileSteeringInVehicle) < 26.0f);
		TestTrue(TEXT("Both van hands remain on their wheel contacts while steering"),
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);

		Van->DoSteering(-0.5f);
		FVector PreviousLeftHand = LeftHandWhileSteeringInVehicle;
		FVector PreviousRightHand = RightHandWhileSteeringInVehicle;
		float MaximumLeftHandStep = 0.0f;
		float MaximumRightHandStep = 0.0f;
		for (int32 Frame = 0; Frame < 40; ++Frame)
		{
			Van->Tick(0.016f);
			Seat->UpdateDriverPose();
			const FVector LeftHandNow = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_l"));
			const FVector RightHandNow = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_r"));
			MaximumLeftHandStep = FMath::Max(MaximumLeftHandStep, FVector::Distance(PreviousLeftHand, LeftHandNow));
			MaximumRightHandStep = FMath::Max(MaximumRightHandStep, FVector::Distance(PreviousRightHand, RightHandNow));
			PreviousLeftHand = LeftHandNow;
			PreviousRightHand = RightHandNow;
		}
		const FVector LeftHandWhileTurningLeft = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_l"));
		const FVector RightHandWhileTurningLeft = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("hand_r"));
		TestTrue(TEXT("Left steering lowers the van driver's left hand along the wheel rim"),
			LeftHandWhileTurningLeft.Z < LeftHandAtCenter.Z - 2.0f);
		TestTrue(TEXT("Left steering raises the van driver's right hand along the wheel rim"),
			RightHandWhileTurningLeft.Z > RightHandAtCenter.Z + 2.0f);
		TestTrue(FString::Printf(TEXT("The van driver's hands follow the left-turn wheel arc smoothly (max steps %.2f/%.2f cm)"),
			MaximumLeftHandStep, MaximumRightHandStep),
			MaximumLeftHandStep < 4.0f && MaximumRightHandStep < 4.0f);
		const FQuat VanLeftWheelSteeringDelta = VanWheelRotationBeforeSteer.Inverse() *
			Van->GetDriverSteeringWheelComponent()->GetRelativeRotation().Quaternion();
		FVector VanLeftWheelRotationAxis = FVector::ZeroVector;
		float VanLeftWheelAngleRadians = 0.0f;
		VanLeftWheelSteeringDelta.ToAxisAndAngle(VanLeftWheelRotationAxis, VanLeftWheelAngleRadians);
		const float VanLeftSignedWheelAngle = FMath::RadiansToDegrees(VanLeftWheelAngleRadians) *
			FVector::DotProduct(VanLeftWheelRotationAxis, Van->GetDriverSteeringWheelRotationAxisLocal());
		const FVector VanLeftWheelAxisWorld = Van->GetDriverSteeringWheelComponent()->GetComponentTransform()
			.TransformVectorNoScale(Van->GetDriverSteeringWheelRotationAxisLocal()).GetSafeNormal();
		TestTrue(TEXT("Negative left steering rotates the van wheel counterclockwise from the driver's view"),
			VanLeftSignedWheelAngle * FVector::DotProduct(VanLeftWheelAxisWorld, Van->GetMesh()->GetForwardVector()) > 0.0f);
		TestTrue(TEXT("Both van hands remain on their wheel contacts after changing from right to left steering"),
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_l"), Seat->CockpitLayout.LeftHandContact) < 3.0f &&
			GetHandContactErrorCm(DriverPose, Van->GetDriverSteeringWheelComponent(), TEXT("hand_r"), Seat->CockpitLayout.RightHandContact) < 3.0f);
	}
	const FVector ExpectedVanDriverExit = GetAuthoredExitProbe(Van, Character, Seat, 0);
	TestTrue(TEXT("The driver can exit the stopped cargo van"), Seat->TryExit(Character));
	TestTrue(TEXT("The van exits at its authored door anchor instead of using the full body bounds"),
		FVector::Distance(Character->GetActorLocation(), ExpectedVanDriverExit) < 5.0f);
	TestTrue(TEXT("Leaving the van restores the appearance to its walking animation source"), Appearance &&
		!Appearance->IsVehiclePosePresentationActive() && Appearance->GetVehiclePoseSource() == nullptr &&
		Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsVisible());
	Van->RequestSafeDriverExitStop_Implementation();
	Van->DoBrake(1.0f);
	TestFalse(TEXT("The van egress stop cannot select reverse while waiting to exit"), Van->GetChaosVehicleMovement()->bReverseAsBrake);
	TestTrue(TEXT("The van egress stop holds the service brake without throttle"),
		FMath::IsNearlyEqual(Van->GetChaosVehicleMovement()->GetBrakeInput(), 1.0f) &&
		FMath::IsNearlyZero(Van->GetChaosVehicleMovement()->GetThrottleInput()));
	Van->SecureAfterDriverExit();
	TestTrue(TEXT("The cargo van remains secured after driver exit"), Van->GetChaosVehicleMovement()->IsParked() &&
		Van->GetChaosVehicleMovement()->GetHandbrakeInput() &&
		Van->GetChaosVehicleMovement()->bReverseAsBrake &&
		FMath::IsNearlyEqual(Van->GetChaosVehicleMovement()->GetBrakeInput(), 1.0f) &&
		FMath::IsNearlyZero(Van->GetChaosVehicleMovement()->GetThrottleInput()));
	Character->Destroy();

	Van->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyFootCameraTest,
	"EnterpriseCounty.Player.OnFootFirstThirdPersonToggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyFootCameraTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("The editor world is available"), World))
	{
		return false;
	}

	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (!TestNotNull(TEXT("The on-foot character Blueprint is available"), CharacterClass))
	{
		return false;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.ObjectFlags |= RF_Transient;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATP_ThirdPersonCharacter* Character = World->SpawnActor<ATP_ThirdPersonCharacter>(
		CharacterClass,
		FVector(0.0f, 0.0f, 52000.0f),
		FRotator::ZeroRotator,
		SpawnParameters);
	if (!TestNotNull(TEXT("The on-foot character Blueprint spawns"), Character))
	{
		return false;
	}

	Character->SetFootCameraMode(true, false);
	TestTrue(TEXT("First-person view activates the head camera"), Character->GetFirstPersonCamera()->IsActive());
	TestFalse(TEXT("First-person view deactivates the follow camera"), Character->GetFollowCamera()->IsActive());
	TestTrue(TEXT("First-person body rotation follows the view yaw"), Character->bUseControllerRotationYaw);
	TestFalse(TEXT("First-person movement does not turn the body away from the view"),
		Character->GetCharacterMovement()->bOrientRotationToMovement);
	Character->ApplyCombatRotationPolicy(true);
	TestTrue(TEXT("First-person aiming keeps the arms aligned to the controller yaw"), Character->bUseControllerRotationYaw);
	UCountyCharacterAppearanceComponent* Appearance = Character->GetAppearanceComponent();
	TestNotNull(TEXT("The player character owns the reusable appearance component"), Appearance);
	if (Appearance)
	{
		UClass* OriginalAnimationClass = Character->GetMesh()->GetAnimClass();
		TestTrue(TEXT("Applying the male body, face morphs and afro succeeds"), Appearance->ApplyPresetIndices(0, 3, 1, false));
		TestNotNull(TEXT("A separate retargeted presentation body is created"), Appearance->GetPresentationMesh());
		TestNotNull(TEXT("The selected hairstyle is a separate skinned component"), Appearance->GetHairMesh());
		TestFalse(TEXT("First-person owner view keeps the retargeted arms visible for weapon IK"),
			Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->bOwnerNoSee);
		TestTrue(TEXT("First-person camera is forward of the chest and above the capsule center"),
			Character->GetFirstPersonCamera()->GetRelativeLocation().X > 0.0f
				&& Character->GetFirstPersonCamera()->GetRelativeLocation().Z > 64.0f);
		TestTrue(TEXT("First-person owner view hides the head inside the camera"),
			Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsBoneHiddenByName(TEXT("head")));
		TestTrue(TEXT("First-person owner view also hides the selected hair mesh"),
			Appearance->GetHairMesh() && Appearance->GetHairMesh()->bOwnerNoSee);
		if (Appearance->GetPresentationMesh())
		{
			TestEqual(TEXT("The male body uses the MakeHuman shape mesh"),
				Appearance->GetPresentationMesh()->GetSkeletalMeshAsset()->GetName(), FString(TEXT("SK_CountyHuman")));
			TestTrue(TEXT("The appearance mesh runs the runtime retarget instance"),
				Appearance->GetPresentationMesh()->GetAnimInstance() != nullptr);
			TestEqual(TEXT("The source animation Blueprint remains intact"), Character->GetMesh()->GetAnimClass(), OriginalAnimationClass);
			TestTrue(TEXT("The source mesh remains available as the hidden animation driver"), Character->GetMesh()->bHiddenInGame);
		}
		TestEqual(TEXT("Male body selection keeps a stable ID"), Appearance->GetBodyPresetId(), FName(TEXT("county.body.male")));
		TestEqual(TEXT("Face selection keeps a stable ID"), Appearance->GetFacePresetId(), FName(TEXT("county.face.angular")));
		TestEqual(TEXT("Hair selection keeps a stable ID"), Appearance->GetHairStyleId(), FName(TEXT("county.hair.afro01")));
		TestTrue(TEXT("All wardrobe categories can be changed together"), Appearance->ApplyCustomizationIndices(0, 3, 1, 4, 3, 2, 5, false));
		TestEqual(TEXT("Polo shirt choice persists in the live profile"), Appearance->GetShirtStyleIndex(), 4);
		TestEqual(TEXT("Wool trousers choice persists in the live profile"), Appearance->GetPantsStyleIndex(), 3);
		TestEqual(TEXT("T-bar shoes choice persists in the live profile"), Appearance->GetShoesStyleIndex(), 2);
		TestEqual(TEXT("Baseball cap choice persists in the live profile"), Appearance->GetHatStyleIndex(), 5);
		TestTrue(TEXT("Applying the female shape and bald option succeeds"), Appearance->ApplyPresetIndices(1, 8, 0, false));
		TestEqual(TEXT("Female body selection keeps a stable ID"), Appearance->GetBodyPresetId(), FName(TEXT("county.body.female")));
		TestEqual(TEXT("Female face morphology is selected"), Appearance->GetFacePresetId(), FName(TEXT("county.face.high_cheekbones")));
		TestEqual(TEXT("Bald option disables the hair mesh"), Appearance->GetHairStyleId(), FName(TEXT("county.hair.none")));
		TestEqual(TEXT("Changing the body preset retains the selected shirt"), Appearance->GetShirtStyleIndex(), 4);
		TestEqual(TEXT("Changing the body preset retains the selected pants"), Appearance->GetPantsStyleIndex(), 3);
		TestEqual(TEXT("Changing the body preset retains the selected shoes"), Appearance->GetShoesStyleIndex(), 2);
		TestEqual(TEXT("Changing the body preset retains the selected hat"), Appearance->GetHatStyleIndex(), 5);
		TestTrue(TEXT("Appearance selection does not change first-person camera preference"), Character->IsFirstPersonView());

		const auto ApplyOutfit = [Appearance](const ECountyCharacterOutfitPreset Outfit)
		{
			return Appearance->ApplyCustomizationIndices(
				Appearance->GetBodyPresetIndex(), Appearance->GetFacePresetIndex(), Appearance->GetHairStyleIndex(),
				Appearance->GetShirtStyleIndex(), Appearance->GetPantsStyleIndex(), Appearance->GetShoesStyleIndex(),
				Appearance->GetHatStyleIndex(), false, static_cast<int32>(Outfit));
		};
		TestTrue(TEXT("Police uniform applies"), ApplyOutfit(ECountyCharacterOutfitPreset::PoliceOfficer));
		TestEqual(TEXT("Police uniform selects a button-up and cap"), Appearance->GetShirtStyleIndex(), 1);
		TestEqual(TEXT("Police uniform selects cargo trousers and boots"), Appearance->GetPantsStyleIndex(), 2);
		TestEqual(TEXT("Police uniform selects the baseball cap"), Appearance->GetHatStyleIndex(), 5);
		TArray<USkeletalMeshComponent*> SkinnedComponents;
		Character->GetComponents(SkinnedComponents);
		USkeletalMeshComponent* ShirtMesh = nullptr;
		USkeletalMeshComponent* HatMesh = nullptr;
		for (USkeletalMeshComponent* Component : SkinnedComponents)
		{
			if (Component && Component->GetFName() == TEXT("CountyAppearanceShirt"))
			{
				ShirtMesh = Component;
			}
			else if (Component && Component->GetFName() == TEXT("CountyAppearanceHat"))
			{
				HatMesh = Component;
			}
		}
		TestNotNull(TEXT("The selected shirt has a live clothing component"), ShirtMesh);
		TestNotNull(TEXT("Occupation outfits have a live hat component"), HatMesh);
		if (HatMesh)
		{
			TestNotNull(TEXT("Police uniform loads the baseball-cap mesh"), HatMesh->GetSkeletalMeshAsset());
			TestTrue(TEXT("Police baseball cap is visible on the character"), HatMesh->IsVisible());
		}
		if (ShirtMesh)
		{
			USkeletalMesh* PoliceUniform = ShirtMesh->GetSkeletalMeshAsset();
			TestNotNull(TEXT("Police outfit loads the authored uniform garment"), PoliceUniform);
			if (PoliceUniform)
			{
				TestEqual(TEXT("Police outfit renders the authored uniform garment"), PoliceUniform->GetName(), FString(TEXT("SK_CountyPoliceUniformShirt")));
				for (const TCHAR* MorphName : {TEXT("gender_male"), TEXT("gender_female"), TEXT("height_short"),
					TEXT("height_tall"), TEXT("weight_min"), TEXT("weight_max"), TEXT("muscle_min"), TEXT("muscle_max")})
				{
					TestNotNull(*FString::Printf(TEXT("Police uniform supports body-fit morph %s"), MorphName),
						PoliceUniform->FindMorphTarget(MorphName));
				}
			}
			TestTrue(TEXT("Police uniform follows the live character animation pose"), ShirtMesh->LeaderPoseComponent.Get() == Appearance->GetPresentationMesh());
			UMaterialInstanceDynamic* UniformMaterial = Cast<UMaterialInstanceDynamic>(ShirtMesh->GetMaterial(0));
			TestNotNull(TEXT("Occupation clothing uses a tinted dynamic material"), UniformMaterial);
			if (UniformMaterial)
			{
				const FLinearColor PoliceShirtColor = UniformMaterial->K2_GetVectorParameterValue(TEXT("BaseColorFactor"));
				TestTrue(TEXT("Police shirt reads navy in the uniform palette"), PoliceShirtColor.B > PoliceShirtColor.R * 3.0f);
			}
		}
		TestTrue(TEXT("Paramedic uniform applies"), ApplyOutfit(ECountyCharacterOutfitPreset::Paramedic));
		TestEqual(TEXT("Paramedic uniform selects the polo shirt"), Appearance->GetShirtStyleIndex(), 4);
		TestEqual(TEXT("Paramedic uniform selects the bright baseball cap"), Appearance->GetHatStyleIndex(), 5);
		if (HatMesh)
		{
			TestNotNull(TEXT("Paramedic uniform loads its baseball-cap mesh"), HatMesh->GetSkeletalMeshAsset());
			TestTrue(TEXT("Paramedic baseball cap is visible on the character"), HatMesh->IsVisible());
		}
		if (ShirtMesh)
		{
			USkeletalMesh* ParamedicPolo = ShirtMesh->GetSkeletalMeshAsset();
			TestNotNull(TEXT("Paramedic outfit loads the authored medic polo"), ParamedicPolo);
			if (ParamedicPolo)
			{
				TestEqual(TEXT("Paramedic outfit renders the authored medic polo"), ParamedicPolo->GetName(), FString(TEXT("SK_CountyParamedicUniformPolo")));
			}
			TestTrue(TEXT("Paramedic polo follows the animated character mesh"), ShirtMesh->LeaderPoseComponent.Get() == Appearance->GetPresentationMesh());
		}
		TestTrue(TEXT("Judge outfit applies"), ApplyOutfit(ECountyCharacterOutfitPreset::Judge));
		TestEqual(TEXT("Judge outfit keeps its compatible formal base garment"), Appearance->GetShirtStyleIndex(), 1);
		TestEqual(TEXT("Judge outfit selects formal wool trousers"), Appearance->GetPantsStyleIndex(), 3);
		if (ShirtMesh)
		{
			USkeletalMesh* JudgeRobe = ShirtMesh->GetSkeletalMeshAsset();
			TestNotNull(TEXT("Judge outfit loads the authored court robe"), JudgeRobe);
			if (JudgeRobe)
			{
				TestEqual(TEXT("Judge outfit renders the authored court robe"), JudgeRobe->GetName(), FString(TEXT("SK_CountyJudgeCourtRobe")));
			}
			TestTrue(TEXT("Judge robe follows the animated character mesh"), ShirtMesh->LeaderPoseComponent.Get() == Appearance->GetPresentationMesh());
		}
		if (HatMesh)
		{
			TestFalse(TEXT("Judge outfit clears the occupation cap"), HatMesh->IsVisible());
		}
		TestTrue(TEXT("Criminal outfit applies"), ApplyOutfit(ECountyCharacterOutfitPreset::Criminal));
		TestEqual(TEXT("Criminal outfit selects a hoodie and jeans"), Appearance->GetShirtStyleIndex(), 2);
		TestEqual(TEXT("Criminal outfit selects the knit cap"), Appearance->GetHatStyleIndex(), 3);
		if (ShirtMesh)
		{
			USkeletalMesh* CriminalHoodie = ShirtMesh->GetSkeletalMeshAsset();
			TestNotNull(TEXT("Criminal outfit loads the authored streetwear hoodie"), CriminalHoodie);
			if (CriminalHoodie)
			{
				TestEqual(TEXT("Criminal outfit renders the authored streetwear hoodie"), CriminalHoodie->GetName(), FString(TEXT("SK_CountyStreetwearHoodie")));
			}
			TestTrue(TEXT("Criminal hoodie follows the animated character mesh"), ShirtMesh->LeaderPoseComponent.Get() == Appearance->GetPresentationMesh());
		}
		TestEqual(TEXT("The selected occupation outfit is saved in the appearance profile"),
			Appearance->GetOccupationOutfitIndex(), static_cast<int32>(ECountyCharacterOutfitPreset::Criminal));
	}
	Character->SetFootCameraMode(false, false);
	TestFalse(TEXT("Third-person view deactivates the head camera"), Character->GetFirstPersonCamera()->IsActive());
	TestTrue(TEXT("Third-person view restores the follow camera"), Character->GetFollowCamera()->IsActive());
	TestFalse(TEXT("Third-person view restores the authored controller-yaw policy"), Character->bUseControllerRotationYaw);
	TestTrue(TEXT("Third-person movement restores turn-to-movement"),
		Character->GetCharacterMovement()->bOrientRotationToMovement);
	if (Appearance)
	{
		TestFalse(TEXT("Third-person owner view restores body visibility"),
			Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->bOwnerNoSee);
		TestFalse(TEXT("Third-person owner view restores the head"),
			Appearance->GetPresentationMesh() && Appearance->GetPresentationMesh()->IsBoneHiddenByName(TEXT("head")));
		TestFalse(TEXT("Third-person owner view restores hair visibility"),
			Appearance->GetHairMesh() && Appearance->GetHairMesh()->bOwnerNoSee);
	}

	Character->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyGraphicsFramePacingTest,
	"EnterpriseCounty.Settings.GraphicsFramePacingCapsAndVSync",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyGraphicsFramePacingTest::RunTest(const FString& Parameters)
{
	const TArray<float>& Options = UGraphicsSettingsWidget::GetSupportedFrameRateLimits();
	TestTrue(TEXT("Frame-rate choices are available"), !Options.IsEmpty());
	if (Options.IsEmpty())
	{
		return false;
	}

	TestTrue(TEXT("Unlimited is the first choice and maps to zero"), FMath::IsNearlyZero(Options[0]));
	TestTrue(TEXT("240 FPS is the highest supported cap"), FMath::IsNearlyEqual(Options.Last(), 240.0f));
	for (int32 Index = 1; Index < Options.Num(); ++Index)
	{
		TestTrue(TEXT("Finite FPS caps are strictly ascending"), Options[Index] > Options[Index - 1]);
		TestEqual(FString::Printf(TEXT("The menu maps %g FPS back to its own option"), Options[Index]),
			UGraphicsSettingsWidget::FindClosestFrameRateOptionIndex(Options[Index]), Index);
	}

	UGameUserSettings* Settings = NewObject<UGameUserSettings>();
	if (!TestNotNull(TEXT("A local GameUserSettings object can be created"), Settings))
	{
		return false;
	}

	const int32 MaxCapIndex = Options.Num() - 1;
	TestTrue(TEXT("Applying 240 FPS with VSync enabled succeeds"),
		UGraphicsSettingsWidget::SetFramePacingOptions(Settings, MaxCapIndex, true));
	TestTrue(TEXT("The 240 FPS selection reaches Unreal's local frame-rate setting"),
		FMath::IsNearlyEqual(Settings->GetFrameRateLimit(), 240.0f));
	TestTrue(TEXT("VSync enabled reaches Unreal's local VSync setting"), Settings->IsVSyncEnabled());

	const int32 UnlimitedIndex = 0;
	TestTrue(TEXT("Applying Unlimited with VSync disabled succeeds"),
		UGraphicsSettingsWidget::SetFramePacingOptions(Settings, UnlimitedIndex, false));
	TestTrue(TEXT("Unlimited maps to Unreal's zero cap"), FMath::IsNearlyZero(Settings->GetFrameRateLimit()));
	TestFalse(TEXT("VSync disabled reaches Unreal's local VSync setting"), Settings->IsVSyncEnabled());

	TestFalse(TEXT("An invalid cap index is rejected"),
		UGraphicsSettingsWidget::SetFramePacingOptions(Settings, INDEX_NONE, true));
	TestTrue(TEXT("Invalid options leave the previous cap unchanged"), FMath::IsNearlyZero(Settings->GetFrameRateLimit()));
	TestFalse(TEXT("Invalid options leave the previous VSync value unchanged"), Settings->IsVSyncEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyUniversalFuelAndGasStationTest,
	"EnterpriseCounty.Vehicle.UniversalFuelAndGasStation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyUniversalFuelAndGasStationTest::RunTest(const FString& Parameters)
{
	(void)Parameters;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!TestNotNull(TEXT("Editor world available for fuel test"), World))
	{
		return false;
	}
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACountyStarterCarPawn* Car = World->SpawnActor<ACountyStarterCarPawn>(
		ACountyStarterCarPawn::StaticClass(), FVector(-8200.0f, 2400.0f, 700.0f), FRotator::ZeroRotator, SP);
	if (!TestNotNull(TEXT("Starter car spawns"), Car))
	{
		return false;
	}

	TestTrue(TEXT("Starter car starts with fuel > 0"), CountyGameplayContracts::Vehicle::GetFuelLiters(Car) > 0.0f && Car->HasFuel());
	const float Cap = CountyGameplayContracts::Vehicle::GetFuelCapacityLiters(Car);
	Car->ConsumeFuelLiters(Cap + 10.0f);
	TestTrue(TEXT("Draining tank hits 0 L and blocks HasFuel"), FMath::IsNearlyZero(CountyGameplayContracts::Vehicle::GetFuelLiters(Car)) && !Car->HasFuel());

	ACountyGasStationPump* Pump = World->SpawnActor<ACountyGasStationPump>(
		ACountyGasStationPump::StaticClass(), FVector(-8200.0f, 2400.0f, 584.0f), FRotator::ZeroRotator, SP);
	TestNotNull(TEXT("Gas station pump spawns"), Pump);
	if (Pump)
	{
		Pump->ConfigureStation(TEXT("Plot_RoadsideFuel"));
		TestTrue(TEXT("Gas station fills empty starter car"), Pump->RefuelVehicleImmediate(Car, 100.0f));
		TestTrue(TEXT("Starter car fuel restored to > 95% and HasFuel is true"),
			CountyGameplayContracts::Vehicle::GetFuelFraction(Car) >= 0.95f && Car->HasFuel());
		Pump->Destroy();
	}
	Car->Destroy();
	return true;
}

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
