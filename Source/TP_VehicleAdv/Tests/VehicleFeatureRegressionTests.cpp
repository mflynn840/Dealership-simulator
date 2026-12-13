#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Editor.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Misc/Paths.h"
#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvPlayerController.h"
#include "TP_VehicleAdvUI.h"
#include "TP_VehicleAdvGameMode.h"
#include "County/CountyCargoVanPawn.h"
#include "County/CountyStarterCarPawn.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ChaosVehicleWheel.h"
#include "TransmissionSystem.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/GameUserSettings.h"
#include "InputAction.h"
#include "CountySimUI/GraphicsSettingsWidget.h"

namespace
{
	FVector GetBonePositionInVehicleSpace(UPoseableMeshComponent* PoseMesh, const USkeletalMeshComponent* VehicleMesh, const FName BoneName)
	{
		return VehicleMesh->GetComponentTransform().InverseTransformPosition(
			PoseMesh->GetComponentTransform().TransformPosition(
				PoseMesh->GetBoneTransformByName(BoneName, EBoneSpaces::ComponentSpace).GetLocation()));
	}

	bool IsInsideVehicleBounds(const FVector& Position, const FVector& Minimum, const FVector& Maximum)
	{
		return Position.X >= Minimum.X && Position.X <= Maximum.X &&
			Position.Y >= Minimum.Y && Position.Y <= Maximum.Y &&
			Position.Z >= Minimum.Z && Position.Z <= Maximum.Z;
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

	FVector GetSideExitProbe(const ATP_VehicleAdvPawn* Vehicle, const ACharacter* Character, const UVehicleSeatComponent* Seat, const FVector& Direction)
	{
		const FVector VehicleLocation = Vehicle->GetActorLocation();
		const FBox Bounds = Vehicle->GetComponentsBoundingBox(true);
		const FVector CenterOffset = Bounds.GetCenter() - VehicleLocation;
		const FVector Extent = Bounds.GetExtent();
		const float ProjectedExtent = FMath::Abs(Direction.X) * Extent.X + FMath::Abs(Direction.Y) * Extent.Y;
		const float Distance = FMath::Max(Seat->ExitSideDistance,
			FVector::DotProduct(CenterOffset, Direction) + ProjectedExtent + Character->GetCapsuleComponent()->GetScaledCapsuleRadius() + 35.0f);
		return VehicleLocation + Direction * Distance + FVector::UpVector * Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyVehicleControlsTest,
	"EnterpriseCounty.Vehicle.ControlsAndCameraToggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyVehicleControlsTest::RunTest(const FString& Parameters)
{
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
	const UTP_VehicleAdvUI* VehicleHUDDefaults = GetDefault<UTP_VehicleAdvUI>();
	TestTrue(TEXT("The vehicle HUD defaults to the MPH unit shown by the County HUD label"),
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
	TransmissionSimulation.SetEngineRPM(Movement->TransmissionSetup.ChangeDownRPM - 1.0f);
	TransmissionSimulation.Simulate(0.016f);
	TestEqual(TEXT("Low engine RPM requests an automatic 2-to-1 downshift"), TransmissionSimulation.GetTargetGear(), 1);
	TestEqual(TEXT("The downshift observes the same torque-interruption interval"), TransmissionSimulation.GetCurrentGear(), 0);
	TransmissionSimulation.Simulate(Movement->TransmissionSetup.GearChangeTime + 0.01f);
	TestEqual(TEXT("The downshift completes into first gear"), TransmissionSimulation.GetCurrentGear(), 1);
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
	TestTrue(TEXT("The buggy cockpit eye camera sits behind and above the steering wheel"),
		Vehicle->GetFrontSpringArm()->GetRelativeLocation().X < Vehicle->GetSteeringWheelVisual()->GetRelativeLocation().X - 20.0f &&
		Vehicle->GetFrontSpringArm()->GetRelativeLocation().Z > Vehicle->GetSteeringWheelVisual()->GetRelativeLocation().Z + 20.0f);
	TestTrue(TEXT("The steering wheel has a rim, spokes, and hub"),
		Vehicle->GetSteeringWheelVisual() && Vehicle->GetSteeringWheelVisual()->GetInstanceCount() >= 20);
	if (Vehicle->GetSteeringWheelVisual())
	{
		const FBoxSphereBounds WheelBounds = Vehicle->GetSteeringWheelVisual()->CalcBounds(FTransform::Identity);
		const float RenderedDiameter = 2.0f * FMath::Max(WheelBounds.BoxExtent.Y, WheelBounds.BoxExtent.Z);
		TestEqual(TEXT("The buggy rebuilds exactly one procedural rim, three spokes, and a hub"),
			Vehicle->GetSteeringWheelVisual()->GetInstanceCount(), 20);
		TestTrue(FString::Printf(TEXT("Buggy steering wheel fits the 32 cm light-vehicle target (measured bounds %.1f cm)"), RenderedDiameter),
			RenderedDiameter >= 31.5f && RenderedDiameter <= 33.5f);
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
	TestTrue(TEXT("The County starter car uses its model-specific widened-cubby class"), Cast<ACountyStarterCarPawn>(Vehicle) != nullptr);
	TestTrue(TEXT("The buggy keeps its pedal targets in the raised footwell"),
		Seat->LeftFootPedalTargetVehicleLocal.Z >= 60.0f && Seat->RightFootPedalTargetVehicleLocal.Z >= 60.0f);
	TestNotNull(TEXT("The buggy configures a reusable seated animation"), Seat->SeatedDriverAnimation.Get());
	TestTrue(TEXT("The buggy configures its pelvis reference inside the body"),
		Seat->PelvisReferenceVehicleLocal.Z >= Seat->CabinMinimumVehicleLocal.Z &&
		Seat->PelvisReferenceVehicleLocal.Z <= Seat->CabinMaximumVehicleLocal.Z);
	TestTrue(TEXT("The buggy places the wheel ahead of the seat without crowding the driver's torso"),
		FVector::Distance(Vehicle->GetSteeringWheelVisual()->GetRelativeLocation(), FVector(40.0f, -30.0f, 115.0f)) < 1.0f &&
		Seat->PelvisReferenceVehicleLocal.Z >= 80.0f);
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
	TestTrue(TEXT("E can attach the nearby character to the driver seat"), Seat->TryEnter(Character));
	TestTrue(TEXT("The same character is the seat occupant"), Seat->GetOccupant() == Character);
	TestTrue(TEXT("The character is attached to the vehicle mesh"), Character->GetAttachParentActor() == Vehicle);
	TestFalse(TEXT("The seated character does not block vehicle collision"), Character->GetActorEnableCollision());
	TestFalse(TEXT("The driver's head is visible from the chase camera while seated"), Character->IsFirstPersonView());
	TestTrue(TEXT("The rendered driver faces forward after the character mesh's baked axis offset"),
		FVector::DotProduct(Character->GetMesh()->GetForwardVector(), Vehicle->GetMesh()->GetForwardVector()) > 0.98f);
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	USkeletalMeshComponent* AnimationSource = Seat->GetDriverAnimationSourceMesh();
	TestNotNull(TEXT("Entering creates a separate seated driver pose"), DriverPose);
	TestNotNull(TEXT("The seat evaluates its seated sequence on a hidden skeletal mesh"), AnimationSource);
	TestTrue(TEXT("The seated driver pose is rendered"), DriverPose && DriverPose->IsVisible());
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
	if (DriverPose)
	{
		const FQuat SourceSpineRotation = AnimationSource->GetBoneTransform(
			FName(TEXT("spine_03")), RTS_Component).GetRotation();
		const FQuat SeatedSpineRotation = DriverPose->GetBoneTransformByName(
			TEXT("spine_03"), EBoneSpaces::ComponentSpace).GetRotation();
		TestTrue(TEXT("The rendered seated pose copies the actual seated animation spine"),
			SourceSpineRotation.AngularDistance(SeatedSpineRotation) < FMath::DegreesToRadians(1.0f));
		const FVector PelvisInVehicle = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), Seat->PelvisBoneName);
		TestTrue(TEXT("The solved pelvis rests at its configured model-local anchor"),
			FVector::Distance(PelvisInVehicle, Seat->PelvisReferenceVehicleLocal) < 3.0f);
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_r"));
		TestTrue(TEXT("The left foot rests at its configured pedal target inside the cabin"),
			FVector::Distance(LeftFoot, Seat->LeftFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("The right foot rests at its configured pedal target inside the cabin"),
			FVector::Distance(RightFoot, Seat->RightFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Both feet stay within the model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal) &&
			IsInsideVehicleBounds(RightFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal));
		TestTrue(TEXT("Both legs and steering arms can reach their contacts without stretching"), Seat->bDriverPoseTargetsReachable);
		for (const FName LegBone : {FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")),
			FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r"))})
		{
			TestTrue(FString::Printf(TEXT("%s remains inside the car's lower-cabin envelope"), *LegBone.ToString()),
				IsInsideVehicleBounds(GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), LegBone),
					Seat->DriverLegsMinimumVehicleLocal, Seat->DriverLegsMaximumVehicleLocal));
		}
	}
	Vehicle->DoSteering(0.65f);
	Vehicle->Tick(0.016f);
	Seat->UpdateDriverPose();
	if (DriverPose)
	{
		FVector PreviousLeftHand = LeftHandBeforeSteer;
		FVector PreviousRightHand = RightHandBeforeSteer;
		float MaximumLeftHandStep = 0.0f;
		float MaximumRightHandStep = 0.0f;
		for (int32 Frame = 0; Frame < 7; ++Frame)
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
		TestTrue(FString::Printf(TEXT("The driver's left hand moves smoothly without IK jumps (max step %.2f cm)"), MaximumLeftHandStep), MaximumLeftHandStep < 4.0f);
		TestTrue(FString::Printf(TEXT("The driver's right hand moves smoothly without IK jumps (max step %.2f cm)"), MaximumRightHandStep), MaximumRightHandStep < 4.0f);
	}

	const FVector VehicleRight = Vehicle->GetActorRightVector().GetSafeNormal2D();
	AActor* PositiveSideBlocker = SpawnPawnBlockingBox(World,
		GetSideExitProbe(Vehicle, Character, Seat, VehicleRight), FVector(48.0f, 48.0f, 120.0f));
	AActor* NegativeSideBlocker = SpawnPawnBlockingBox(World,
		GetSideExitProbe(Vehicle, Character, Seat, -VehicleRight), FVector(48.0f, 48.0f, 120.0f));
	TestNotNull(TEXT("The positive-side exit can be blocked for fallback coverage"), PositiveSideBlocker);
	TestNotNull(TEXT("The negative-side exit can be blocked for fallback coverage"), NegativeSideBlocker);
	const FVector PositiveSideExit = GetSideExitProbe(Vehicle, Character, Seat, VehicleRight);
	const FVector NegativeSideExit = GetSideExitProbe(Vehicle, Character, Seat, -VehicleRight);
	FCollisionQueryParams ExitBlockerTestParams(SCENE_QUERY_STAT(VehicleExitAutomationBlockers), false);
	ExitBlockerTestParams.AddIgnoredActor(Vehicle);
	ExitBlockerTestParams.AddIgnoredActor(Character);
	const FCollisionShape CharacterCapsule = FCollisionShape::MakeCapsule(
		Character->GetCapsuleComponent()->GetScaledCapsuleRadius(), Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	TestTrue(TEXT("The positive-side fixture blocks a character-sized exit capsule"), World->OverlapBlockingTestByChannel(
		PositiveSideExit, FQuat::Identity, ECC_Pawn, CharacterCapsule, ExitBlockerTestParams));
	TestTrue(TEXT("The negative-side fixture blocks a character-sized exit capsule"), World->OverlapBlockingTestByChannel(
		NegativeSideExit, FQuat::Identity, ECC_Pawn, CharacterCapsule, ExitBlockerTestParams));
	TestTrue(TEXT("E exits the stopped vehicle"), Seat->TryExit(Character));
	TestTrue(TEXT("A blocked pair of side exits uses another clear path"),
		FVector::Distance(Character->GetActorLocation(), PositiveSideExit) > 90.0f &&
		FVector::Distance(Character->GetActorLocation(), NegativeSideExit) > 90.0f);
	if (PositiveSideBlocker) { PositiveSideBlocker->Destroy(); }
	if (NegativeSideBlocker) { NegativeSideBlocker->Destroy(); }
	TestNull(TEXT("The seat is unoccupied after exit"), Seat->GetOccupant());
	TestNull(TEXT("The character is detached after exit"), Character->GetAttachParentActor());
	TestTrue(TEXT("On-foot collision is restored after exit"), Character->GetActorEnableCollision());
	TestTrue(TEXT("The previous first-person preference is restored on exit"), Character->IsFirstPersonView());
	TestNull(TEXT("The temporary seated pose is removed after exit"), Seat->GetDriverPoseMesh());
	TestTrue(TEXT("The normal character mesh is visible after exit"), Character->GetMesh()->IsVisible());
	TestNull(TEXT("The hidden seated animation source is removed after exit"), Seat->GetDriverAnimationSourceMesh());
	Vehicle->SecureAfterDriverExit();
	TestTrue(TEXT("The exited vehicle remains in park"), Vehicle->GetChaosVehicleMovement()->IsParked());
	TestTrue(TEXT("The exited vehicle keeps the parking brake applied"), Vehicle->GetChaosVehicleMovement()->GetHandbrakeInput());
	TestTrue(TEXT("The exited vehicle has no residual throttle"), FMath::IsNearlyZero(Vehicle->GetChaosVehicleMovement()->GetThrottleInput()));
	TestTrue(TEXT("The exited vehicle holds the service brake to prevent rolling"),
		FMath::IsNearlyEqual(Vehicle->GetChaosVehicleMovement()->GetBrakeInput(), 1.0f));
	TestTrue(TEXT("The exited vehicle centers its steering input"), FMath::IsNearlyZero(Vehicle->GetChaosVehicleMovement()->GetSteeringInput()));

	Vehicle->Destroy();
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
	TestEqual(TEXT("There is exactly one project-owned county map, with no duplicate map copies"), ProjectOwnedMaps.Num(), 1);
	if (ProjectOwnedMaps.Num() == 1)
	{
		TestTrue(TEXT("The project-owned map is the driving sandbox"),
			ProjectOwnedMaps[0].EndsWith(TEXT("Lvl_CountyDrivingSandbox.umap")));
	}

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
	TestTrue(TEXT("The van shifts below its 4200 RPM redline"),
		Van->GetChaosVehicleMovement()->TransmissionSetup.ChangeUpRPM < Van->GetChaosVehicleMovement()->EngineSetup.MaxRPM);
	TestTrue(TEXT("The van automatic transmission is calibrated to the 150 mph target"), FMath::IsNearlyEqual(Van->GetTargetTopSpeedMPH(), 150.0f));
	TestTrue(TEXT("The cargo van has a populated engine torque curve so Chaos mechanical simulation stays enabled"),
		Van->GetChaosVehicleMovement()->EngineSetup.TorqueCurve.GetRichCurveConst() &&
		!Van->GetChaosVehicleMovement()->EngineSetup.TorqueCurve.GetRichCurveConst()->IsEmpty());
	TestNotNull(TEXT("The cargo van has the shared reusable driver seat component"), Van->GetDriverSeat());
	TestFalse(TEXT("The cargo van physics mesh stays hidden behind its own rendered body"), Van->GetMesh()->IsVisible());
	TestEqual(TEXT("The cargo van retains four configured Chaos wheel setups"), Van->GetChaosVehicleMovement()->WheelSetups.Num(), 4);
	TArray<UStaticMeshComponent*> StaticParts;
	Van->GetComponents<UStaticMeshComponent>(StaticParts);
	TestTrue(TEXT("The cargo van has a separate cabin, cargo body, glazing, trim, and wheels"), StaticParts.Num() >= 28);
	TestTrue(TEXT("The van positions its driver seat for the larger cabin"), Van->GetDriverSeat()->DriverSeatRelativeTransform.GetLocation().X > 100.0f);
	TestTrue(TEXT("The van places pedal targets inside its vehicle-local raised footwell"),
		Van->GetDriverSeat()->LeftFootPedalTargetVehicleLocal.Z >= Van->GetDriverSeat()->FootWellMinimumVehicleLocal.Z &&
		Van->GetDriverSeat()->LeftFootPedalTargetVehicleLocal.Z <= Van->GetDriverSeat()->FootWellMaximumVehicleLocal.Z);
	TestNotNull(TEXT("The van configures its own seated base animation"), Van->GetDriverSeat()->SeatedDriverAnimation.Get());
	TestTrue(TEXT("The van configures its pelvis above the footwell and inside its cabin"),
		Van->GetDriverSeat()->PelvisReferenceVehicleLocal.Z > Van->GetDriverSeat()->FootWellMaximumVehicleLocal.Z * 0.5f &&
		Van->GetDriverSeat()->PelvisReferenceVehicleLocal.Z < Van->GetDriverSeat()->CabinMaximumVehicleLocal.Z);
	TestTrue(TEXT("The van pelvis gives the driver a raised, upright seated anchor"),
		Van->GetDriverSeat()->PelvisReferenceVehicleLocal.Z >= 110.0f);
	TestTrue(TEXT("The van has a model-specific steering wheel placement ahead of the driver"),
		FVector::Distance(Van->GetSteeringWheelVisual()->GetRelativeLocation(), FVector(150.0f, -55.0f, 159.5f)) < 1.0f);
	if (Van->GetSteeringWheelVisual())
	{
		const FBoxSphereBounds WheelBounds = Van->GetSteeringWheelVisual()->CalcBounds(FTransform::Identity);
		const float RenderedDiameter = 2.0f * FMath::Max(WheelBounds.BoxExtent.Y, WheelBounds.BoxExtent.Z);
		TestTrue(FString::Printf(TEXT("Cargo van steering wheel fits the 32 cm light-vehicle target (measured bounds %.1f cm)"), RenderedDiameter),
			RenderedDiameter >= 31.5f && RenderedDiameter <= 33.5f);
		TestEqual(TEXT("The cargo van rebuilds exactly one procedural rim, three spokes, and a hub"),
			Van->GetSteeringWheelVisual()->GetInstanceCount(), 20);
	}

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
	TestNotNull(TEXT("The native van inherits the shared steering action"), Van->GetSteeringAction());
	TestNotNull(TEXT("The native van inherits the shared throttle action"), Van->GetThrottleAction());
	TestNotNull(TEXT("The native van inherits the shared brake/reverse action"), Van->GetBrakeAction());
	TestNotNull(TEXT("The native van inherits the shared mouse-look action"), Van->GetLookAroundAction());
	TestTrue(TEXT("The shared seat component attaches the player to the van"), Seat->TryEnter(Character));
	TestTrue(TEXT("The rendered van driver faces forward after the character mesh's baked axis offset"),
		FVector::DotProduct(Character->GetMesh()->GetForwardVector(), Van->GetMesh()->GetForwardVector()) > 0.98f);
	Seat->UpdateDriverPose();
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	USkeletalMeshComponent* AnimationSource = Seat->GetDriverAnimationSourceMesh();
	TestNotNull(TEXT("The cargo van displays the seated driver pose"), DriverPose);
	TestTrue(TEXT("The cargo van evaluates the same configured seated sequence on the shared skeleton"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && AnimationSource->GetSingleNodeInstance()->GetCurrentAsset() == Seat->SeatedDriverAnimation);
	TestTrue(TEXT("The cargo van uses the same frozen base pose to prevent driver twitch"), AnimationSource &&
		AnimationSource->GetSingleNodeInstance() && !AnimationSource->GetSingleNodeInstance()->IsPlaying() &&
		FMath::IsNearlyZero(AnimationSource->GetSingleNodeInstance()->GetPlayRate()));
	if (DriverPose)
	{
		const FVector PelvisInVehicle = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), Seat->PelvisBoneName);
		TestTrue(TEXT("Van-specific seat configuration anchors the pelvis on its cushion"),
			FVector::Distance(PelvisInVehicle, Seat->PelvisReferenceVehicleLocal) < 3.0f);
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_r"));
		TestTrue(TEXT("Van driver left foot reaches its vehicle-local pedal target inside the cabin"),
			FVector::Distance(LeftFoot, Seat->LeftFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Van driver right foot reaches its vehicle-local pedal target inside the cabin"),
			FVector::Distance(RightFoot, Seat->RightFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Both van feet stay inside the raised model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal) &&
			IsInsideVehicleBounds(RightFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal));
		TestTrue(TEXT("Van leg and arm contacts are reachable without stretching"), Seat->bDriverPoseTargetsReachable);
		for (const FName LegBone : {FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")),
			FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r"))})
		{
			TestTrue(FString::Printf(TEXT("Van %s remains inside the lower-cabin envelope"), *LegBone.ToString()),
				IsInsideVehicleBounds(GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), LegBone),
					Seat->DriverLegsMinimumVehicleLocal, Seat->DriverLegsMaximumVehicleLocal));
		}
		const FVector LeftHandAtCenter = DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation();
		Van->DoSteering(0.6f);
		Van->Tick(0.016f);
		Seat->UpdateDriverPose();
		const FVector LeftHandWhileSteering = DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation();
		TestTrue(TEXT("Van driver's hand follows its own steering wheel while turning"),
			FVector::Distance(LeftHandAtCenter, LeftHandWhileSteering) > 1.0f);
		TestTrue(TEXT("Van driver's hand moves smoothly with wheel steering"),
			FVector::Distance(LeftHandAtCenter, LeftHandWhileSteering) < 12.0f);
	}
	TestTrue(TEXT("The driver can exit the stopped cargo van"), Seat->TryExit(Character));
	Van->SecureAfterDriverExit();
	TestTrue(TEXT("The cargo van remains secured after driver exit"), Van->GetChaosVehicleMovement()->IsParked() &&
		Van->GetChaosVehicleMovement()->GetHandbrakeInput() &&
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
	Character->SetFootCameraMode(false, false);
	TestFalse(TEXT("Third-person view deactivates the head camera"), Character->GetFirstPersonCamera()->IsActive());
	TestTrue(TEXT("Third-person view restores the follow camera"), Character->GetFollowCamera()->IsActive());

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

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
