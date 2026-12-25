// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CountyCargoAndTowingComponent.generated.h"

/** Cargo handling classification controlling shock damage and cold-chain behavior. */
UENUM(BlueprintType)
enum class ECountyCargoCategory : uint8
{
	Standard UMETA(DisplayName = "Standard Freight"),
	Fragile UMETA(DisplayName = "Fragile"),
	ColdChain UMETA(DisplayName = "Cold-Chain / Refrigerated"),
	Hazmat UMETA(DisplayName = "Hazardous Material"),
	Oversized UMETA(DisplayName = "Oversized"),
	Pallet UMETA(DisplayName = "Palletized"),
	VehiclePart UMETA(DisplayName = "Vehicle Part")
};

/** Tow hitch class rating following SAE J684 standard weight limits. */
UENUM(BlueprintType)
enum class ECountyTrailerHitchClass : uint8
{
	None = 0 UMETA(DisplayName = "No Hitch"),
	Class1 = 1 UMETA(DisplayName = "Class 1 (2,000 lb / 907 kg)"),
	Class2 = 2 UMETA(DisplayName = "Class 2 (3,500 lb / 1,588 kg)"),
	Class3 = 3 UMETA(DisplayName = "Class 3 (8,000 lb / 3,629 kg)"),
	Class4 = 4 UMETA(DisplayName = "Class 4 (12,000 lb / 5,443 kg)"),
	Class5 = 5 UMETA(DisplayName = "Class 5 (20,000 lb / 9,072 kg)")
};

/** Physical trailer coupling mechanism. */
UENUM(BlueprintType)
enum class ECountyTrailerHitchType : uint8
{
	BallBumper UMETA(DisplayName = "Bumper Ball"),
	ReceiverFrame UMETA(DisplayName = "Frame Receiver"),
	WeightDistributing UMETA(DisplayName = "Weight Distributing"),
	FifthWheel UMETA(DisplayName = "Fifth Wheel"),
	Gooseneck UMETA(DisplayName = "Gooseneck"),
	Pintle UMETA(DisplayName = "Pintle Hook"),
	TowBoom UMETA(DisplayName = "Tow-Truck Wheel Lift / Boom")
};

/** Tow-truck hookup workflow state machine. */
UENUM(BlueprintType)
enum class ECountyTrailerHookupState : uint8
{
	Idle UMETA(DisplayName = "Idle / Stowed"),
	Approaching UMETA(DisplayName = "Approaching Disabled Vehicle"),
	PositioningBoom UMETA(DisplayName = "Positioning Boom"),
	Winching UMETA(DisplayName = "Winching Vehicle"),
	SecuringChains UMETA(DisplayName = "Securing Safety Chains"),
	Towing UMETA(DisplayName = "Actively Towing"),
	Releasing UMETA(DisplayName = "Releasing / Unloading"),
	Faulted UMETA(DisplayName = "Faulted / Safety Lock")
};

/** Single manifest entry stored inside a cargo bed or trunk. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyCargoItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	FString ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	ECountyCargoCategory Category = ECountyCargoCategory::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0.1"))
	float MassKg = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0.1"))
	float VolumeLiters = 40.0f;

	/** Position relative to vehicle center of gravity in centimeters (+X forward, +Y right, +Z up). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	FVector LocalOffsetCm = FVector(-120.0f, 0.0f, 55.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	int64 DeclaredValueCents = 5000;

	/** Physical integrity percentage (100 pristine, 0 destroyed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float IntegrityPercent = 100.0f;

	/** Tie-down strap integrity percentage (100 tight, 0 snapped/unsecured). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float StrapIntegrityPercent = 100.0f;

	/** True when item is properly strapped down at loading. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	bool bIsStrapped = true;

	/** Maximum safe G-force shock before fragile damage starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0.3"))
	float MaxSafeShockG = 1.8f;

	/** Current internal cargo temperature in Celsius (used for ColdChain). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	float CurrentTempC = 4.0f;

	/** Minimum acceptable storage temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	float MinSafeTempC = 0.0f;

	/** Maximum acceptable storage temperature in Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	float MaxSafeTempC = 8.0f;

	/** Cold-chain spoilage percentage (0 fresh, 100 spoiled). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	float SpoilagePercent = 0.0f;
};

/** Cargo bay dimensions and refrigeration limits. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyCargoBayConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config", meta = (ClampMin = "50.0"))
	float MaxPayloadKg = 1100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config", meta = (ClampMin = "50.0"))
	float MaxVolumeLiters = 4500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config", meta = (ClampMin = "1"))
	int32 MaxItemSlots = 32;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	float EmptyVehicleMassKg = 2100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	float WheelbaseCm = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	float EmptyFrontWeightFraction = 0.54f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	FVector BayMinLocalCm = FVector(-220.0f, -85.0f, 35.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	FVector BayMaxLocalCm = FVector(-30.0f, 85.0f, 165.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	bool bHasReeferUnit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	float ReeferTargetTempC = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	float InsulationRValue = 6.0f;
};

/** Vehicle manifested on a gooseneck or flatbed car-hauler trailer. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyTrailerHauledVehicle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	FString VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	FString ModelName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	float MassKg = 1550.0f;

	/** Longitudinal deck slot offset in meters from trailer center axle (positive = toward hitch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	float DeckPositionM = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	float StrapIntegrityPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	bool bWheelChocksLocked = true;
};

/** Attached trailer specification and live dynamic sway state. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyTrailerState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	bool bIsAttached = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	FString TrailerId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	ECountyTrailerHitchClass HitchClass = ECountyTrailerHitchClass::Class3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	ECountyTrailerHitchType HitchType = ECountyTrailerHitchType::ReceiverFrame;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	float EmptyTrailerMassKg = 680.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	float TrailerCargoMassKg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	float TrailerLengthM = 5.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	int32 AxleCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	float MaxTrailerPayloadKg = 4500.0f;

	/** Desired/configured tongue weight ratio (0.10..0.15 standard bumper pull; 0.15..0.25 gooseneck). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	float TongueWeightRatio = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	bool bHasAntiSwayBar = false;

	/** Electric trailer brake gain (0 = none, 1 = balanced, 1.5 = aggressive). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float TrailerBrakeControllerGain = 0.85f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float TotalTrailerMassKg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float TongueWeightKg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float SwayAngleDeg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float SwayAngularVelDegPerSec = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float CriticalSwaySpeedKmh = 120.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	float BrakingDistanceMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	bool bHitchOverloaded = false;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	bool bTongueWeightUnsafe = false;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	bool bSwayWarning = false;

	UPROPERTY(BlueprintReadOnly, Category = "Trailer|Telemetry")
	bool bJackknifeRisk = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	TArray<FCountyTrailerHauledVehicle> HauledVehicles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer|Haul")
	int32 MaxHauledVehicleCount = 2;
};

/** Tow-truck boom/winch hookup operational state. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyTrailerHookupStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	ECountyTrailerHookupState State = ECountyTrailerHookupState::Idle;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	FString TargetVehicleId;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	float TargetVehicleMassKg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	float StageProgress = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	float CableTensionKg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	bool bSafetyChainsSecured = false;

	UPROPERTY(BlueprintReadOnly, Category = "Tow")
	FString FaultReason;
};

/** Physics inputs passed each tick to headless cargo & towing simulation. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyCargoSimInput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float SpeedKmh = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float LongitudinalAccelG = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float LateralAccelG = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float VerticalBumpG = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float RoadRoughness = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float CrosswindKph = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float SteeringImpulseDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	float AmbientTempC = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	bool bCargoDoorOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	bool bReeferCompressorRunning = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	bool bVehicleBraking = false;
};

/** Aggregated cargo & towing telemetry snapshot. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyCargoTelemetry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float TotalCargoMassKg = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float TotalCargoVolumeLiters = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float MassUtilizationFraction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float VolumeUtilizationFraction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	FVector CoGShiftCm = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float EffectiveFrontWeightFraction = 0.54f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	float RollInstabilityFactor = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	int32 LooseItemCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	int32 DamagedItemCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	int32 SpoiledItemCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	int64 TotalCargoValueCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	bool bColdChainAlert = false;

	UPROPERTY(BlueprintReadOnly, Category = "Cargo|Telemetry")
	bool bOverweightWarning = false;
};

/**
 * Actor component owning a vehicle's cargo bed/trunk manifest (mass/volume caps, CoG shift,
 * fragile G-shock damage, tie-down strap decay, cold-chain thermal drift) as well as trailer
 * hitch ratings, tongue weight & sway dynamics, gooseneck/flatbed vehicle hauling, and the
 * tow-truck hookup state machine.
 */
UCLASS(ClassGroup = (CountyVehicle), meta = (BlueprintSpawnableComponent))
class TP_VEHICLEADV_API UCountyCargoAndTowingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyCargoAndTowingComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Returns the SAE J684 maximum gross trailer weight rating in kg for the given hitch class. */
	UFUNCTION(BlueprintPure, Category = "Trailer")
	static float GetHitchClassRatingKg(ECountyTrailerHitchClass HitchClass);

	/** Loads an item into the cargo bay after checking mass, volume, slot, and bounds limits. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	bool LoadCargoItem(const FCountyCargoItem& Item, FString& OutError);

	/** Removes an item by ID from the cargo bay. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	bool UnloadCargoItem(const FString& ItemId, FCountyCargoItem& OutRemoved);

	/** Removes all items from the cargo bay. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	void UnloadAllCargo();

	/** Moves an existing cargo item to a new local bay offset (clamped inside bay bounds). */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	bool RepositionCargoItem(const FString& ItemId, const FVector& NewLocalOffsetCm);

	/** Transfers a cargo item by ID directly to another cargo component if capacity permits. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	bool TransferCargoTo(const FString& ItemId, UCountyCargoAndTowingComponent* Destination, FString& OutError);

	/** Tightens or replaces tie-down straps on all loaded cargo items. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	void SecureAllStraps(bool bReplaceDamaged = true);

	/** Recomputes mass, volume, CoG shift vector, axle weight distribution, and alert flags. */
	UFUNCTION(BlueprintCallable, Category = "Cargo")
	FCountyCargoTelemetry RecomputeCargoTelemetry();

	/** Headless deterministic cargo + trailer + tow-hookup simulation step. */
	UFUNCTION(BlueprintCallable, Category = "Cargo|Sim")
	void TickCargoAndTowing(float DeltaSeconds, const FCountyCargoSimInput& Input);

	/** Static pure simulation helper usable in headless tests. */
	static void SimulateCargoAndTrailerStep(
		const FCountyCargoBayConfig& InBayConfig,
		TArray<FCountyCargoItem>& InOutItems,
		FCountyCargoTelemetry& OutTelemetry,
		ECountyTrailerHitchClass VehicleHitchRating,
		FCountyTrailerState& InOutTrailer,
		FCountyTrailerHookupStatus& InOutHookup,
		float DeltaSeconds,
		const FCountyCargoSimInput& Input);

	/** Attaches a trailer after verifying hitch compatibility. */
	UFUNCTION(BlueprintCallable, Category = "Trailer")
	bool AttachTrailer(const FCountyTrailerState& NewTrailer, FString& OutWarning);

	/** Detaches any currently attached trailer and resets sway telemetry. */
	UFUNCTION(BlueprintCallable, Category = "Trailer")
	void DetachTrailer();

	/** Loads a vehicle onto an attached flatbed or gooseneck car-hauler trailer. */
	UFUNCTION(BlueprintCallable, Category = "Trailer|Haul")
	bool LoadVehicleOntoTrailer(const FCountyTrailerHauledVehicle& Vehicle, FString& OutError);

	/** Unloads a hauled vehicle by ID from the trailer manifest. */
	UFUNCTION(BlueprintCallable, Category = "Trailer|Haul")
	bool UnloadVehicleFromTrailer(const FString& VehicleId, FCountyTrailerHauledVehicle& OutVehicle);

	/** Recomputes trailer mass, tongue weight ratio, braking distance multiplier, and overload flags. */
	UFUNCTION(BlueprintCallable, Category = "Trailer")
	void RecomputeTrailerMetrics();

	/** Begins a tow-truck hookup workflow for a disabled vehicle. */
	UFUNCTION(BlueprintCallable, Category = "Tow")
	bool BeginTowHookup(const FString& TargetVehicleId, float TargetMassKg, FString& OutError);

	/** Manually advances the tow-truck hookup state machine or triggers release. */
	UFUNCTION(BlueprintCallable, Category = "Tow")
	void BeginTowRelease();

	/** Emergency abort resetting boom to Idle (refused if moving unless forced). */
	UFUNCTION(BlueprintCallable, Category = "Tow")
	bool AbortTowHookup(bool bForceEmergencyRelease);

	/** Estimates tow service fee in integer cents from distance, vehicle mass, and after-hours flag. */
	UFUNCTION(BlueprintPure, Category = "Tow")
	static int64 EstimateTowFeeCents(float DistanceKm, float TargetVehicleMassKg, bool bAfterHours);

	UFUNCTION(BlueprintPure, Category = "Cargo")
	const FCountyCargoBayConfig& GetBayConfig() const { return BayConfig; }

	UFUNCTION(BlueprintCallable, Category = "Cargo")
	void SetBayConfig(const FCountyCargoBayConfig& InConfig) { BayConfig = InConfig; }

	UFUNCTION(BlueprintPure, Category = "Cargo")
	const TArray<FCountyCargoItem>& GetCargoManifest() const { return CargoManifest; }

	UFUNCTION(BlueprintPure, Category = "Cargo")
	const FCountyCargoTelemetry& GetCargoTelemetry() const { return Telemetry; }

	UFUNCTION(BlueprintPure, Category = "Trailer")
	ECountyTrailerHitchClass GetVehicleHitchRating() const { return VehicleHitchRating; }

	UFUNCTION(BlueprintCallable, Category = "Trailer")
	void SetVehicleHitchRating(ECountyTrailerHitchClass NewRating) { VehicleHitchRating = NewRating; RecomputeTrailerMetrics(); }

	UFUNCTION(BlueprintPure, Category = "Trailer")
	const FCountyTrailerState& GetTrailerState() const { return TrailerState; }

	FCountyTrailerState& GetMutableTrailerState() { return TrailerState; }

	UFUNCTION(BlueprintPure, Category = "Tow")
	const FCountyTrailerHookupStatus& GetHookupStatus() const { return HookupStatus; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	FCountyCargoSimInput PendingSimInput;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Sim")
	bool bAutoTickSimulation = true;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo|Config")
	FCountyCargoBayConfig BayConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo")
	TArray<FCountyCargoItem> CargoManifest;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cargo|Telemetry")
	FCountyCargoTelemetry Telemetry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	ECountyTrailerHitchClass VehicleHitchRating = ECountyTrailerHitchClass::Class3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Trailer")
	FCountyTrailerState TrailerState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tow")
	FCountyTrailerHookupStatus HookupStatus;
};
