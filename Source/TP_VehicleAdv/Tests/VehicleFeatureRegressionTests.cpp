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
#include "TP_VehicleAdvGameMode.h"
#include "County/CountyCargoVanPawn.h"
#include "County/CountyStarterCarPawn.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "TP_ThirdPersonCharacter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEnterpriseCountyVehicleControlsTest,
	"EnterpriseCounty.Vehicle.ControlsAndCameraToggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEnterpriseCountyVehicleControlsTest::RunTest(const FString& Parameters)
{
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
	TestTrue(TEXT("The steering wheel has a rim, spokes, and hub"),
		Vehicle->GetSteeringWheelVisual() && Vehicle->GetSteeringWheelVisual()->GetInstanceCount() >= 20);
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
	Vehicle->UpdateSpeedPresentation(80.0f);
	TestTrue(TEXT("Chase camera widens at 80 km/h for a stronger speed cue"),
		Vehicle->GetBackCamera()->FieldOfView > 92.0f);
	TestTrue(TEXT("Cockpit camera widens at 80 km/h"),
		Vehicle->GetFollowCamera()->FieldOfView > 90.0f);
	Vehicle->GetBackSpringArm()->SetRelativeRotation(FRotator(0.0f, 35.0f, 0.0f));
	Vehicle->UpdateChaseCameraAlignment(0.0f, 1.0f);
	TestTrue(TEXT("The chase camera keeps its orbit while stopped"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 35.0f));
	Vehicle->UpdateChaseCameraAlignment(-500.0f, 1.0f);
	TestTrue(TEXT("Reverse movement does not recenter the chase camera"),
		FMath::IsNearlyEqual(Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw, 35.0f));
	Vehicle->UpdateChaseCameraAlignment(500.0f, 0.2f);
	TestTrue(TEXT("Forward movement gradually recenters the chase camera"),
		Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw < 35.0f &&
		Vehicle->GetBackSpringArm()->GetRelativeRotation().Yaw > 0.0f);

	Vehicle->DoToggleCamera();
	TestTrue(TEXT("C camera toggle selects the forward cockpit camera"), Vehicle->GetFollowCamera()->IsActive());
	TestFalse(TEXT("Cockpit view deactivates the chase camera"), Vehicle->GetBackCamera()->IsActive());
	Vehicle->DoToggleCamera();
	TestFalse(TEXT("Second camera toggle leaves cockpit view"), Vehicle->GetFollowCamera()->IsActive());
	TestTrue(TEXT("Second camera toggle restores the chase camera"), Vehicle->GetBackCamera()->IsActive());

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
	TestTrue(TEXT("The buggy uses a visibly seated torso pose"), Seat->SeatedTorsoLeanDegrees >= 25.0f);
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
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	TestNotNull(TEXT("Entering creates a separate seated driver pose"), DriverPose);
	TestTrue(TEXT("The seated driver pose is rendered"), DriverPose && DriverPose->IsVisible());
	TestFalse(TEXT("The standing animation mesh is hidden while seated"), Character->GetMesh()->IsVisible());

	Seat->UpdateDriverPose();
	const FVector LeftHandBeforeSteer = DriverPose
		? DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation()
		: FVector::ZeroVector;
	const FVector RightHandBeforeSteer = DriverPose
		? DriverPose->GetBoneTransformByName(TEXT("hand_r"), EBoneSpaces::ComponentSpace).GetLocation()
		: FVector::ZeroVector;
	if (DriverPose)
	{
		const FReferenceSkeleton& ReferenceSkeleton = Character->GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton();
		const int32 HeadBoneIndex = ReferenceSkeleton.FindBoneIndex(TEXT("head"));
		TestTrue(TEXT("The seated pose uses the skeleton reference pose instead of inheriting the walking animation"),
			HeadBoneIndex != INDEX_NONE && DriverPose->GetBoneSpaceTransforms().IsValidIndex(HeadBoneIndex) &&
			DriverPose->GetBoneSpaceTransforms()[HeadBoneIndex].Equals(ReferenceSkeleton.GetRefBonePose()[HeadBoneIndex], 0.01f));

		const FQuat SourceUpperSpineRotation = Character->GetMesh()->GetBoneTransform(
			FName(TEXT("spine_03")), RTS_Component).GetRotation();
		const FQuat SeatedUpperSpineRotation = DriverPose->GetBoneTransformByName(
			TEXT("spine_03"), EBoneSpaces::ComponentSpace).GetRotation();
		TestTrue(TEXT("The driver torso rotates into a seated recline"),
			SourceUpperSpineRotation.AngularDistance(SeatedUpperSpineRotation) > FMath::DegreesToRadians(5.0f));
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Vehicle->GetMesh(), TEXT("foot_r"));
		TestTrue(TEXT("The left foot rests at its configured pedal target inside the cabin"),
			FVector::Distance(LeftFoot, Seat->LeftFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("The right foot rests at its configured pedal target inside the cabin"),
			FVector::Distance(RightFoot, Seat->RightFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Both feet stay within the model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal) &&
			IsInsideVehicleBounds(RightFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal));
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
		const FVector LeftHandAfterSteer = DriverPose->GetBoneTransformByName(TEXT("hand_l"), EBoneSpaces::ComponentSpace).GetLocation();
		const FVector RightHandAfterSteer = DriverPose->GetBoneTransformByName(TEXT("hand_r"), EBoneSpaces::ComponentSpace).GetLocation();
		TestTrue(TEXT("The driver's left hand follows steering wheel rotation"), FVector::Distance(LeftHandBeforeSteer, LeftHandAfterSteer) > 1.0f);
		TestTrue(TEXT("The driver's right hand follows steering wheel rotation"), FVector::Distance(RightHandBeforeSteer, RightHandAfterSteer) > 1.0f);
	}

	TestTrue(TEXT("E exits the stopped vehicle"), Seat->TryExit(Character));
	TestNull(TEXT("The seat is unoccupied after exit"), Seat->GetOccupant());
	TestNull(TEXT("The character is detached after exit"), Character->GetAttachParentActor());
	TestTrue(TEXT("On-foot collision is restored after exit"), Character->GetActorEnableCollision());
	TestTrue(TEXT("The previous first-person preference is restored on exit"), Character->IsFirstPersonView());
	TestNull(TEXT("The temporary seated pose is removed after exit"), Seat->GetDriverPoseMesh());
	TestTrue(TEXT("The normal character mesh is visible after exit"), Character->GetMesh()->IsVisible());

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
	TestTrue(TEXT("The van has a model-specific steering wheel placement"),
		FVector::Distance(Van->GetSteeringWheelVisual()->GetRelativeLocation(), FVector(175.0f, -55.0f, 180.0f)) < 1.0f);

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
	TestTrue(TEXT("The shared seat component attaches the player to the van"), Seat->TryEnter(Character));
	Seat->UpdateDriverPose();
	UPoseableMeshComponent* DriverPose = Seat->GetDriverPoseMesh();
	TestNotNull(TEXT("The cargo van displays the seated driver pose"), DriverPose);
	if (DriverPose)
	{
		const FVector LeftFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_l"));
		const FVector RightFoot = GetBonePositionInVehicleSpace(DriverPose, Van->GetMesh(), TEXT("foot_r"));
		TestTrue(TEXT("Van driver left foot reaches its vehicle-local pedal target inside the cabin"),
			FVector::Distance(LeftFoot, Seat->LeftFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Van driver right foot reaches its vehicle-local pedal target inside the cabin"),
			FVector::Distance(RightFoot, Seat->RightFootPedalTargetVehicleLocal) < 4.0f);
		TestTrue(TEXT("Both van feet stay inside the raised model-specific footwell"),
			IsInsideVehicleBounds(LeftFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal) &&
			IsInsideVehicleBounds(RightFoot, Seat->FootWellMinimumVehicleLocal, Seat->FootWellMaximumVehicleLocal));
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
	}
	TestTrue(TEXT("The driver can exit the stopped cargo van"), Seat->TryExit(Character));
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
