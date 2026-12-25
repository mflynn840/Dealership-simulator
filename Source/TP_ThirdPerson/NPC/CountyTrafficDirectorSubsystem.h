// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyTrafficDirectorSubsystem.generated.h"

/** Logical county districts represented in the ambient road and commuter graph. */
UENUM(BlueprintType)
enum class ECountyTrafficDistrict : uint8
{
	Civic UMETA(DisplayName="Civic"),
	MainStreet UMETA(DisplayName="Main Street"),
	Residential UMETA(DisplayName="Residential"),
	Industrial UMETA(DisplayName="Industrial"),
	Roadside UMETA(DisplayName="Roadside"),
	RuralGateway UMETA(DisplayName="Rural Gateway"),
	Lakefront UMETA(DisplayName="Lakefront"),
	HighwayCorridor UMETA(DisplayName="Highway Corridor")
};

/** Functional classification of an individual directed traffic lane. */
UENUM(BlueprintType)
enum class ECountyLaneType : uint8
{
	Driving UMETA(DisplayName="Driving"),
	TurningLeft UMETA(DisplayName="Turning Left"),
	TurningRight UMETA(DisplayName="Turning Right"),
	BusOnly UMETA(DisplayName="Bus Only"),
	EmergencyShoulder UMETA(DisplayName="Emergency Shoulder"),
	BikeLane UMETA(DisplayName="Bike Lane"),
	ParkingAccess UMETA(DisplayName="Parking Access"),
	ServiceAlley UMETA(DisplayName="Service Alley")
};

/** Legal turning maneuvers permitted at the outbound end of a lane. */
UENUM(BlueprintType)
enum class ECountyLaneTurnPermission : uint8
{
	StraightOnly UMETA(DisplayName="Straight Only"),
	LeftOnly UMETA(DisplayName="Left Only"),
	RightOnly UMETA(DisplayName="Right Only"),
	StraightOrLeft UMETA(DisplayName="Straight Or Left"),
	StraightOrRight UMETA(DisplayName="Straight Or Right"),
	AllDirections UMETA(DisplayName="All Directions"),
	UTurnAllowed UMETA(DisplayName="U-Turn Allowed"),
	NoEntry UMETA(DisplayName="No Entry")
};

/** Speed and enforcement zone modifiers applied to a road segment. */
UENUM(BlueprintType)
enum class ECountyRoadZoneType : uint8
{
	Standard UMETA(DisplayName="Standard"),
	SchoolZone UMETA(DisplayName="School Zone"),
	WorkZone UMETA(DisplayName="Work Zone"),
	DowntownSlow UMETA(DisplayName="Downtown Slow"),
	Highway UMETA(DisplayName="Highway"),
	ResidentialCalm UMETA(DisplayName="Residential Calm"),
	LoadingZone UMETA(DisplayName="Loading Zone"),
	Bridge UMETA(DisplayName="Bridge")
};

/** Control regime governing right-of-way at an intersection node. */
UENUM(BlueprintType)
enum class ECountySignalControlType : uint8
{
	Uncontrolled UMETA(DisplayName="Uncontrolled"),
	YieldControlled UMETA(DisplayName="Yield Controlled"),
	TwoWayStop UMETA(DisplayName="Two-Way Stop"),
	FourWayStop UMETA(DisplayName="Four-Way Stop"),
	FixedCycleLight UMETA(DisplayName="Fixed-Cycle Light"),
	ActuatedLight UMETA(DisplayName="Actuated Light"),
	Roundabout UMETA(DisplayName="Roundabout")
};

/** Active phase of a signalized intersection controller. */
UENUM(BlueprintType)
enum class ECountySignalPhase : uint8
{
	NorthSouthGreen UMETA(DisplayName="N/S Green"),
	NorthSouthYellow UMETA(DisplayName="N/S Yellow"),
	AllRedAfterNS UMETA(DisplayName="All-Red After N/S"),
	NorthSouthProtectedLeft UMETA(DisplayName="N/S Protected Left"),
	EastWestGreen UMETA(DisplayName="E/W Green"),
	EastWestYellow UMETA(DisplayName="E/W Yellow"),
	AllRedAfterEW UMETA(DisplayName="All-Red After E/W"),
	EastWestProtectedLeft UMETA(DisplayName="E/W Protected Left"),
	PedestrianScramble UMETA(DisplayName="Pedestrian Scramble"),
	EmergencyPreemptNS UMETA(DisplayName="Emergency Preempt N/S"),
	EmergencyPreemptEW UMETA(DisplayName="Emergency Preempt E/W")
};

/** Per-approach signal lamp aspect queried by AI agents and visual signal heads. */
UENUM(BlueprintType)
enum class ECountySignalAspect : uint8
{
	Red UMETA(DisplayName="Red"),
	Yellow UMETA(DisplayName="Yellow"),
	Green UMETA(DisplayName="Green"),
	ProtectedLeftGreen UMETA(DisplayName="Protected Left Green"),
	ProtectedLeftYellow UMETA(DisplayName="Protected Left Yellow"),
	FlashingRed UMETA(DisplayName="Flashing Red"),
	FlashingYellow UMETA(DisplayName="Flashing Yellow")
};

/** Vehicle archetype pool spawned by the ambient traffic director. */
UENUM(BlueprintType)
enum class ECountyTrafficVehicleArchetype : uint8
{
	Sedan UMETA(DisplayName="Sedan"),
	SUV UMETA(DisplayName="SUV"),
	Pickup UMETA(DisplayName="Pickup"),
	Van UMETA(DisplayName="Van"),
	Semi UMETA(DisplayName="Semi Truck"),
	Bus UMETA(DisplayName="Transit Bus"),
	Sports UMETA(DisplayName="Sports Car"),
	Patrol UMETA(DisplayName="Police Patrol"),
	Ambulance UMETA(DisplayName="Ambulance"),
	Tractor UMETA(DisplayName="Farm Tractor")
};

/** High-level behavioral state of an ambient road vehicle agent. */
UENUM(BlueprintType)
enum class ECountyTrafficAgentMode : uint8
{
	Cruising UMETA(DisplayName="Cruising"),
	Yielding UMETA(DisplayName="Yielding"),
	WaitingAtStop UMETA(DisplayName="Waiting At Stop"),
	WaitingAtSignal UMETA(DisplayName="Waiting At Signal"),
	ChangingLane UMETA(DisplayName="Changing Lane"),
	Turning UMETA(DisplayName="Turning"),
	PullingOverForSiren UMETA(DisplayName="Pulling Over For Siren"),
	SearchingParking UMETA(DisplayName="Searching Parking"),
	Parked UMETA(DisplayName="Parked"),
	Stalled UMETA(DisplayName="Stalled"),
	AwaitingTow UMETA(DisplayName="Awaiting Tow"),
	Despawned UMETA(DisplayName="Despawned")
};

/** Simulation fidelity tier determined by distance to the observer camera/player. */
UENUM(BlueprintType)
enum class ECountyTrafficLODTier : uint8
{
	Full UMETA(DisplayName="Full"),
	Reduced UMETA(DisplayName="Reduced"),
	Virtual UMETA(DisplayName="Virtual")
};

/** Geometry and reservation class for a county parking stall. */
UENUM(BlueprintType)
enum class ECountyParkingStallType : uint8
{
	Parallel UMETA(DisplayName="Parallel"),
	Angled UMETA(DisplayName="Angled"),
	Perpendicular UMETA(DisplayName="Perpendicular"),
	Compact UMETA(DisplayName="Compact"),
	Handicapped UMETA(DisplayName="Handicapped"),
	LoadingBay UMETA(DisplayName="Loading Bay"),
	EVCharging UMETA(DisplayName="EV Charging"),
	EmergencyOnly UMETA(DisplayName="Emergency Only")
};

/** 24-hour daily routine activity phase for ambient NPC commuters. */
UENUM(BlueprintType)
enum class ECountyCommuterActivity : uint8
{
	Sleep UMETA(DisplayName="Sleep"),
	CommuteWork UMETA(DisplayName="Commute To Work"),
	WorkShift UMETA(DisplayName="Work Shift"),
	Lunch UMETA(DisplayName="Lunch"),
	Errands UMETA(DisplayName="Errands"),
	Leisure UMETA(DisplayName="Leisure"),
	CommuteHome UMETA(DisplayName="Commute Home")
};

/** Core wellness needs tracked for each commuter resident. */
UENUM(BlueprintType)
enum class ECountyCommuterNeedType : uint8
{
	Hunger UMETA(DisplayName="Hunger"),
	Energy UMETA(DisplayName="Energy"),
	Social UMETA(DisplayName="Social"),
	Safety UMETA(DisplayName="Safety"),
	Fun UMETA(DisplayName="Fun")
};

/** Emotional tone attached to propagated neighborhood gossip. */
UENUM(BlueprintType)
enum class ECountyGossipSentiment : uint8
{
	Positive UMETA(DisplayName="Positive"),
	Neutral UMETA(DisplayName="Neutral"),
	Negative UMETA(DisplayName="Negative"),
	Urgent UMETA(DisplayName="Urgent"),
	Scandal UMETA(DisplayName="Scandal")
};

/** Subject domain of a rumor packet circulating across the relationship graph. */
UENUM(BlueprintType)
enum class ECountyGossipTopic : uint8
{
	BusinessService UMETA(DisplayName="Business Service"),
	TrafficIncident UMETA(DisplayName="Traffic Incident"),
	PriceChange UMETA(DisplayName="Price Change"),
	CrimeRumor UMETA(DisplayName="Crime Rumor"),
	CivicEvent UMETA(DisplayName="Civic Event"),
	WeatherAlert UMETA(DisplayName="Weather Alert"),
	PersonalBond UMETA(DisplayName="Personal Bond")
};

/** Marked pedestrian crosswalk attached to a road segment. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRoadCrosswalk
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 CrosswalkId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 SegmentId = INDEX_NONE;

	/** Normalized position along the segment from 0 (start) to 1 (end). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float NormalizedPosition = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float WidthMeters = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 WaitingPedestrians = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	bool bSignalized = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	bool bWalkPhaseActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	FVector WorldCenter = FVector::ZeroVector;
};

/** Individual curb or lot parking stall registered across the 8 county districts. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyParkingStall
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	int32 StallId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	ECountyTrafficDistrict District = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	int32 SegmentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	ECountyParkingStallType StallType = ECountyParkingStallType::Parallel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	FVector WorldPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	float HeadingDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	bool bOccupied = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	int32 ReservedByAgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	int32 HourlyFeeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	int32 MaxStayMinutes = 120;

	/** Compatible length limit in meters (e.g. 4.6 compact, 6.2 standard, 16.0 loading bay). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Parking")
	float MaxVehicleLengthMeters = 6.2f;
};

/** Physical road segment connecting two intersection nodes. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRoadSegment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 SegmentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	FName SegmentName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	ECountyTrafficDistrict District = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 StartIntersectionId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 EndIntersectionId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	FVector StartPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	FVector EndPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float LengthMeters = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float BaseSpeedLimitKmh = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float ActiveSpeedLimitKmh = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	ECountyRoadZoneType ZoneType = ECountyRoadZoneType::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 ForwardLaneCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	int32 ReverseLaneCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float ShoulderWidthMeters = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float RoadGradePercent = 0.0f;

	/** Surface roughness 0 (smooth asphalt) to 1 (washed-out gravel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	float SurfaceRoughness = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	bool bIsOpen = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	bool bHasSidewalks = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Road")
	TArray<FCountyRoadCrosswalk> Crosswalks;
};

/** Directed traffic lane belonging to a road segment with connectivity and merge rules. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLaneDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 LaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 SegmentId = INDEX_NONE;

	/** 0 is rightmost lane in the direction of travel, increasing leftward toward the centerline. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 LaneIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	bool bForwardDirection = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	ECountyLaneType LaneType = ECountyLaneType::Driving;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	ECountyLaneTurnPermission TurnPermission = ECountyLaneTurnPermission::AllDirections;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	float WidthMeters = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	float LengthMeters = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	float SpeedLimitKmh = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 LeftNeighborLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 RightNeighborLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	TArray<int32> OutboundLaneIds;

	/** Higher priority wins merges and yield conflicts (e.g. arterial=2, side street=1, ramp=0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 YieldPriority = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 MergeTargetLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	bool bMustYieldAtEnd = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Lane")
	int32 CurrentOccupancy = 0;
};

/** Single vehicle waiting inside a 4-way stop FIFO queue. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySignalStopQueueEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 AgentId = INDEX_NONE;

	/** Cardinal approach index: 0=North, 1=East, 2=South, 3=West. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 ApproachDirection = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float ArrivalTimeSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float WaitTimeSeconds = 0.0f;

	/** Intended maneuver: -1=Left, 0=Straight, 1=Right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 IntendedTurn = 0;
};

/** Timing profile for fixed-cycle and actuated intersection controllers. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySignalPhaseTiming
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float NorthSouthGreenSeconds = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float EastWestGreenSeconds = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float ProtectedLeftSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float YellowSeconds = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float AllRedClearanceSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float PedestrianScrambleSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float MinActuatedGreenSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float MaxActuatedGreenSeconds = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float PreemptionMaxHoldSeconds = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Signal")
	float FourWayStopClearanceSeconds = 2.6f;
};

/** Runtime state for a county intersection node and its signal/stop controller. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyIntersectionState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 IntersectionId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	FName IntersectionName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	ECountyTrafficDistrict District = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	FVector WorldPosition = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	ECountySignalControlType ControlType = ECountySignalControlType::FixedCycleLight;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	FCountySignalPhaseTiming Timing;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	ECountySignalPhase CurrentPhase = ECountySignalPhase::NorthSouthGreen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float PhaseElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float PhaseDurationSeconds = 22.0f;

	/** Pedestrian button presses per approach (0=N, 1=E, 2=S, 3=W). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	TArray<bool> PedestrianRequests;

	/** Loop detector vehicle counts per approach (0=N, 1=E, 2=S, 3=W). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	TArray<int32> ApproachDetectorCounts;

	/** Left-turn pocket detector counts per approach (0=N, 1=E, 2=S, 3=W). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	TArray<int32> LeftTurnDetectorCounts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	bool bEmergencyPreemptionActive = false;

	/** Pending preemption direction (0=N/S, 1=E/W, INDEX_NONE=none). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 PendingPreemptionAxis = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 ActivePreemptionAxis = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 PreemptionCallerAgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float PreemptionRemainingSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	TArray<FCountySignalStopQueueEntry> FourWayStopQueue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 ActiveClearanceAgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	float ClearanceElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 CompletedCycles = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	int32 VehiclesCleared = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Signal")
	TArray<int32> ConnectedSegmentIds;
};

/** Kinematic and IDM driving specifications for a vehicle archetype. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTrafficArchetypeSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	ECountyTrafficVehicleArchetype Archetype = ECountyTrafficVehicleArchetype::Sedan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float LengthMeters = 4.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float WidthMeters = 1.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float HeightMeters = 1.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float MaxSpeedMps = 36.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float IDMMaxAccelMps2 = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float IDMComfortDecelMps2 = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float MaxBrakingMps2 = 7.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float MinGapMeters = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float DesiredTimeHeadwaySeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float SpawnWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	bool bSirenCapable = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float CurbMassKg = 1550.0f;

	/** Mean probability per simulated hour of an unplanned mechanical stall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	float BreakdownChancePerHour = 0.002f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Vehicle")
	bool bRequiresWideParking = false;
};

/** Input parameters for a single Intelligent Driver Model (IDM) evaluation. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyIDMParameters
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float DesiredSpeedMps = 13.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float CurrentSpeedMps = 10.0f;

	/** Net bumper-to-bumper gap to lead vehicle or stop line in meters. Negative means overlap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float LeadGapMeters = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float LeadSpeedMps = 13.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float MaxAccelMps2 = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float ComfortDecelMps2 = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float MinGapMeters = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float DesiredTimeHeadwaySeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float AccelerationExponent = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	float MaxBrakingMps2 = 7.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|IDM")
	bool bHasLeadObstacle = true;
};

/** Input state describing a proposed adjacent-lane merge or overtake maneuver. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLaneChangeRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	int32 AgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	int32 FromLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	int32 ToLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float CurrentSpeedMps = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float CurrentLaneLeadGapMeters = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float CurrentLaneLeadSpeedMps = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float TargetLeadGapMeters = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float TargetLeadSpeedMps = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float TargetLagGapMeters = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float TargetLagSpeedMps = 12.0f;

	/** 0=discretionary overtake, 1=mandatory route turn or emergency yield. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|LaneChange")
	float Urgency = 0.25f;
};

/** Safety and incentive evaluation returned by the lane-change gap checker. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyLaneChangeResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|LaneChange")
	bool bSafeToChange = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|LaneChange")
	float RequiredLeadGapMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|LaneChange")
	float RequiredLagGapMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|LaneChange")
	float AccelerationAdvantageMps2 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|LaneChange")
	FString Reason;
};

/** Runtime state for one ambient AI vehicle inside the traffic director pool. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTrafficAgentState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 AgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	ECountyTrafficVehicleArchetype Archetype = ECountyTrafficVehicleArchetype::Sedan;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	ECountyTrafficDistrict District = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 CurrentLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 TargetLaneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float LongitudinalMeters = 0.0f;

	/** Lateral offset from lane center in meters (-left, +right). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float LateralOffsetMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float SpeedMps = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float AccelerationMps2 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float HeadingDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	FVector WorldLocation = FVector::ZeroVector;

	/** Personality multiplier relative to posted speed limit (e.g. 0.88..1.12). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float DesiredSpeedFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	ECountyTrafficAgentMode Mode = ECountyTrafficAgentMode::Cruising;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	ECountyTrafficLODTier LODTier = ECountyTrafficLODTier::Full;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	bool bHazardLightsOn = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	bool bSirenActive = false;

	/** Turn indicator: -1=Left, 0=Off, 1=Right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 BlinkerState = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	bool bIsStalled = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	bool bTowRequested = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	FString BreakdownReason;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float StallElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 ReservedParkingStallId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float DwellRemainingSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	bool bIsEnqueuedAtFourWayStop = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float OdometerMeters = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 DriverCommuterId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	float DistanceToObserverCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Agent")
	int32 RandomSeed = 0;
};

/** Configuration controlling ambient vehicle pool density, LOD distances, and weather impact. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTrafficSpawnConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	int32 Seed = 202606;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	int32 TargetActiveVehicles = 36;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	int32 MaxFullLODVehicles = 16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	int32 MaxReducedLODVehicles = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	float FullLODRadiusCm = 14000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	float ReducedLODRadiusCm = 35000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	float SirenYieldRadiusMeters = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	bool bEnableRandomBreakdowns = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Config")
	bool bSchoolDayActive = true;
};

/** Aggregate LOD and operational telemetry across the ambient vehicle pool. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTrafficLODSummary
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 TotalAgents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 FullLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 ReducedLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 VirtualLODCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 ParkedCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 StalledCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 TowRequestedCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 ActiveSirenCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	float AverageMovingSpeedMps = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Stats")
	int32 TotalIntersectionClearances = 0;
};

/** Five wellness meters tracked per NPC commuter (0 = critical deficit, 100 = fully satisfied). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCommuterNeeds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	float Hunger = 78.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	float Energy = 82.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	float Social = 68.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	float Safety = 85.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	float Fun = 64.0f;
};

/** Household-scoped spending ledger in integer cents (no floating-point currency math). */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCommuterBudget
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int32 HouseholdId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 CashOnHandCents = 85000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 DailyAllowanceCents = 6500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 GroceryReserveCents = 3000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 TransitReserveCents = 1200;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 LeisureReserveCents = 2300;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 SpentTodayCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Traffic|Commuter")
	int64 HourlyWageCents = 2200;
};

/** Single scheduled activity block in a commuter's 24-hour routine. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCommuterScheduleSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float StartHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float EndHour = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyCommuterActivity Activity = ECountyCommuterActivity::Sleep;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyTrafficDistrict TargetDistrict = ECountyTrafficDistrict::Residential;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FName PreferredSiteId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float Importance = 0.8f;
};

/** Persistent profile and live routine state for an ambient county commuter NPC. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyCommuterProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	int32 CommuterId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	int32 HouseholdId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyTrafficDistrict HomeDistrict = ECountyTrafficDistrict::Residential;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyTrafficDistrict WorkDistrict = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FString Occupation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	int32 Age = 34;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float ShiftStartHour = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float ShiftLengthHours = 8.0f;

	/** 0..1 tendency to initiate social interactions and relay news. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float Sociability = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float GossipTendency = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float Reliability = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	bool bOwnsVehicle = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyCommuterActivity CurrentActivity = ECountyCommuterActivity::Sleep;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyCommuterActivity PreviousActivity = ECountyCommuterActivity::Sleep;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	ECountyTrafficDistrict CurrentDistrict = ECountyTrafficDistrict::Residential;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FCountyCommuterNeeds Needs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	FCountyCommuterBudget Budget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	TArray<FCountyCommuterScheduleSlot> Schedule;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	int32 AssignedVehicleAgentId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float CommuteProgress = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float Mood = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Commuter")
	float Stress = 20.0f;
};

/** Directed social affinity edge connecting two county commuters. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRelationshipEdge
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 FromCommuterId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 ToCommuterId = INDEX_NONE;

	/** -100 (hostile distrust) to +100 (deep trust). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float Trust = 15.0f;

	/** -100 (contempt) to +100 (high respect). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float Respect = 20.0f;

	/** 0 (strangers) to 100 (close confidants). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float Familiarity = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 InteractionCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float LastInteractionSimHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	TArray<int32> KnownRumorIds;
};

/** Rumor unit propagated across commuter social edges with hop decay and deduplication. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGossipPacket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 RumorId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	ECountyGossipTopic Topic = ECountyGossipTopic::CivicEvent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	ECountyGossipSentiment Sentiment = ECountyGossipSentiment::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 OriginCommuterId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	FName SubjectId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	FString SummaryText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float Intensity = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float Credibility = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 HopCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	int32 MaxHops = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float CreatedSimHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	float ExpirySimHour = 48.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Social")
	TArray<int32> HeardByCommuterIds;
};

/** Evaluated pedestrian foot-traffic density for a county district at a given hour. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDistrictFootTrafficSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	ECountyTrafficDistrict District = ECountyTrafficDistrict::MainStreet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	float SimHour = 12.0f;

	/** Normalized pedestrian density from 0 (deserted) to 1 (crowded peak). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	float Density01 = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	int32 EstimatedActivePedestrians = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	ECountyCommuterActivity DominantActivity = ECountyCommuterActivity::Errands;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	float RushFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Density")
	float WeatherModifier = 1.0f;
};

/** High-level snapshot summarizing the traffic, signal, commuter, and social world state. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTrafficSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	float SimHour = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 DayOfWeek = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 IntersectionCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 RoadSegmentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 LaneCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 ParkingStallCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 AvailableParkingCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 CommuterCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	int32 ActiveRumorCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Traffic|Snapshot")
	FCountyTrafficLODSummary LODSummary;
};

/**
 * World subsystem driving Enterprise County's ambient road network graph, intersection
 * signal controllers, Intelligent Driver Model (IDM) vehicle pool, parking stalls,
 * 24-hour NPC commuter routines, relationship edges, and gossip propagation.
 *
 * All core simulation math is exposed as pure static helpers so headless automation
 * tests can verify traffic physics, preemption, FIFO queues, schedules, and social
 * diffusion without spawning a full Unreal level or Chaos vehicle actors.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyTrafficDirectorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// ---- Pure Deterministic Simulation Helpers (headless-testable) ----

	/** Returns the kinematic, IDM, and spawn specification table entry for a vehicle archetype. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static FCountyTrafficArchetypeSpec GetArchetypeSpec(ECountyTrafficVehicleArchetype Archetype);

	/** Evaluates Intelligent Driver Model (IDM) longitudinal acceleration in m/s^2. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static float ComputeIDMAcceleration(const FCountyIDMParameters& Params);

	/** Computes reaction distance plus kinematic braking distance in meters for road conditions. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static float ComputeSafeStoppingDistance(float SpeedMps, float ReactionTimeSec, float MaxDecelMps2, float FrictionMultiplier = 1.0f);

	/** Evaluates whether an adjacent-lane change satisfies lead/lag safety gaps and incentive rules. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static FCountyLaneChangeResult EvaluateLaneChangeGap(const FCountyLaneChangeRequest& Request, const FCountyTrafficArchetypeSpec& Spec);

	/** Computes effective posted speed limit accounting for school/work zones, hour, and weather. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static float ComputeEffectiveSpeedLimitKmh(float BaseSpeedKmh, ECountyRoadZoneType ZoneType, float SimHour, float WeatherSpeedMultiplier, bool bSchoolDay);

	/** Maps distance from observer into Full, Reduced, or Virtual simulation fidelity tiers. */
	UFUNCTION(BlueprintPure, Category="Traffic|Model")
	static ECountyTrafficLODTier ComputeAgentLODTier(float DistanceCm, float FullRadiusCm, float ReducedRadiusCm, bool bEmergencyActive);

	/** Enqueues an arriving vehicle at a 4-way stop intersection in strict FIFO order. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Signal")
	static bool EnqueueFourWayStop(UPARAM(ref) FCountyIntersectionState& Intersection, int32 AgentId, int32 ApproachDirection, float ArrivalTimeSec, int32 IntendedTurn);

	/** Releases the front FIFO vehicle if the intersection clearance box is empty; returns agent ID or INDEX_NONE. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Signal")
	static int32 PollFourWayStopRelease(UPARAM(ref) FCountyIntersectionState& Intersection);

	/** Advances a signal/stop controller by DeltaSeconds, handling actuation, ped scramble, and preemption. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Signal")
	static void AdvanceSignalController(UPARAM(ref) FCountyIntersectionState& Intersection, float DeltaSeconds, float SimTimeSeconds);

	/** Queries the signal lamp aspect visible to an approach (0=N, 1=E, 2=S, 3=W). */
	UFUNCTION(BlueprintPure, Category="Traffic|Signal")
	static ECountySignalAspect QuerySignalAspectForApproach(const FCountyIntersectionState& Intersection, int32 ApproachDirection, bool bProtectedLeftLane);

	/** Initiates a safe emergency preemption transition toward axis (0=N/S, 1=E/W). */
	UFUNCTION(BlueprintCallable, Category="Traffic|Signal")
	static bool ApplyEmergencyPreemption(UPARAM(ref) FCountyIntersectionState& Intersection, int32 PriorityAxis, int32 CallerAgentId, float HoldSeconds);

	/** Builds a realistic 24-hour routine schedule for a commuter given shift timing and districts. */
	UFUNCTION(BlueprintPure, Category="Traffic|Commuter")
	static TArray<FCountyCommuterScheduleSlot> BuildDefaultCommuterSchedule(float ShiftStartHour, float ShiftLengthHours, ECountyTrafficDistrict HomeDistrict, ECountyTrafficDistrict WorkDistrict, bool bIsWeekend);

	/** Resolves the active commuter routine phase for a given simulated hour and day-of-week (0=Sun..6=Sat). */
	UFUNCTION(BlueprintPure, Category="Traffic|Commuter")
	static ECountyCommuterActivity ComputeCommuterActivityForHour(const FCountyCommuterProfile& Profile, float SimHour, int32 DayOfWeek);

	/** Integrates commuter wellness needs, stress, and composite mood over DeltaHours. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Commuter")
	static void TickCommuterNeedsAndMood(UPARAM(ref) FCountyCommuterProfile& Profile, float DeltaHours, float DistrictSafety01, float WeatherComfort01);

	/** Evaluates normalized pedestrian foot-traffic density for one district at a given hour. */
	UFUNCTION(BlueprintPure, Category="Traffic|Density")
	static FCountyDistrictFootTrafficSample EvaluateDistrictFootTraffic(ECountyTrafficDistrict District, float SimHour, int32 DayOfWeek, float WeatherRainIntensity01);

	/** Updates directed relationship scores while keeping trust/respect within [-100,100] and familiarity [0,100]. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Social")
	static void UpdateRelationshipFromInteraction(UPARAM(ref) FCountyRelationshipEdge& Edge, float TrustDelta, float RespectDelta, float FamiliarityDelta, float SimHour);

	/** Attempts one gossip relay step from Speaker to Listener, returning true if the rumor propagated. */
	static bool PropagateGossipStep(
		const FCountyGossipPacket& SourcePacket,
		const FCountyCommuterProfile& Speaker,
		const FCountyCommuterProfile& Listener,
		FCountyRelationshipEdge& SpeakerToListenerEdge,
		float SimHour,
		FRandomStream& Rng,
		FCountyGossipPacket& OutRelayedPacket);

	/** Returns a readable display label for a district enum value. */
	UFUNCTION(BlueprintPure, Category="Traffic|Road")
	static FString GetDistrictDisplayName(ECountyTrafficDistrict District);

	/** Returns a canonical anchor coordinate for a district in county world centimeters. */
	UFUNCTION(BlueprintPure, Category="Traffic|Road")
	static FVector GetDistrictCenterLocation(ECountyTrafficDistrict District);

	// ---- World Subsystem Runtime Control & Queries ----

	/** Generates the deterministic 8-district road graph, intersections, stalls, commuters, and vehicle pool. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	void InitializeCountyNetwork(int32 Seed = 202606);

	/** Rebuilds the entire traffic and commuter world using a new seed and configuration. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	void ResetWithConfig(const FCountyTrafficSpawnConfig& NewConfig);

	/** Advances signals, AI vehicles, LOD tiers, commuters, needs, and social gossip for DeltaSeconds. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	void AdvanceTrafficSimulation(float DeltaSeconds, float SimHour, int32 DayOfWeek, float WeatherRainIntensity01, const FVector& ObserverLocation);

	/** Requests emergency-vehicle signal preemption at a specific intersection. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool RequestIntersectionPreemption(int32 IntersectionId, int32 PriorityAxis, int32 CallerAgentId, float HoldSeconds = 18.0f);

	/** Clears an active emergency preemption early once the emergency vehicle clears the junction. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool ClearIntersectionPreemption(int32 IntersectionId);

	/** Presses the pedestrian crossing call button for an intersection approach (0=N, 1=E, 2=S, 3=W). */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool RequestPedestrianCrossing(int32 IntersectionId, int32 ApproachDirection);

	/** Forces an active ambient vehicle to stall with hazard lights and optional tow request. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool TriggerVehicleBreakdown(int32 AgentId, const FString& Reason, bool bRequestTow);

	/** Marks a stalled vehicle as awaiting tow service dispatch. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool RequestTowService(int32 AgentId);

	/** Clears a stalled vehicle after tow recovery and returns it to normal service or despawn. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool CompleteTowService(int32 AgentId, bool bRepairInPlace);

	/** Toggles active emergency siren on a Patrol or Ambulance agent. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Runtime")
	bool SetAgentSirenActive(int32 AgentId, bool bActive);

	/** Locates the nearest unoccupied, compatible parking stall inside a district. */
	UFUNCTION(BlueprintPure, Category="Traffic|Parking")
	int32 FindAvailableParkingStall(ECountyTrafficDistrict District, const FVector& NearLocation, float VehicleLengthMeters, bool bAllowPaid = true) const;

	/** Reserves a parking stall for a specific ambient vehicle agent. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Parking")
	bool ReserveParkingStall(int32 StallId, int32 AgentId);

	/** Releases a parking stall reservation and marks it unoccupied. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Parking")
	bool ReleaseParkingStall(int32 StallId);

	/** Injects a new rumor packet into the commuter social graph and returns its assigned RumorId. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Social")
	int32 PostGossipRumor(int32 OriginCommuterId, ECountyGossipTopic Topic, ECountyGossipSentiment Sentiment, FName SubjectId, const FString& SummaryText, float Credibility = 0.85f, float LifetimeHours = 36.0f);

	/** Executes one social gossip diffusion step across eligible edges; returns total new relays. */
	UFUNCTION(BlueprintCallable, Category="Traffic|Social")
	int32 RunGossipRound(float SimHour);

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetIntersectionState(int32 IntersectionId, FCountyIntersectionState& OutState) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetRoadSegment(int32 SegmentId, FCountyRoadSegment& OutSegment) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetLaneDefinition(int32 LaneId, FCountyLaneDefinition& OutLane) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetAgentState(int32 AgentId, FCountyTrafficAgentState& OutAgent) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	TArray<FCountyTrafficAgentState> GetAgentsInDistrict(ECountyTrafficDistrict District) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetCommuterProfile(int32 CommuterId, FCountyCommuterProfile& OutProfile) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool GetRelationshipEdge(int32 FromCommuterId, int32 ToCommuterId, FCountyRelationshipEdge& OutEdge) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	TArray<FCountyGossipPacket> GetActiveRumors() const { return ActiveRumors; }

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	TArray<FCountyDistrictFootTrafficSample> GetAllDistrictFootTraffic(float SimHour, int32 DayOfWeek, float WeatherRainIntensity01) const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	FCountyTrafficLODSummary GetLODSummary() const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	FCountyTrafficSnapshot BuildSnapshot() const;

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	bool IsNetworkInitialized() const { return bInitialized; }

	UFUNCTION(BlueprintPure, Category="Traffic|Query")
	const FCountyTrafficSpawnConfig& GetSpawnConfig() const { return Config; }

	/** Read-only accessors for inspection and tests. */
	const TArray<FCountyIntersectionState>& GetAllIntersections() const { return Intersections; }
	const TArray<FCountyRoadSegment>& GetAllRoadSegments() const { return RoadSegments; }
	const TArray<FCountyLaneDefinition>& GetAllLanes() const { return Lanes; }
	const TArray<FCountyParkingStall>& GetAllParkingStalls() const { return ParkingStalls; }
	const TArray<FCountyTrafficAgentState>& GetAllAgents() const { return Agents; }
	const TArray<FCountyCommuterProfile>& GetAllCommuters() const { return Commuters; }
	const TArray<FCountyRelationshipEdge>& GetAllRelationships() const { return Relationships; }

private:
	void BuildRoadGraphAndIntersections();
	void AddIntersectionNode(int32 Id, FName Name, ECountyTrafficDistrict District, const FVector& Pos, ECountySignalControlType ControlType);
	void AddBidirectionalRoad(
		int32 StartId,
		int32 EndId,
		FName Name,
		ECountyTrafficDistrict District,
		float BaseSpeedKmh,
		ECountyRoadZoneType ZoneType,
		int32 ForwardLanes,
		int32 ReverseLanes,
		bool bAddCrosswalks,
		int32 YieldPriority);
	void LinkLaneConnectivity();
	void BuildParkingStalls();
	void SeedCommutersAndRelationships();
	void SpawnInitialVehiclePool();
	ECountyTrafficVehicleArchetype PickWeightedArchetype();
	FVector EvaluateLaneWorldPosition(const FCountyLaneDefinition& Lane, float LongitudinalMeters, float LateralOffsetMeters, float& OutHeadingDeg) const;
	void UpdateVehicleAgents(float DeltaSeconds, float SimHour, float WeatherSpeedMultiplier, const FVector& ObserverLocation);
	void UpdateCommuters(float DeltaSeconds, float SimHour, int32 DayOfWeek, float WeatherRainIntensity01);
	void RecomputeVehicleLODTiers(const FVector& ObserverLocation);
	int32 FindApproachDirection(const FCountyIntersectionState& Intersection, const FCountyRoadSegment& Segment) const;
	int32 FindRelationshipIndex(int32 FromId, int32 ToId) const;
	int32 FindIntersectionIndex(int32 IntersectionId) const;
	int32 FindSegmentIndex(int32 SegmentId) const;
	int32 FindLaneIndex(int32 LaneId) const;
	int32 FindAgentIndex(int32 AgentId) const;
	int32 FindStallIndex(int32 StallId) const;
	int32 FindCommuterIndex(int32 CommuterId) const;

	bool bInitialized = false;
	FCountyTrafficSpawnConfig Config;
	FRandomStream Rng;

	float SimClockSeconds = 0.0f;
	float LastSimHour = 8.0f;
	int32 LastDayOfWeek = 1;
	float GossipAccumulatorSeconds = 0.0f;

	int32 NextSegmentId = 1;
	int32 NextLaneId = 1;
	int32 NextCrosswalkId = 1;
	int32 NextStallId = 1;
	int32 NextAgentId = 1;
	int32 NextRumorId = 1;

	TArray<FCountyIntersectionState> Intersections;
	TArray<FCountyRoadSegment> RoadSegments;
	TArray<FCountyLaneDefinition> Lanes;
	TArray<FCountyParkingStall> ParkingStalls;
	TArray<FCountyTrafficAgentState> Agents;
	TArray<FCountyCommuterProfile> Commuters;
	TArray<FCountyRelationshipEdge> Relationships;
	TArray<FCountyGossipPacket> ActiveRumors;
};
