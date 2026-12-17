// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CountyVehicleInterfaces.generated.h"

class ACharacter;
class USceneComponent;
class USkeletalMeshComponent;
struct FCountyVehicleCockpitFitReport;

/** Physical driver dimensions in centimeters, derived from the active character body profile. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyCharacterVehicleFitMetrics
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float StandingHeightCm = 175.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float SeatedHeadAbovePelvisCm = 84.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float ShoulderWidthCm = 46.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float HipWidthCm = 39.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float ShoulderAbovePelvisCm = 51.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float UpperArmLengthCm = 33.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float ForearmLengthCm = 27.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float ThighLengthCm = 43.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float LowerLegLengthCm = 43.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Vehicle Fit", meta=(ClampMin="1.0", Units="cm"))
	float FootLengthCm = 26.0f;
};

/**
 * One vehicle's driver cockpit anchors. DriverSeatTransform, wheel placement, pedals, poles,
 * envelopes, and exits use the vehicle cockpit frame returned by ICountyVehicleInterface. The
 * pelvis contact is relative to DriverSeatTransform, seat adjustment is in seat-local axes, and
 * hand contacts are relative to the live steering-wheel frame.
 */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyVehicleCockpitLayout
{
	GENERATED_BODY()

	/** Cushion datum and seat axes, expressed in the vehicle cockpit frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Seat")
	FTransform DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(-15.0f, -30.0f, 60.0f));

	/** Driver egress points, in preferred order, relative to the cockpit frame. Configure points outside the actual door/body envelope. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Seat")
	TArray<FTransform> DriverExitTransforms;

	/** Cushion-relative pelvis target. Example: (0,0,20) places pelvis 20 cm above the seat datum. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Seat", meta=(Units="cm"))
	FVector PelvisContact = FVector(0.0f, 0.0f, 8.0f);

	/** Allowed seat travel in DriverSeatTransform local axes; never scales the occupant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Seat", meta=(Units="cm"))
	FVector SeatAdjustmentMinimum = FVector(-10.0f, 0.0f, -10.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Seat", meta=(Units="cm"))
	FVector SeatAdjustmentMaximum = FVector(10.0f, 0.0f, 3.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="cm"))
	FTransform SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(25.0f, -30.0f, 95.0f));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(ClampMin="15.0", ClampMax="50.0", Units="cm"))
	float SteeringWheelOutsideDiameterCm = 26.0f;

	/** Minimum shoulder-to-grip reach as a fraction of the occupant's upper-arm plus forearm length. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(ClampMin="0.2", ClampMax="0.85"))
	float MinimumSteeringReachFraction = 0.62f;

	/** Maximum relaxed shoulder-to-grip reach. Keep elbow bend instead of locking the IK chain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(ClampMin="0.7", ClampMax="1.0"))
	float MaximumSteeringReachFraction = 0.94f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="cm"))
	FVector LeftHandContact = FVector(-2.0f, -10.9f, 6.3f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="cm"))
	FVector RightHandContact = FVector(-2.0f, 10.9f, 6.3f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="deg"))
	FRotator LeftHandContactRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="deg"))
	FRotator RightHandContactRotation = FRotator::ZeroRotator;

	/** Apply explicit wheel-local wrist rotations. When false, preserve the authored driving pose's hand orientation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel")
	bool bUseHandContactRotations = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="cm"))
	FVector LeftElbowPole = FVector(5.0f, -65.0f, 125.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Steering Wheel", meta=(Units="cm"))
	FVector RightElbowPole = FVector(5.0f, 5.0f, 125.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector LeftPedalContact = FVector(23.0f, -45.0f, 70.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector RightPedalContact = FVector(23.0f, -15.0f, 70.0f);

	/** Allowed pedal/foot target adjustment in cockpit-frame axes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector PedalAdjustmentMinimum = FVector(-10.0f, 0.0f, -2.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector PedalAdjustmentMaximum = FVector(10.0f, 0.0f, 2.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="deg"))
	FRotator LeftPedalContactRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="deg"))
	FRotator RightPedalContactRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector LeftKneePole = FVector(70.0f, -65.0f, 115.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector RightKneePole = FVector(70.0f, -30.0f, 115.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector FootwellMinimum = FVector(20.0f, -85.0f, 60.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Pedals", meta=(Units="cm"))
	FVector FootwellMaximum = FVector(120.0f, 10.0f, 120.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Occupant Clearance", meta=(Units="cm"))
	FVector DriverLegsMinimum = FVector(-60.0f, -95.0f, 40.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Occupant Clearance", meta=(Units="cm"))
	FVector DriverLegsMaximum = FVector(130.0f, 25.0f, 150.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Occupant Clearance", meta=(Units="cm"))
	FVector CabinMinimum = FVector(-60.0f, -130.0f, 20.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cockpit|Occupant Clearance", meta=(Units="cm"))
	FVector CabinMaximum = FVector(180.0f, 40.0f, 200.0f);

	/** Profile-defined seat-local and cockpit-local adjustments selected by EvaluateFit. */
	UPROPERTY(Transient, BlueprintReadOnly, Category="Cockpit|Fit")
	FVector CurrentSeatAdjustment = FVector::ZeroVector;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Cockpit|Fit")
	FVector CurrentPedalAdjustment = FVector::ZeroVector;

	/** Returns a measured target-envelope fit report; this does not replace collision or rendered review. */
	FCountyVehicleCockpitFitReport EvaluateFit(const FCountyCharacterVehicleFitMetrics& Character) const;
};

USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyVehicleCockpitFitReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bProfileValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bHeadClearanceValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bShoulderClearanceValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bHipClearanceValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bPedalReachValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	bool bSteeringReachValid = false;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float HeadClearanceMarginCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float ShoulderClearanceCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float HipClearanceCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float MaximumLegReachMarginCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float MaximumArmReachMarginCm = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	float MinimumArmReachMarginCm = 0.0f;

	/** Recommended offset in DriverSeatTransform local axes. */
	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	FVector RecommendedSeatAdjustment = FVector::ZeroVector;

	/** Recommended offset in the vehicle cockpit frame. */
	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit", meta=(Units="cm"))
	FVector RecommendedPedalAdjustment = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category="Vehicle Fit")
	TArray<FText> Findings;

	bool IsCompatible() const
	{
		return bProfileValid && bHeadClearanceValid && bShoulderClearanceValid && bHipClearanceValid
			&& bPedalReachValid && bSteeringReachValid;
	}
};

/** Live hand and foot IK targets in the rendered occupant body's component space. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyVehicleSeatPoseTargets
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose")
	bool bEnabled = false;

	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector LeftHandTarget = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector LeftElbowPole = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="deg"))
	FRotator LeftHandRotation = FRotator::ZeroRotator;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose")
	bool bOverrideHandRotation = false;

	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector RightHandTarget = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector RightElbowPole = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="deg"))
	FRotator RightHandRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector LeftFootTarget = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector LeftKneePole = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="deg"))
	FRotator LeftFootRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector RightFootTarget = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="cm"))
	FVector RightKneePole = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category="Vehicle Pose", meta=(Units="deg"))
	FRotator RightFootRotation = FRotator::ZeroRotator;
};

/** Implemented by playable characters that can provide a stable vehicle pose and fit profile. */
UINTERFACE(BlueprintType, Blueprintable)
class COUNTYGAMEPLAYCONTRACTS_API UCountyVehicleOccupantInterface : public UInterface
{
	GENERATED_BODY()
};

class COUNTYGAMEPLAYCONTRACTS_API ICountyVehicleOccupantInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle Occupant")
	FCountyCharacterVehicleFitMetrics GetVehicleFitMetrics() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle Occupant")
	USkeletalMeshComponent* GetVehicleOccupantMesh() const;

	/** Rendered body component whose pose drives the visible body and outfit meshes. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle Occupant")
	USkeletalMeshComponent* GetVehicleOccupantPresentationMesh() const;

	/** Supplies the live IK contacts consumed after the base seated animation is retargeted. */
	UFUNCTION(BlueprintNativeEvent, Category="Vehicle Occupant")
	void SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets);

	UFUNCTION(BlueprintNativeEvent, Category="Vehicle Occupant")
	bool BeginVehicleSeatPresentation(USkeletalMeshComponent* SeatPoseSource);

	UFUNCTION(BlueprintNativeEvent, Category="Vehicle Occupant")
	void EndVehicleSeatPresentation();

	UFUNCTION(BlueprintNativeEvent, Category="Vehicle Occupant")
	bool IsFirstPersonOnFootView() const;

	UFUNCTION(BlueprintNativeEvent, Category="Vehicle Occupant")
	void SetFirstPersonOnFootView(bool bFirstPerson, bool bBlend);
};

/** Generic vehicle contract used by seat interactions, controllers, and cockpit-fit tooling. */
UINTERFACE(BlueprintType, Blueprintable)
class COUNTYGAMEPLAYCONTRACTS_API UCountyVehicleInterface : public UInterface
{
	GENERATED_BODY()
};

class COUNTYGAMEPLAYCONTRACTS_API ICountyVehicleInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	FCountyVehicleCockpitLayout GetVehicleCockpitLayout() const;

	/** Main body-space frame used by all layout points and limits. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	USceneComponent* GetVehicleCockpitFrame() const;

	/** The live wheel pivot; hand targets are resolved in this component's local frame. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	USceneComponent* GetVehicleSteeringWheelFrame() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	ACharacter* GetVehicleDriver() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	bool CanAcceptVehicleDriver(ACharacter* Character) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	bool TryEnterVehicle(ACharacter* Character);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	bool TryExitVehicle(ACharacter* Character);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle", meta=(Units="cm/s"))
	float GetVehicleForwardSpeedCmPerSecond() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle", meta=(Units="cm/s"))
	float GetVehicleSeatTransitionSpeedCmPerSecond() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	void RequestSafeDriverExitStop();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	void SecureVehicleAfterDriverExit();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	void ToggleVehicleCamera();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	float RefuelVehicleLiters(float AmountLiters);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	float GetVehicleFuelFraction() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	float GetVehicleFuelLiters() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	float GetVehicleFuelCapacityLiters() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Vehicle")
	bool RepairVehicleCondition(float AmountBps, const FString& ServiceDescription);
};

namespace CountyGameplayContracts
{
	/** Dispatches to native C++ by default, honoring script overrides and Blueprint-only implementers. */
	template <typename InterfaceType, typename NativeCallType, typename ScriptCallType>
	auto DispatchInterfaceEvent(UObject* Object, const FName FunctionName,
		NativeCallType&& NativeCall, ScriptCallType&& ScriptCall)
		-> decltype(ScriptCall(Object))
	{
		const UFunction* Function = Object ? Object->FindFunction(FunctionName) : nullptr;
		const UClass* FunctionOwner = Function ? Function->GetOuterUClass() : nullptr;
		const bool bHasBlueprintOverride = FunctionOwner && FunctionOwner->HasAnyClassFlags(CLASS_CompiledFromBlueprint);
		if (InterfaceType* NativeInterface = Object ? Cast<InterfaceType>(Object) : nullptr;
			NativeInterface && !bHasBlueprintOverride)
		{
			return NativeCall(*NativeInterface);
		}
		return ScriptCall(Object);
	}

	// Use these wrappers from C++ so Blueprint subclasses of native adapters don't resolve an
	// unimplemented interface stub instead of the inherited native _Implementation method.
	namespace Vehicle
	{
		// Shared range keeps the entry prompt, controller selection, and vehicle validation aligned.
		inline constexpr float DriverInteractionRangeCm = 450.0f;

		inline FCountyVehicleCockpitLayout GetCockpitLayout(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleCockpitLayout"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleCockpitLayout_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleCockpitLayout(O); });
		}
		inline USceneComponent* GetCockpitFrame(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleCockpitFrame"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleCockpitFrame_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleCockpitFrame(O); });
		}
		inline USceneComponent* GetSteeringWheelFrame(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleSteeringWheelFrame"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleSteeringWheelFrame_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleSteeringWheelFrame(O); });
		}
		inline ACharacter* GetDriver(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleDriver"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleDriver_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleDriver(O); });
		}
		inline bool CanAcceptDriver(UObject* Object, ACharacter* Character)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("CanAcceptVehicleDriver"),
				[Character](ICountyVehicleInterface& I) { return I.CanAcceptVehicleDriver_Implementation(Character); },
				[Character](UObject* O) { return ICountyVehicleInterface::Execute_CanAcceptVehicleDriver(O, Character); });
		}
		inline bool TryEnter(UObject* Object, ACharacter* Character)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("TryEnterVehicle"),
				[Character](ICountyVehicleInterface& I) { return I.TryEnterVehicle_Implementation(Character); },
				[Character](UObject* O) { return ICountyVehicleInterface::Execute_TryEnterVehicle(O, Character); });
		}
		inline bool TryExit(UObject* Object, ACharacter* Character)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("TryExitVehicle"),
				[Character](ICountyVehicleInterface& I) { return I.TryExitVehicle_Implementation(Character); },
				[Character](UObject* O) { return ICountyVehicleInterface::Execute_TryExitVehicle(O, Character); });
		}
		inline float GetForwardSpeedCmPerSecond(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleForwardSpeedCmPerSecond"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleForwardSpeedCmPerSecond_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleForwardSpeedCmPerSecond(O); });
		}
		inline float GetSeatTransitionSpeedCmPerSecond(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleSeatTransitionSpeedCmPerSecond"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleSeatTransitionSpeedCmPerSecond_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleSeatTransitionSpeedCmPerSecond(O); });
		}
		inline void RequestSafeDriverExitStop(UObject* Object)
		{
			DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("RequestSafeDriverExitStop"),
				[](ICountyVehicleInterface& I) { I.RequestSafeDriverExitStop_Implementation(); },
				[](UObject* O) { ICountyVehicleInterface::Execute_RequestSafeDriverExitStop(O); });
		}
		inline void SecureAfterDriverExit(UObject* Object)
		{
			DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("SecureVehicleAfterDriverExit"),
				[](ICountyVehicleInterface& I) { I.SecureVehicleAfterDriverExit_Implementation(); },
				[](UObject* O) { ICountyVehicleInterface::Execute_SecureVehicleAfterDriverExit(O); });
		}
		inline void ToggleCamera(UObject* Object)
		{
			DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("ToggleVehicleCamera"),
				[](ICountyVehicleInterface& I) { I.ToggleVehicleCamera_Implementation(); },
				[](UObject* O) { ICountyVehicleInterface::Execute_ToggleVehicleCamera(O); });
		}
		inline float RefuelLiters(UObject* Object, const float AmountLiters)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("RefuelVehicleLiters"),
				[AmountLiters](ICountyVehicleInterface& I) { return I.RefuelVehicleLiters_Implementation(AmountLiters); },
				[AmountLiters](UObject* O) { return ICountyVehicleInterface::Execute_RefuelVehicleLiters(O, AmountLiters); });
		}
		inline float GetFuelFraction(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleFuelFraction"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleFuelFraction_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleFuelFraction(O); });
		}
		inline float GetFuelLiters(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleFuelLiters"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleFuelLiters_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleFuelLiters(O); });
		}
		inline float GetFuelCapacityLiters(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("GetVehicleFuelCapacityLiters"),
				[](ICountyVehicleInterface& I) { return I.GetVehicleFuelCapacityLiters_Implementation(); },
				[](UObject* O) { return ICountyVehicleInterface::Execute_GetVehicleFuelCapacityLiters(O); });
		}
		inline bool RepairCondition(UObject* Object, const float AmountBps, const FString& ServiceDescription)
		{
			return DispatchInterfaceEvent<ICountyVehicleInterface>(Object, TEXT("RepairVehicleCondition"),
				[AmountBps, &ServiceDescription](ICountyVehicleInterface& I) { return I.RepairVehicleCondition_Implementation(AmountBps, ServiceDescription); },
				[AmountBps, &ServiceDescription](UObject* O) { return ICountyVehicleInterface::Execute_RepairVehicleCondition(O, AmountBps, ServiceDescription); });
		}
	}

	namespace Occupant
	{
		inline FCountyCharacterVehicleFitMetrics GetFitMetrics(const UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(const_cast<UObject*>(Object), TEXT("GetVehicleFitMetrics"),
				[](ICountyVehicleOccupantInterface& I) { return I.GetVehicleFitMetrics_Implementation(); },
				[](UObject* O) { return ICountyVehicleOccupantInterface::Execute_GetVehicleFitMetrics(O); });
		}
		inline USkeletalMeshComponent* GetMesh(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("GetVehicleOccupantMesh"),
				[](ICountyVehicleOccupantInterface& I) { return I.GetVehicleOccupantMesh_Implementation(); },
				[](UObject* O) { return ICountyVehicleOccupantInterface::Execute_GetVehicleOccupantMesh(O); });
		}
		inline USkeletalMeshComponent* GetPresentationMesh(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("GetVehicleOccupantPresentationMesh"),
				[](ICountyVehicleOccupantInterface& I) { return I.GetVehicleOccupantPresentationMesh_Implementation(); },
				[](UObject* O) { return ICountyVehicleOccupantInterface::Execute_GetVehicleOccupantPresentationMesh(O); });
		}
		inline void SetSeatPoseTargets(UObject* Object, const FCountyVehicleSeatPoseTargets& Targets)
		{
			DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("SetVehicleSeatPoseTargets"),
				[&Targets](ICountyVehicleOccupantInterface& I) { I.SetVehicleSeatPoseTargets_Implementation(Targets); },
				[&Targets](UObject* O) { ICountyVehicleOccupantInterface::Execute_SetVehicleSeatPoseTargets(O, Targets); });
		}
		inline bool BeginSeatPresentation(UObject* Object, USkeletalMeshComponent* PoseSource)
		{
			return DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("BeginVehicleSeatPresentation"),
				[PoseSource](ICountyVehicleOccupantInterface& I) { return I.BeginVehicleSeatPresentation_Implementation(PoseSource); },
				[PoseSource](UObject* O) { return ICountyVehicleOccupantInterface::Execute_BeginVehicleSeatPresentation(O, PoseSource); });
		}
		inline void EndSeatPresentation(UObject* Object)
		{
			DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("EndVehicleSeatPresentation"),
				[](ICountyVehicleOccupantInterface& I) { I.EndVehicleSeatPresentation_Implementation(); },
				[](UObject* O) { ICountyVehicleOccupantInterface::Execute_EndVehicleSeatPresentation(O); });
		}
		inline bool IsFirstPersonOnFoot(UObject* Object)
		{
			return DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("IsFirstPersonOnFootView"),
				[](ICountyVehicleOccupantInterface& I) { return I.IsFirstPersonOnFootView_Implementation(); },
				[](UObject* O) { return ICountyVehicleOccupantInterface::Execute_IsFirstPersonOnFootView(O); });
		}
		inline void SetFirstPersonOnFoot(UObject* Object, const bool bFirstPerson, const bool bBlend)
		{
			DispatchInterfaceEvent<ICountyVehicleOccupantInterface>(Object, TEXT("SetFirstPersonOnFootView"),
				[bFirstPerson, bBlend](ICountyVehicleOccupantInterface& I) { I.SetFirstPersonOnFootView_Implementation(bFirstPerson, bBlend); },
				[bFirstPerson, bBlend](UObject* O) { ICountyVehicleOccupantInterface::Execute_SetFirstPersonOnFootView(O, bFirstPerson, bBlend); });
		}
	}
}
