// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPC/CountyTrafficDirectorSubsystem.h"

#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

namespace CountyTrafficInternal
{
	constexpr float KmhToMps = 1.0f / 3.6f;
	constexpr float MetersToCm = 100.0f;
	constexpr float CmToMeters = 0.01f;

	float NormalizeHour(float Hour)
	{
		float Wrapped = FMath::Fmod(Hour, 24.0f);
		if (Wrapped < 0.0f)
		{
			Wrapped += 24.0f;
		}
		return Wrapped;
	}

	bool IsHourInWindow(float Hour, float StartHour, float EndHour)
	{
		const float H = NormalizeHour(Hour);
		const float S = NormalizeHour(StartHour);
		const float E = NormalizeHour(EndHour);
		if (S <= E)
		{
			return H >= S && H < E;
		}
		return H >= S || H < E;
	}

	float ComputeGaussianPeak(float Hour, float PeakHour, float HalfWidthHours)
	{
		const float Wrapped = NormalizeHour(Hour);
		float Diff = FMath::Abs(Wrapped - PeakHour);
		if (Diff > 12.0f)
		{
			Diff = 24.0f - Diff;
		}
		const float Ratio = Diff / FMath::Max(0.25f, HalfWidthHours);
		return FMath::Exp(-0.5f * Ratio * Ratio);
	}

	float ComputeRoadZoneMultiplier(ECountyRoadZoneType ZoneType, float BaseSpeedKmh, float SimHour, bool bSchoolDay)
	{
		switch (ZoneType)
		{
		case ECountyRoadZoneType::SchoolZone:
		{
			const bool bMorningBell = IsHourInWindow(SimHour, 7.5f, 9.0f);
			const bool bAfternoonBell = IsHourInWindow(SimHour, 14.5f, 16.0f);
			if (bSchoolDay && (bMorningBell || bAfternoonBell))
			{
				return FMath::Min(1.0f, 32.0f / FMath::Max(1.0f, BaseSpeedKmh));
			}
			return 1.0f;
		}
		case ECountyRoadZoneType::WorkZone:
			return 0.70f;
		case ECountyRoadZoneType::DowntownSlow:
			return FMath::Min(1.0f, 40.0f / FMath::Max(1.0f, BaseSpeedKmh));
		case ECountyRoadZoneType::ResidentialCalm:
			return FMath::Min(1.0f, 36.0f / FMath::Max(1.0f, BaseSpeedKmh));
		case ECountyRoadZoneType::LoadingZone:
			return FMath::Min(1.0f, 24.0f / FMath::Max(1.0f, BaseSpeedKmh));
		case ECountyRoadZoneType::Bridge:
			return 0.88f;
		case ECountyRoadZoneType::Highway:
		case ECountyRoadZoneType::Standard:
		default:
			return 1.0f;
		}
	}

	const TCHAR* PickArchetypeBreakdownReason(ECountyTrafficVehicleArchetype Archetype, FRandomStream& Stream)
	{
		static const TCHAR* GeneralReasons[] = {
			TEXT("Overheated radiator"),
			TEXT("Flat front tire"),
			TEXT("Alternator fault"),
			TEXT("Out of fuel"),
			TEXT("Stalled ignition coil")
		};
		static const TCHAR* HeavyReasons[] = {
			TEXT("Air brake pressure drop"),
			TEXT("Turbo boost hose split"),
			TEXT("Hydraulic line leak"),
			TEXT("Deflated dual rear tire")
		};
		if (Archetype == ECountyTrafficVehicleArchetype::Semi ||
			Archetype == ECountyTrafficVehicleArchetype::Bus ||
			Archetype == ECountyTrafficVehicleArchetype::Tractor)
		{
			const int32 Idx = Stream.RandRange(0, UE_ARRAY_COUNT(HeavyReasons) - 1);
			return HeavyReasons[Idx];
		}
		const int32 Idx = Stream.RandRange(0, UE_ARRAY_COUNT(GeneralReasons) - 1);
		return GeneralReasons[Idx];
	}

	FCountyTrafficArchetypeSpec MakeSpec(
		ECountyTrafficVehicleArchetype Archetype,
		const TCHAR* DisplayName,
		float LengthM,
		float WidthM,
		float HeightM,
		float MaxSpeedMps,
		float MaxAccel,
		float ComfortDecel,
		float MaxBrake,
		float MinGapM,
		float HeadwayS,
		float Weight,
		bool bSiren,
		float MassKg,
		float BreakdownRate,
		bool bWideParking)
	{
		FCountyTrafficArchetypeSpec Spec;
		Spec.Archetype = Archetype;
		Spec.DisplayName = DisplayName;
		Spec.LengthMeters = LengthM;
		Spec.WidthMeters = WidthM;
		Spec.HeightMeters = HeightM;
		Spec.MaxSpeedMps = MaxSpeedMps;
		Spec.IDMMaxAccelMps2 = MaxAccel;
		Spec.IDMComfortDecelMps2 = ComfortDecel;
		Spec.MaxBrakingMps2 = MaxBrake;
		Spec.MinGapMeters = MinGapM;
		Spec.DesiredTimeHeadwaySeconds = HeadwayS;
		Spec.SpawnWeight = Weight;
		Spec.bSirenCapable = bSiren;
		Spec.CurbMassKg = MassKg;
		Spec.BreakdownChancePerHour = BreakdownRate;
		Spec.bRequiresWideParking = bWideParking;
		return Spec;
	}

	float ComputePhaseDuration(const FCountyIntersectionState& Intersection, ECountySignalPhase Phase)
	{
		const FCountySignalPhaseTiming& T = Intersection.Timing;
		switch (Phase)
		{
		case ECountySignalPhase::NorthSouthGreen:
			return FMath::Max(6.0f, T.NorthSouthGreenSeconds);
		case ECountySignalPhase::EastWestGreen:
			return FMath::Max(6.0f, T.EastWestGreenSeconds);
		case ECountySignalPhase::NorthSouthProtectedLeft:
		case ECountySignalPhase::EastWestProtectedLeft:
			return FMath::Max(4.0f, T.ProtectedLeftSeconds);
		case ECountySignalPhase::NorthSouthYellow:
		case ECountySignalPhase::EastWestYellow:
			return FMath::Max(2.5f, T.YellowSeconds);
		case ECountySignalPhase::AllRedAfterNS:
		case ECountySignalPhase::AllRedAfterEW:
			return FMath::Max(1.0f, T.AllRedClearanceSeconds);
		case ECountySignalPhase::PedestrianScramble:
			return FMath::Max(6.0f, T.PedestrianScrambleSeconds);
		case ECountySignalPhase::EmergencyPreemptNS:
		case ECountySignalPhase::EmergencyPreemptEW:
			return FMath::Max(6.0f, T.PreemptionMaxHoldSeconds);
		default:
			return 15.0f;
		}
	}

	bool HasAnyPedestrianRequest(const FCountyIntersectionState& Intersection)
	{
		for (bool bPressed : Intersection.PedestrianRequests)
		{
			if (bPressed)
			{
				return true;
			}
		}
		return false;
	}

	int32 SumAxisDetectors(const TArray<int32>& Counts, int32 Axis)
	{
		if (Counts.Num() < 4)
		{
			return 0;
		}
		return (Axis == 0) ? (Counts[0] + Counts[2]) : (Counts[1] + Counts[3]);
	}

	void EnterPhase(FCountyIntersectionState& Intersection, ECountySignalPhase NextPhase)
	{
		Intersection.CurrentPhase = NextPhase;
		Intersection.PhaseElapsedSeconds = 0.0f;
		Intersection.PhaseDurationSeconds = ComputePhaseDuration(Intersection, NextPhase);
	}

	FString BuildCommuterDisplayName(int32 Index, FRandomStream& Stream)
	{
		static const TCHAR* FirstNames[] = {
			TEXT("Marcus"), TEXT("Elena"), TEXT("Devon"), TEXT("Hannah"),
			TEXT("Carlos"), TEXT("Priya"), TEXT("Caleb"), TEXT("Naomi"),
			TEXT("Trevor"), TEXT("Tessa"), TEXT("Jordan"), TEXT("Mina"),
			TEXT("Wyatt"), TEXT("Rosa"), TEXT("Owen"), TEXT("Keiko"),
			TEXT("Gabe"), TEXT("Claire"), TEXT("Darius"), TEXT("Lin"),
			TEXT("Benny"), TEXT("Simone"), TEXT("Noah"), TEXT("Avery")
		};
		static const TCHAR* LastNames[] = {
			TEXT("Holloway"), TEXT("Ramirez"), TEXT("Okafor"), TEXT("Kowalski"),
			TEXT("Sato"), TEXT("Delgado"), TEXT("Whitaker"), TEXT("Patel"),
			TEXT("Benson"), TEXT("Mercer"), TEXT("Chang"), TEXT("Gallagher"),
			TEXT("Brooks"), TEXT("Navarro"), TEXT("Harrington"), TEXT("Kim"),
			TEXT("Foster"), TEXT("Reyes"), TEXT("McAllister"), TEXT("Singh")
		};
		const int32 FIdx = (Index + Stream.RandRange(0, 7)) % UE_ARRAY_COUNT(FirstNames);
		const int32 LIdx = (Index * 3 + Stream.RandRange(0, 5)) % UE_ARRAY_COUNT(LastNames);
		return FString::Printf(TEXT("%s %s"), FirstNames[FIdx], LastNames[LIdx]);
	}

	const TCHAR* PickOccupationForDistrict(ECountyTrafficDistrict WorkDistrict, int32 Index)
	{
		switch (WorkDistrict)
		{
		case ECountyTrafficDistrict::Civic:
			return (Index % 3 == 0) ? TEXT("County Clerk") : ((Index % 3 == 1) ? TEXT("Court Bailiff") : TEXT("Dispatch Officer"));
		case ECountyTrafficDistrict::MainStreet:
			return (Index % 3 == 0) ? TEXT("Diner Cook") : ((Index % 3 == 1) ? TEXT("Grocer") : TEXT("Bank Teller"));
		case ECountyTrafficDistrict::Residential:
			return (Index % 2 == 0) ? TEXT("Remote Analyst") : TEXT("Home Nurse");
		case ECountyTrafficDistrict::Industrial:
			return (Index % 3 == 0) ? TEXT("Forklift Operator") : ((Index % 3 == 1) ? TEXT("Machinist") : TEXT("Fleet Mechanic"));
		case ECountyTrafficDistrict::Roadside:
			return (Index % 3 == 0) ? TEXT("Lot Salesperson") : ((Index % 3 == 1) ? TEXT("Service Advisor") : TEXT("Motel Desk Clerk"));
		case ECountyTrafficDistrict::RuralGateway:
			return (Index % 2 == 0) ? TEXT("Farmhand") : TEXT("Feed Co-op Driver");
		case ECountyTrafficDistrict::Lakefront:
			return (Index % 2 == 0) ? TEXT("Marina Attendant") : TEXT("Park Ranger");
		case ECountyTrafficDistrict::HighwayCorridor:
		default:
			return (Index % 2 == 0) ? TEXT("Freight Driver") : TEXT("Highway Inspector");
		}
	}

	void EnsureArraySizes(FCountyIntersectionState& Intersection)
	{
		if (Intersection.PedestrianRequests.Num() != 4)
		{
			Intersection.PedestrianRequests.Init(false, 4);
		}
		if (Intersection.ApproachDetectorCounts.Num() != 4)
		{
			Intersection.ApproachDetectorCounts.Init(0, 4);
		}
		if (Intersection.LeftTurnDetectorCounts.Num() != 4)
		{
			Intersection.LeftTurnDetectorCounts.Init(0, 4);
		}
	}
}

void UCountyTrafficDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	InitializeCountyNetwork(Config.Seed);
}

void UCountyTrafficDirectorSubsystem::Deinitialize()
{
	Intersections.Reset();
	RoadSegments.Reset();
	Lanes.Reset();
	ParkingStalls.Reset();
	Agents.Reset();
	Commuters.Reset();
	Relationships.Reset();
	ActiveRumors.Reset();
	bInitialized = false;
	Super::Deinitialize();
}

bool UCountyTrafficDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ============================================================================
// Pure Deterministic Simulation Helpers
// ============================================================================

FCountyTrafficArchetypeSpec UCountyTrafficDirectorSubsystem::GetArchetypeSpec(ECountyTrafficVehicleArchetype Archetype)
{
	using namespace CountyTrafficInternal;
	switch (Archetype)
	{
	case ECountyTrafficVehicleArchetype::Sedan:
		return MakeSpec(Archetype, TEXT("Sedan"), 4.6f, 1.85f, 1.44f, 38.0f, 2.2f, 2.3f, 7.8f, 2.2f, 1.45f, 28.0f, false, 1480.0f, 0.0018f, false);
	case ECountyTrafficVehicleArchetype::SUV:
		return MakeSpec(Archetype, TEXT("SUV"), 4.95f, 2.02f, 1.78f, 35.0f, 2.0f, 2.1f, 7.4f, 2.4f, 1.55f, 22.0f, false, 2120.0f, 0.0020f, false);
	case ECountyTrafficVehicleArchetype::Pickup:
		return MakeSpec(Archetype, TEXT("Pickup"), 5.55f, 2.08f, 1.88f, 34.0f, 1.9f, 2.0f, 7.0f, 2.6f, 1.65f, 18.0f, false, 2450.0f, 0.0022f, false);
	case ECountyTrafficVehicleArchetype::Van:
		return MakeSpec(Archetype, TEXT("Delivery Van"), 5.7f, 2.12f, 2.35f, 31.0f, 1.55f, 1.9f, 6.6f, 2.8f, 1.8f, 11.0f, false, 2780.0f, 0.0028f, true);
	case ECountyTrafficVehicleArchetype::Semi:
		return MakeSpec(Archetype, TEXT("Semi Truck"), 16.2f, 2.55f, 3.85f, 27.5f, 0.95f, 1.45f, 5.2f, 4.5f, 2.6f, 4.5f, false, 18500.0f, 0.0036f, true);
	case ECountyTrafficVehicleArchetype::Bus:
		return MakeSpec(Archetype, TEXT("Transit Bus"), 12.1f, 2.52f, 3.15f, 25.0f, 1.15f, 1.6f, 5.6f, 3.8f, 2.2f, 4.0f, false, 11800.0f, 0.0030f, true);
	case ECountyTrafficVehicleArchetype::Sports:
		return MakeSpec(Archetype, TEXT("Sports Coupe"), 4.45f, 1.92f, 1.28f, 48.0f, 3.2f, 2.8f, 9.2f, 2.1f, 1.25f, 5.5f, false, 1390.0f, 0.0026f, false);
	case ECountyTrafficVehicleArchetype::Patrol:
		return MakeSpec(Archetype, TEXT("Police Patrol"), 5.05f, 1.98f, 1.56f, 45.0f, 2.9f, 2.6f, 8.8f, 2.2f, 1.35f, 3.0f, true, 1980.0f, 0.0010f, false);
	case ECountyTrafficVehicleArchetype::Ambulance:
		return MakeSpec(Archetype, TEXT("Ambulance"), 6.45f, 2.38f, 2.75f, 36.0f, 1.9f, 2.0f, 6.8f, 3.0f, 1.75f, 1.8f, true, 4400.0f, 0.0011f, true);
	case ECountyTrafficVehicleArchetype::Tractor:
	default:
		return MakeSpec(ECountyTrafficVehicleArchetype::Tractor, TEXT("Farm Tractor"), 4.2f, 2.3f, 2.85f, 12.5f, 0.85f, 1.6f, 4.8f, 3.5f, 2.4f, 2.2f, false, 4800.0f, 0.0040f, true);
	}
}

float UCountyTrafficDirectorSubsystem::ComputeIDMAcceleration(const FCountyIDMParameters& Params)
{
	const float DesiredSpeed = FMath::Max(0.25f, Params.DesiredSpeedMps);
	const float CurrentSpeed = FMath::Max(0.0f, Params.CurrentSpeedMps);
	const float MaxAccel = FMath::Max(0.1f, Params.MaxAccelMps2);
	const float ComfortDecel = FMath::Max(0.2f, Params.ComfortDecelMps2);
	const float MaxBraking = FMath::Max(ComfortDecel, Params.MaxBrakingMps2);
	const float Exponent = FMath::Clamp(Params.AccelerationExponent, 1.0f, 8.0f);

	// Free-road term: a * [1 - (v / v0)^delta]
	const float SpeedRatio = CurrentSpeed / DesiredSpeed;
	const float FreeRoadTerm = 1.0f - FMath::Pow(FMath::Max(0.0f, SpeedRatio), Exponent);

	float InteractionTerm = 0.0f;
	if (Params.bHasLeadObstacle)
	{
		// Emergency overlap or near-zero bumper gap always commands maximum safe braking.
		if (Params.LeadGapMeters <= 0.05f)
		{
			return -MaxBraking;
		}

		const float SafeGap = FMath::Max(0.1f, Params.MinGapMeters);
		const float DeltaSpeed = CurrentSpeed - Params.LeadSpeedMps;
		const float SqrtAB = FMath::Sqrt(MaxAccel * ComfortDecel);
		const float DynamicDesiredGap = SafeGap + FMath::Max(
			0.0f,
			(CurrentSpeed * Params.DesiredTimeHeadwaySeconds) +
			(CurrentSpeed * DeltaSpeed) / (2.0f * FMath::Max(0.05f, SqrtAB)));

		const float Ratio = DynamicDesiredGap / FMath::Max(0.05f, Params.LeadGapMeters);
		InteractionTerm = FMath::Min(25.0f, Ratio * Ratio);
	}

	const float RawAccel = MaxAccel * (FreeRoadTerm - InteractionTerm);
	return FMath::Clamp(RawAccel, -MaxBraking, MaxAccel);
}

float UCountyTrafficDirectorSubsystem::ComputeSafeStoppingDistance(float SpeedMps, float ReactionTimeSec, float MaxDecelMps2, float FrictionMultiplier)
{
	const float V = FMath::Max(0.0f, SpeedMps);
	const float Reaction = FMath::Max(0.0f, ReactionTimeSec);
	const float EffectiveFriction = FMath::Clamp(FrictionMultiplier, 0.15f, 1.25f);
	const float EffectiveDecel = FMath::Max(0.5f, MaxDecelMps2 * EffectiveFriction);
	return (V * Reaction) + (V * V) / (2.0f * EffectiveDecel);
}

FCountyLaneChangeResult UCountyTrafficDirectorSubsystem::EvaluateLaneChangeGap(const FCountyLaneChangeRequest& Request, const FCountyTrafficArchetypeSpec& Spec)
{
	FCountyLaneChangeResult Result;
	const float Urgency = FMath::Clamp(Request.Urgency, 0.0f, 1.0f);
	const float UrgencyRelax = FMath::Lerp(1.0f, 0.62f, Urgency);

	const float Speed = FMath::Max(0.0f, Request.CurrentSpeedMps);
	const float LeadClosing = FMath::Max(0.0f, Speed - Request.TargetLeadSpeedMps);
	const float LagClosing = FMath::Max(0.0f, Request.TargetLagSpeedMps - Speed);

	// Minimum safe bumper-to-bumper clearances scale with vehicle length, headway, and closing speed.
	Result.RequiredLeadGapMeters =
		(Spec.MinGapMeters + Spec.LengthMeters * 0.45f + Speed * 0.45f + (LeadClosing * LeadClosing) / (2.0f * Spec.IDMComfortDecelMps2)) * UrgencyRelax;
	Result.RequiredLagGapMeters =
		(Spec.MinGapMeters + Spec.LengthMeters * 0.55f + Request.TargetLagSpeedMps * 0.55f + (LagClosing * LagClosing) / (2.0f * Spec.IDMComfortDecelMps2)) * UrgencyRelax;

	if (Request.ToLaneId == INDEX_NONE || Request.ToLaneId == Request.FromLaneId)
	{
		Result.Reason = TEXT("Invalid target lane");
		return Result;
	}

	if (Request.TargetLeadGapMeters < Result.RequiredLeadGapMeters)
	{
		Result.Reason = TEXT("Insufficient lead gap in target lane");
		return Result;
	}

	if (Request.TargetLagGapMeters < Result.RequiredLagGapMeters)
	{
		Result.Reason = TEXT("Insufficient lag gap for approaching vehicle");
		return Result;
	}

	// MOBIL-inspired incentive: compare IDM acceleration in current vs target lane.
	FCountyIDMParameters CurrentIDM;
	CurrentIDM.DesiredSpeedMps = FMath::Min(Spec.MaxSpeedMps, FMath::Max(12.0f, Speed + 4.0f));
	CurrentIDM.CurrentSpeedMps = Speed;
	CurrentIDM.LeadGapMeters = Request.CurrentLaneLeadGapMeters;
	CurrentIDM.LeadSpeedMps = Request.CurrentLaneLeadSpeedMps;
	CurrentIDM.MaxAccelMps2 = Spec.IDMMaxAccelMps2;
	CurrentIDM.ComfortDecelMps2 = Spec.IDMComfortDecelMps2;
	CurrentIDM.MinGapMeters = Spec.MinGapMeters;
	CurrentIDM.DesiredTimeHeadwaySeconds = Spec.DesiredTimeHeadwaySeconds;
	CurrentIDM.MaxBrakingMps2 = Spec.MaxBrakingMps2;

	FCountyIDMParameters TargetIDM = CurrentIDM;
	TargetIDM.LeadGapMeters = Request.TargetLeadGapMeters;
	TargetIDM.LeadSpeedMps = Request.TargetLeadSpeedMps;

	const float CurrentAccel = ComputeIDMAcceleration(CurrentIDM);
	const float TargetAccel = ComputeIDMAcceleration(TargetIDM);
	Result.AccelerationAdvantageMps2 = TargetAccel - CurrentAccel;

	// Mandatory maneuvers (urgency >= 0.75) bypass discretionary gain threshold.
	const float MinAdvantage = FMath::Lerp(0.35f, -0.45f, Urgency);
	if (Result.AccelerationAdvantageMps2 < MinAdvantage)
	{
		Result.Reason = TEXT("Insufficient speed advantage to justify merge");
		return Result;
	}

	// Verify approaching lag vehicle is not forced into harsh braking beyond comfort limit.
	FCountyIDMParameters LagIDM = CurrentIDM;
	LagIDM.CurrentSpeedMps = FMath::Max(0.0f, Request.TargetLagSpeedMps);
	LagIDM.LeadGapMeters = Request.TargetLagGapMeters;
	LagIDM.LeadSpeedMps = Speed;
	const float LagDecel = ComputeIDMAcceleration(LagIDM);
	if (LagDecel < -(Spec.IDMComfortDecelMps2 * 1.85f))
	{
		Result.Reason = TEXT("Merge would force harsh braking by trailing driver");
		return Result;
	}

	Result.bSafeToChange = true;
	Result.Reason = (Urgency >= 0.75f) ? TEXT("Mandatory lane change accepted") : TEXT("Safe overtake accepted");
	return Result;
}

float UCountyTrafficDirectorSubsystem::ComputeEffectiveSpeedLimitKmh(
	float BaseSpeedKmh,
	ECountyRoadZoneType ZoneType,
	float SimHour,
	float WeatherSpeedMultiplier,
	bool bSchoolDay)
{
	const float SafeBase = FMath::Max(10.0f, BaseSpeedKmh);
	const float ZoneMult = CountyTrafficInternal::ComputeRoadZoneMultiplier(ZoneType, SafeBase, SimHour, bSchoolDay);
	const float WeatherMult = FMath::Clamp(WeatherSpeedMultiplier, 0.45f, 1.05f);
	return FMath::Max(12.0f, SafeBase * ZoneMult * WeatherMult);
}

ECountyTrafficLODTier UCountyTrafficDirectorSubsystem::ComputeAgentLODTier(
	float DistanceCm,
	float FullRadiusCm,
	float ReducedRadiusCm,
	bool bEmergencyActive)
{
	// Active siren emergency units stay visible at least at Reduced tier beyond normal range.
	const float EffectiveFull = FMath::Max(1000.0f, FullRadiusCm) * (bEmergencyActive ? 1.35f : 1.0f);
	const float EffectiveReduced = FMath::Max(EffectiveFull + 1000.0f, ReducedRadiusCm) * (bEmergencyActive ? 1.35f : 1.0f);
	if (DistanceCm <= EffectiveFull)
	{
		return ECountyTrafficLODTier::Full;
	}
	if (DistanceCm <= EffectiveReduced)
	{
		return ECountyTrafficLODTier::Reduced;
	}
	return ECountyTrafficLODTier::Virtual;
}

bool UCountyTrafficDirectorSubsystem::EnqueueFourWayStop(
	FCountyIntersectionState& Intersection,
	int32 AgentId,
	int32 ApproachDirection,
	float ArrivalTimeSec,
	int32 IntendedTurn)
{
	if (AgentId == INDEX_NONE || Intersection.ActiveClearanceAgentId == AgentId)
	{
		return false;
	}
	for (const FCountySignalStopQueueEntry& Existing : Intersection.FourWayStopQueue)
	{
		if (Existing.AgentId == AgentId)
		{
			return false;
		}
	}

	FCountySignalStopQueueEntry Entry;
	Entry.AgentId = AgentId;
	Entry.ApproachDirection = ((ApproachDirection % 4) + 4) % 4;
	Entry.ArrivalTimeSeconds = ArrivalTimeSec;
	Entry.WaitTimeSeconds = 0.0f;
	Entry.IntendedTurn = FMath::Clamp(IntendedTurn, -1, 1);

	// Insert preserving strict FIFO arrival order (ties break by lower AgentId for determinism).
	int32 InsertIndex = Intersection.FourWayStopQueue.Num();
	for (int32 i = 0; i < Intersection.FourWayStopQueue.Num(); ++i)
	{
		const FCountySignalStopQueueEntry& Other = Intersection.FourWayStopQueue[i];
		if (ArrivalTimeSec < Other.ArrivalTimeSeconds ||
			(FMath::IsNearlyEqual(ArrivalTimeSec, Other.ArrivalTimeSeconds, 0.001f) && AgentId < Other.AgentId))
		{
			InsertIndex = i;
			break;
		}
	}
	Intersection.FourWayStopQueue.Insert(Entry, InsertIndex);
	return true;
}

int32 UCountyTrafficDirectorSubsystem::PollFourWayStopRelease(FCountyIntersectionState& Intersection)
{
	if (Intersection.ActiveClearanceAgentId != INDEX_NONE || Intersection.FourWayStopQueue.Num() == 0)
	{
		return INDEX_NONE;
	}

	const FCountySignalStopQueueEntry Next = Intersection.FourWayStopQueue[0];
	Intersection.FourWayStopQueue.RemoveAt(0);
	Intersection.ActiveClearanceAgentId = Next.AgentId;
	Intersection.ClearanceElapsedSeconds = 0.0f;
	return Next.AgentId;
}

bool UCountyTrafficDirectorSubsystem::ApplyEmergencyPreemption(
	FCountyIntersectionState& Intersection,
	int32 PriorityAxis,
	int32 CallerAgentId,
	float HoldSeconds)
{
	if (Intersection.ControlType != ECountySignalControlType::FixedCycleLight &&
		Intersection.ControlType != ECountySignalControlType::ActuatedLight)
	{
		return false;
	}

	const int32 NormalizedAxis = (PriorityAxis == 1) ? 1 : 0;
	Intersection.bEmergencyPreemptionActive = true;
	Intersection.PreemptionCallerAgentId = CallerAgentId;
	Intersection.PreemptionRemainingSeconds = FMath::Clamp(HoldSeconds, 4.0f, Intersection.Timing.PreemptionMaxHoldSeconds);

	const ECountySignalPhase DesiredPreemptPhase =
		(NormalizedAxis == 0) ? ECountySignalPhase::EmergencyPreemptNS : ECountySignalPhase::EmergencyPreemptEW;
	if (Intersection.CurrentPhase == DesiredPreemptPhase)
	{
		Intersection.ActivePreemptionAxis = NormalizedAxis;
		Intersection.PendingPreemptionAxis = INDEX_NONE;
		return true;
	}

	// Never snap straight from green to cross-traffic green: transition safely through yellow -> all-red.
	Intersection.PendingPreemptionAxis = NormalizedAxis;
	if (Intersection.CurrentPhase == ECountySignalPhase::NorthSouthGreen ||
		Intersection.CurrentPhase == ECountySignalPhase::NorthSouthProtectedLeft ||
		Intersection.CurrentPhase == ECountySignalPhase::EmergencyPreemptNS)
	{
		if (NormalizedAxis == 0)
		{
			Intersection.ActivePreemptionAxis = 0;
			Intersection.PendingPreemptionAxis = INDEX_NONE;
			CountyTrafficInternal::EnterPhase(Intersection, ECountySignalPhase::EmergencyPreemptNS);
		}
		else
		{
			CountyTrafficInternal::EnterPhase(Intersection, ECountySignalPhase::NorthSouthYellow);
		}
	}
	else if (Intersection.CurrentPhase == ECountySignalPhase::EastWestGreen ||
		Intersection.CurrentPhase == ECountySignalPhase::EastWestProtectedLeft ||
		Intersection.CurrentPhase == ECountySignalPhase::EmergencyPreemptEW)
	{
		if (NormalizedAxis == 1)
		{
			Intersection.ActivePreemptionAxis = 1;
			Intersection.PendingPreemptionAxis = INDEX_NONE;
			CountyTrafficInternal::EnterPhase(Intersection, ECountySignalPhase::EmergencyPreemptEW);
		}
		else
		{
			CountyTrafficInternal::EnterPhase(Intersection, ECountySignalPhase::EastWestYellow);
		}
	}
	else if (Intersection.CurrentPhase == ECountySignalPhase::PedestrianScramble)
	{
		CountyTrafficInternal::EnterPhase(Intersection, (NormalizedAxis == 0) ? ECountySignalPhase::AllRedAfterEW : ECountySignalPhase::AllRedAfterNS);
	}
	return true;
}

void UCountyTrafficDirectorSubsystem::AdvanceSignalController(FCountyIntersectionState& Intersection, float DeltaSeconds, float SimTimeSeconds)
{
	using namespace CountyTrafficInternal;
	EnsureArraySizes(Intersection);

	const float Dt = FMath::Max(0.0f, DeltaSeconds);
	if (Dt <= 0.0f)
	{
		return;
	}

	// Update 4-way stop FIFO queue wait timers and vehicle clearance box.
	for (FCountySignalStopQueueEntry& Entry : Intersection.FourWayStopQueue)
	{
		Entry.WaitTimeSeconds += Dt;
	}
	if (Intersection.ActiveClearanceAgentId != INDEX_NONE)
	{
		Intersection.ClearanceElapsedSeconds += Dt;
		if (Intersection.ClearanceElapsedSeconds >= FMath::Max(0.8f, Intersection.Timing.FourWayStopClearanceSeconds))
		{
			Intersection.ActiveClearanceAgentId = INDEX_NONE;
			Intersection.ClearanceElapsedSeconds = 0.0f;
			Intersection.VehiclesCleared++;
		}
	}

	if (Intersection.ControlType == ECountySignalControlType::FourWayStop)
	{
		if (Intersection.ActiveClearanceAgentId == INDEX_NONE && Intersection.FourWayStopQueue.Num() > 0)
		{
			PollFourWayStopRelease(Intersection);
		}
		return;
	}

	if (Intersection.ControlType != ECountySignalControlType::FixedCycleLight &&
		Intersection.ControlType != ECountySignalControlType::ActuatedLight)
	{
		return;
	}

	Intersection.PhaseElapsedSeconds += Dt;

	// Track emergency preemption hold countdown.
	if (Intersection.bEmergencyPreemptionActive && Intersection.PendingPreemptionAxis == INDEX_NONE)
	{
		Intersection.PreemptionRemainingSeconds -= Dt;
		if (Intersection.PreemptionRemainingSeconds <= 0.0f)
		{
			const int32 WasAxis = Intersection.ActivePreemptionAxis;
			Intersection.bEmergencyPreemptionActive = false;
			Intersection.ActivePreemptionAxis = INDEX_NONE;
			Intersection.PreemptionCallerAgentId = INDEX_NONE;
			Intersection.PreemptionRemainingSeconds = 0.0f;
			EnterPhase(Intersection, (WasAxis == 0) ? ECountySignalPhase::NorthSouthYellow : ECountySignalPhase::EastWestYellow);
			return;
		}
		return;
	}

	// Actuated controller dynamically adjusts active green duration based on loop detector occupancy.
	if (Intersection.ControlType == ECountySignalControlType::ActuatedLight && !Intersection.bEmergencyPreemptionActive)
	{
		const bool bInNSGreen = (Intersection.CurrentPhase == ECountySignalPhase::NorthSouthGreen);
		const bool bInEWGreen = (Intersection.CurrentPhase == ECountySignalPhase::EastWestGreen);
		if (bInNSGreen || bInEWGreen)
		{
			const int32 CurrentAxis = bInNSGreen ? 0 : 1;
			const int32 OppAxis = 1 - CurrentAxis;
			const int32 CurrentDemand = SumAxisDetectors(Intersection.ApproachDetectorCounts, CurrentAxis);
			const int32 OppDemand = SumAxisDetectors(Intersection.ApproachDetectorCounts, OppAxis);
			const bool bPedWaiting = HasAnyPedestrianRequest(Intersection);

			// Gap-out early when current axis is empty and conflicting traffic or pedestrians wait.
			if (CurrentDemand == 0 && (OppDemand > 0 || bPedWaiting) &&
				Intersection.PhaseElapsedSeconds >= Intersection.Timing.MinActuatedGreenSeconds)
			{
				Intersection.PhaseDurationSeconds = Intersection.PhaseElapsedSeconds;
			}
			else if (CurrentDemand > OppDemand && Intersection.PhaseElapsedSeconds >= Intersection.PhaseDurationSeconds - 1.0f &&
				Intersection.PhaseDurationSeconds < Intersection.Timing.MaxActuatedGreenSeconds)
			{
				Intersection.PhaseDurationSeconds = FMath::Min(
					Intersection.Timing.MaxActuatedGreenSeconds,
					Intersection.PhaseDurationSeconds + 4.0f);
			}
		}
	}

	if (Intersection.PhaseElapsedSeconds < Intersection.PhaseDurationSeconds)
	{
		return;
	}

	const bool bIsActuated = (Intersection.ControlType == ECountySignalControlType::ActuatedLight);
	const int32 NSLeftDemand = Intersection.LeftTurnDetectorCounts[0] + Intersection.LeftTurnDetectorCounts[2];
	const int32 EWLeftDemand = Intersection.LeftTurnDetectorCounts[1] + Intersection.LeftTurnDetectorCounts[3];

	switch (Intersection.CurrentPhase)
	{
	case ECountySignalPhase::NorthSouthGreen:
		EnterPhase(Intersection, ECountySignalPhase::NorthSouthYellow);
		break;

	case ECountySignalPhase::NorthSouthProtectedLeft:
		EnterPhase(Intersection, ECountySignalPhase::NorthSouthYellow);
		break;

	case ECountySignalPhase::NorthSouthYellow:
		EnterPhase(Intersection, ECountySignalPhase::AllRedAfterNS);
		break;

	case ECountySignalPhase::AllRedAfterNS:
		if (Intersection.bEmergencyPreemptionActive && Intersection.PendingPreemptionAxis != INDEX_NONE)
		{
			const int32 Axis = Intersection.PendingPreemptionAxis;
			Intersection.ActivePreemptionAxis = Axis;
			Intersection.PendingPreemptionAxis = INDEX_NONE;
			EnterPhase(Intersection, (Axis == 0) ? ECountySignalPhase::EmergencyPreemptNS : ECountySignalPhase::EmergencyPreemptEW);
		}
		else if (HasAnyPedestrianRequest(Intersection))
		{
			EnterPhase(Intersection, ECountySignalPhase::PedestrianScramble);
			Intersection.PedestrianRequests.Init(false, 4);
		}
		else if (EWLeftDemand > 0 || !bIsActuated)
		{
			EnterPhase(Intersection, ECountySignalPhase::EastWestProtectedLeft);
		}
		else
		{
			EnterPhase(Intersection, ECountySignalPhase::EastWestGreen);
		}
		break;

	case ECountySignalPhase::EastWestGreen:
		EnterPhase(Intersection, ECountySignalPhase::EastWestYellow);
		break;

	case ECountySignalPhase::EastWestProtectedLeft:
		EnterPhase(Intersection, ECountySignalPhase::EastWestYellow);
		break;

	case ECountySignalPhase::EastWestYellow:
		EnterPhase(Intersection, ECountySignalPhase::AllRedAfterEW);
		break;

	case ECountySignalPhase::AllRedAfterEW:
		Intersection.CompletedCycles++;
		if (Intersection.bEmergencyPreemptionActive && Intersection.PendingPreemptionAxis != INDEX_NONE)
		{
			const int32 Axis = Intersection.PendingPreemptionAxis;
			Intersection.ActivePreemptionAxis = Axis;
			Intersection.PendingPreemptionAxis = INDEX_NONE;
			EnterPhase(Intersection, (Axis == 0) ? ECountySignalPhase::EmergencyPreemptNS : ECountySignalPhase::EmergencyPreemptEW);
		}
		else if (NSLeftDemand > 0 || !bIsActuated)
		{
			EnterPhase(Intersection, ECountySignalPhase::NorthSouthProtectedLeft);
		}
		else
		{
			EnterPhase(Intersection, ECountySignalPhase::NorthSouthGreen);
		}
		break;

	case ECountySignalPhase::PedestrianScramble:
		if (Intersection.bEmergencyPreemptionActive && Intersection.PendingPreemptionAxis != INDEX_NONE)
		{
			const int32 Axis = Intersection.PendingPreemptionAxis;
			Intersection.ActivePreemptionAxis = Axis;
			Intersection.PendingPreemptionAxis = INDEX_NONE;
			EnterPhase(Intersection, (Axis == 0) ? ECountySignalPhase::EmergencyPreemptNS : ECountySignalPhase::EmergencyPreemptEW);
		}
		else
		{
			EnterPhase(Intersection, ECountySignalPhase::EastWestGreen);
		}
		break;

	case ECountySignalPhase::EmergencyPreemptNS:
		EnterPhase(Intersection, ECountySignalPhase::NorthSouthYellow);
		break;

	case ECountySignalPhase::EmergencyPreemptEW:
		EnterPhase(Intersection, ECountySignalPhase::EastWestYellow);
		break;

	default:
		EnterPhase(Intersection, ECountySignalPhase::NorthSouthGreen);
		break;
	}

	(void)SimTimeSeconds;
}

ECountySignalAspect UCountyTrafficDirectorSubsystem::QuerySignalAspectForApproach(
	const FCountyIntersectionState& Intersection,
	int32 ApproachDirection,
	bool bProtectedLeftLane)
{
	const int32 Dir = ((ApproachDirection % 4) + 4) % 4;
	const bool bIsNS = (Dir == 0 || Dir == 2);

	if (Intersection.ControlType == ECountySignalControlType::FourWayStop)
	{
		return ECountySignalAspect::FlashingRed;
	}
	if (Intersection.ControlType == ECountySignalControlType::YieldControlled ||
		Intersection.ControlType == ECountySignalControlType::Roundabout)
	{
		return ECountySignalAspect::FlashingYellow;
	}
	if (Intersection.ControlType == ECountySignalControlType::TwoWayStop)
	{
		return bIsNS ? ECountySignalAspect::Green : ECountySignalAspect::FlashingRed;
	}
	if (Intersection.ControlType == ECountySignalControlType::Uncontrolled)
	{
		return ECountySignalAspect::Green;
	}

	switch (Intersection.CurrentPhase)
	{
	case ECountySignalPhase::NorthSouthGreen:
	case ECountySignalPhase::EmergencyPreemptNS:
		return bIsNS ? (bProtectedLeftLane ? ECountySignalAspect::FlashingYellow : ECountySignalAspect::Green) : ECountySignalAspect::Red;
	case ECountySignalPhase::NorthSouthProtectedLeft:
		return (bIsNS && bProtectedLeftLane) ? ECountySignalAspect::ProtectedLeftGreen : ECountySignalAspect::Red;
	case ECountySignalPhase::NorthSouthYellow:
		return bIsNS ? (bProtectedLeftLane ? ECountySignalAspect::ProtectedLeftYellow : ECountySignalAspect::Yellow) : ECountySignalAspect::Red;
	case ECountySignalPhase::EastWestGreen:
	case ECountySignalPhase::EmergencyPreemptEW:
		return !bIsNS ? (bProtectedLeftLane ? ECountySignalAspect::FlashingYellow : ECountySignalAspect::Green) : ECountySignalAspect::Red;
	case ECountySignalPhase::EastWestProtectedLeft:
		return (!bIsNS && bProtectedLeftLane) ? ECountySignalAspect::ProtectedLeftGreen : ECountySignalAspect::Red;
	case ECountySignalPhase::EastWestYellow:
		return !bIsNS ? (bProtectedLeftLane ? ECountySignalAspect::ProtectedLeftYellow : ECountySignalAspect::Yellow) : ECountySignalAspect::Red;
	case ECountySignalPhase::AllRedAfterNS:
	case ECountySignalPhase::AllRedAfterEW:
	case ECountySignalPhase::PedestrianScramble:
	default:
		return ECountySignalAspect::Red;
	}
}

TArray<FCountyCommuterScheduleSlot> UCountyTrafficDirectorSubsystem::BuildDefaultCommuterSchedule(
	float ShiftStartHour,
	float ShiftLengthHours,
	ECountyTrafficDistrict HomeDistrict,
	ECountyTrafficDistrict WorkDistrict,
	bool bIsWeekend)
{
	using namespace CountyTrafficInternal;
	TArray<FCountyCommuterScheduleSlot> Slots;

	auto AddSlot = [&Slots](float StartH, float EndH, ECountyCommuterActivity Activity, ECountyTrafficDistrict District, FName Site, float Importance)
	{
		FCountyCommuterScheduleSlot Slot;
		Slot.StartHour = NormalizeHour(StartH);
		Slot.EndHour = NormalizeHour(EndH);
		Slot.Activity = Activity;
		Slot.TargetDistrict = District;
		Slot.PreferredSiteId = Site;
		Slot.Importance = Importance;
		Slots.Add(Slot);
	};

	if (bIsWeekend)
	{
		AddSlot(0.0f, 8.0f, ECountyCommuterActivity::Sleep, HomeDistrict, FName("Home"), 0.95f);
		AddSlot(8.0f, 10.0f, ECountyCommuterActivity::Errands, ECountyTrafficDistrict::MainStreet, FName("GroceryMarket"), 0.65f);
		AddSlot(10.0f, 13.0f, ECountyCommuterActivity::Leisure, ECountyTrafficDistrict::Lakefront, FName("LakefrontPark"), 0.72f);
		AddSlot(13.0f, 14.5f, ECountyCommuterActivity::Lunch, ECountyTrafficDistrict::MainStreet, FName("EnterpriseDiner"), 0.75f);
		AddSlot(14.5f, 18.0f, ECountyCommuterActivity::Errands, ECountyTrafficDistrict::Roadside, FName("AutoMall"), 0.55f);
		AddSlot(18.0f, 22.0f, ECountyCommuterActivity::Leisure, ECountyTrafficDistrict::MainStreet, FName("TownSquare"), 0.7f);
		AddSlot(22.0f, 24.0f, ECountyCommuterActivity::Sleep, HomeDistrict, FName("Home"), 0.95f);
		return Slots;
	}

	const float Start = FMath::Clamp(ShiftStartHour, 5.0f, 14.0f);
	const float ShiftLen = FMath::Clamp(ShiftLengthHours, 4.0f, 10.0f);
	const float CommuteInStart = Start - 0.5f;
	const float LunchStart = Start + ShiftLen * 0.45f;
	const float LunchEnd = LunchStart + 0.75f;
	const float ShiftEnd = Start + ShiftLen;
	const float CommuteHomeEnd = ShiftEnd + 0.5f;
	const float ErrandsEnd = FMath::Min(21.0f, CommuteHomeEnd + 1.5f);
	const float LeisureEnd = FMath::Min(22.5f, ErrandsEnd + 2.0f);

	AddSlot(0.0f, CommuteInStart, ECountyCommuterActivity::Sleep, HomeDistrict, FName("Home"), 1.0f);
	AddSlot(CommuteInStart, Start, ECountyCommuterActivity::CommuteWork, WorkDistrict, FName("Roadway"), 0.9f);
	AddSlot(Start, LunchStart, ECountyCommuterActivity::WorkShift, WorkDistrict, FName("Workplace"), 0.95f);
	AddSlot(LunchStart, LunchEnd, ECountyCommuterActivity::Lunch, ECountyTrafficDistrict::MainStreet, FName("EnterpriseDiner"), 0.75f);
	AddSlot(LunchEnd, ShiftEnd, ECountyCommuterActivity::WorkShift, WorkDistrict, FName("Workplace"), 0.95f);
	AddSlot(ShiftEnd, CommuteHomeEnd, ECountyCommuterActivity::CommuteHome, HomeDistrict, FName("Roadway"), 0.9f);
	AddSlot(CommuteHomeEnd, ErrandsEnd, ECountyCommuterActivity::Errands, ECountyTrafficDistrict::MainStreet, FName("GroceryMarket"), 0.65f);
	AddSlot(ErrandsEnd, LeisureEnd, ECountyCommuterActivity::Leisure, ECountyTrafficDistrict::Civic, FName("PublicPlaza"), 0.6f);
	AddSlot(LeisureEnd, 24.0f, ECountyCommuterActivity::Sleep, HomeDistrict, FName("Home"), 1.0f);

	return Slots;
}

ECountyCommuterActivity UCountyTrafficDirectorSubsystem::ComputeCommuterActivityForHour(
	const FCountyCommuterProfile& Profile,
	float SimHour,
	int32 DayOfWeek)
{
	using namespace CountyTrafficInternal;
	const float H = NormalizeHour(SimHour);
	const bool bIsWeekend = (DayOfWeek == 0 || DayOfWeek == 6);

	if (bIsWeekend)
	{
		const TArray<FCountyCommuterScheduleSlot> WeekendSlots =
			BuildDefaultCommuterSchedule(Profile.ShiftStartHour, Profile.ShiftLengthHours, Profile.HomeDistrict, Profile.WorkDistrict, true);
		for (const FCountyCommuterScheduleSlot& Slot : WeekendSlots)
		{
			if (IsHourInWindow(H, Slot.StartHour, Slot.EndHour))
			{
				return Slot.Activity;
			}
		}
		return ECountyCommuterActivity::Sleep;
	}

	if (Profile.Schedule.Num() > 0)
	{
		for (const FCountyCommuterScheduleSlot& Slot : Profile.Schedule)
		{
			if (IsHourInWindow(H, Slot.StartHour, Slot.EndHour))
			{
				return Slot.Activity;
			}
		}
	}

	const TArray<FCountyCommuterScheduleSlot> FallbackSlots =
		BuildDefaultCommuterSchedule(Profile.ShiftStartHour, Profile.ShiftLengthHours, Profile.HomeDistrict, Profile.WorkDistrict, false);
	for (const FCountyCommuterScheduleSlot& Slot : FallbackSlots)
	{
		if (IsHourInWindow(H, Slot.StartHour, Slot.EndHour))
		{
			return Slot.Activity;
		}
	}
	return ECountyCommuterActivity::Sleep;
}

void UCountyTrafficDirectorSubsystem::TickCommuterNeedsAndMood(
	FCountyCommuterProfile& Profile,
	float DeltaHours,
	float DistrictSafety01,
	float WeatherComfort01)
{
	const float Dh = FMath::Max(0.0f, DeltaHours);
	if (Dh <= 0.0f)
	{
		return;
	}

	FCountyCommuterNeeds& N = Profile.Needs;
	const float SafetyTarget = FMath::Clamp(DistrictSafety01 * 100.0f, 15.0f, 100.0f);
	const float Comfort = FMath::Clamp(WeatherComfort01, 0.25f, 1.0f);

	// Activity-driven need deltas per simulated hour.
	switch (Profile.CurrentActivity)
	{
	case ECountyCommuterActivity::Sleep:
		N.Energy += 13.5f * Dh;
		N.Hunger -= 2.2f * Dh;
		N.Social -= 0.8f * Dh;
		N.Fun -= 0.6f * Dh;
		Profile.Stress -= 6.0f * Dh;
		break;
	case ECountyCommuterActivity::CommuteWork:
	case ECountyCommuterActivity::CommuteHome:
		N.Energy -= 4.5f * Dh;
		N.Hunger -= 4.2f * Dh;
		N.Social -= 1.5f * Dh;
		N.Fun -= 3.8f * Dh;
		Profile.Stress += (5.0f / Comfort) * Dh;
		break;
	case ECountyCommuterActivity::WorkShift:
		N.Energy -= 6.2f * Dh;
		N.Hunger -= 5.8f * Dh;
		N.Social += 1.6f * Profile.Sociability * Dh;
		N.Fun -= 4.2f * Dh;
		Profile.Stress += 3.8f * Dh;
		break;
	case ECountyCommuterActivity::Lunch:
		N.Hunger += 38.0f * Dh;
		N.Energy += 4.0f * Dh;
		N.Social += 8.0f * Profile.Sociability * Dh;
		N.Fun += 4.5f * Dh;
		Profile.Stress -= 4.5f * Dh;
		break;
	case ECountyCommuterActivity::Errands:
		N.Hunger -= 4.8f * Dh;
		N.Energy -= 4.0f * Dh;
		N.Social += 4.0f * Profile.Sociability * Dh;
		N.Fun += 1.5f * Dh;
		Profile.Stress += 1.2f * Dh;
		break;
	case ECountyCommuterActivity::Leisure:
		N.Hunger -= 3.5f * Dh;
		N.Energy -= 1.8f * Dh;
		N.Social += 11.5f * (0.5f + 0.5f * Profile.Sociability) * Dh;
		N.Fun += 14.0f * Comfort * Dh;
		Profile.Stress -= 8.5f * Dh;
		break;
	default:
		break;
	}

	N.Safety = FMath::FInterpTo(N.Safety, SafetyTarget, Dh, 0.45f);

	N.Hunger = FMath::Clamp(N.Hunger, 0.0f, 100.0f);
	N.Energy = FMath::Clamp(N.Energy, 0.0f, 100.0f);
	N.Social = FMath::Clamp(N.Social, 0.0f, 100.0f);
	N.Safety = FMath::Clamp(N.Safety, 0.0f, 100.0f);
	N.Fun = FMath::Clamp(N.Fun, 0.0f, 100.0f);
	Profile.Stress = FMath::Clamp(Profile.Stress, 0.0f, 100.0f);

	// Low essentials penalize mood harder than discretionary fun.
	const float WeightedNeeds =
		(N.Hunger * 0.27f) +
		(N.Energy * 0.25f) +
		(N.Safety * 0.22f) +
		(N.Social * 0.14f) +
		(N.Fun * 0.12f);
	const float TargetMood = FMath::Clamp(WeightedNeeds - (Profile.Stress * 0.22f), 5.0f, 100.0f);
	Profile.Mood = FMath::FInterpTo(Profile.Mood, TargetMood, Dh, 0.65f);
}

FCountyDistrictFootTrafficSample UCountyTrafficDirectorSubsystem::EvaluateDistrictFootTraffic(
	ECountyTrafficDistrict District,
	float SimHour,
	int32 DayOfWeek,
	float WeatherRainIntensity01)
{
	using namespace CountyTrafficInternal;
	FCountyDistrictFootTrafficSample Sample;
	Sample.District = District;
	Sample.SimHour = NormalizeHour(SimHour);
	const bool bWeekend = (DayOfWeek == 0 || DayOfWeek == 6);
	const float Rain = FMath::Clamp(WeatherRainIntensity01, 0.0f, 1.0f);
	Sample.WeatherModifier = FMath::Lerp(1.0f, 0.48f, Rain);

	const float MorningRush = ComputeGaussianPeak(Sample.SimHour, 8.2f, 1.6f);
	const float LunchPeak = ComputeGaussianPeak(Sample.SimHour, 12.6f, 1.4f);
	const float EveningRush = ComputeGaussianPeak(Sample.SimHour, 17.5f, 1.9f);
	const float Nightlife = ComputeGaussianPeak(Sample.SimHour, 20.5f, 2.2f);
	const float Afternoon = ComputeGaussianPeak(Sample.SimHour, 14.8f, 2.6f);

	float RawDensity = 0.1f;
	float BaseMaxPedestrians = 45.0f;
	ECountyCommuterActivity Dominant = ECountyCommuterActivity::Errands;

	switch (District)
	{
	case ECountyTrafficDistrict::MainStreet:
		RawDensity = bWeekend
			? (0.14f + 0.52f * Afternoon + 0.42f * LunchPeak + 0.48f * Nightlife)
			: (0.10f + 0.38f * MorningRush + 0.65f * LunchPeak + 0.58f * EveningRush + 0.34f * Nightlife);
		BaseMaxPedestrians = 95.0f;
		Dominant = (LunchPeak > EveningRush) ? ECountyCommuterActivity::Lunch : ECountyCommuterActivity::Errands;
		break;
	case ECountyTrafficDistrict::Civic:
		RawDensity = bWeekend
			? (0.06f + 0.28f * Afternoon + 0.18f * Nightlife)
			: (0.08f + 0.55f * MorningRush + 0.48f * LunchPeak + 0.45f * EveningRush);
		BaseMaxPedestrians = 68.0f;
		Dominant = ECountyCommuterActivity::WorkShift;
		break;
	case ECountyTrafficDistrict::Residential:
		RawDensity = 0.08f + 0.45f * MorningRush + 0.52f * EveningRush + (bWeekend ? 0.35f * Afternoon : 0.15f * LunchPeak);
		BaseMaxPedestrians = 52.0f;
		Dominant = (MorningRush > EveningRush) ? ECountyCommuterActivity::CommuteWork : ECountyCommuterActivity::Leisure;
		break;
	case ECountyTrafficDistrict::Industrial:
		RawDensity = bWeekend
			? 0.08f + 0.14f * Afternoon
			: (0.12f + 0.58f * MorningRush + 0.38f * LunchPeak + 0.54f * EveningRush);
		BaseMaxPedestrians = 44.0f;
		Dominant = ECountyCommuterActivity::WorkShift;
		break;
	case ECountyTrafficDistrict::Roadside:
		RawDensity = 0.12f + 0.42f * MorningRush + 0.50f * LunchPeak + 0.60f * EveningRush + 0.24f * Nightlife;
		BaseMaxPedestrians = 48.0f;
		Dominant = ECountyCommuterActivity::Errands;
		break;
	case ECountyTrafficDistrict::Lakefront:
		RawDensity = bWeekend
			? (0.06f + 0.72f * Afternoon + 0.32f * LunchPeak + 0.26f * Nightlife)
			: (0.04f + 0.26f * MorningRush + 0.38f * EveningRush + 0.28f * Afternoon);
		BaseMaxPedestrians = 55.0f;
		Dominant = ECountyCommuterActivity::Leisure;
		break;
	case ECountyTrafficDistrict::RuralGateway:
		RawDensity = 0.04f + 0.25f * MorningRush + 0.22f * LunchPeak + 0.24f * EveningRush;
		BaseMaxPedestrians = 22.0f;
		Dominant = ECountyCommuterActivity::WorkShift;
		break;
	case ECountyTrafficDistrict::HighwayCorridor:
	default:
		RawDensity = 0.02f + 0.09f * MorningRush + 0.08f * EveningRush;
		BaseMaxPedestrians = 12.0f;
		Dominant = ECountyCommuterActivity::CommuteWork;
		break;
	}

	Sample.RushFactor = 1.0f + FMath::Max(MorningRush, EveningRush) * 0.55f;
	Sample.Density01 = FMath::Clamp(RawDensity * Sample.WeatherModifier, 0.0f, 1.0f);
	Sample.EstimatedActivePedestrians = FMath::RoundToInt(Sample.Density01 * BaseMaxPedestrians);
	Sample.DominantActivity = Dominant;
	return Sample;
}

void UCountyTrafficDirectorSubsystem::UpdateRelationshipFromInteraction(
	FCountyRelationshipEdge& Edge,
	float TrustDelta,
	float RespectDelta,
	float FamiliarityDelta,
	float SimHour)
{
	Edge.Trust = FMath::Clamp(Edge.Trust + TrustDelta, -100.0f, 100.0f);
	Edge.Respect = FMath::Clamp(Edge.Respect + RespectDelta, -100.0f, 100.0f);
	Edge.Familiarity = FMath::Clamp(Edge.Familiarity + FMath::Max(0.0f, FamiliarityDelta), 0.0f, 100.0f);
	Edge.InteractionCount++;
	Edge.LastInteractionSimHour = SimHour;
}

bool UCountyTrafficDirectorSubsystem::PropagateGossipStep(
	const FCountyGossipPacket& SourcePacket,
	const FCountyCommuterProfile& Speaker,
	const FCountyCommuterProfile& Listener,
	FCountyRelationshipEdge& SpeakerToListenerEdge,
	float SimHour,
	FRandomStream& Rng,
	FCountyGossipPacket& OutRelayedPacket)
{
	if (SourcePacket.HopCount >= SourcePacket.MaxHops)
	{
		return false;
	}
	if (SimHour >= SourcePacket.ExpirySimHour)
	{
		return false;
	}
	if (SourcePacket.HeardByCommuterIds.Contains(Listener.CommuterId) ||
		SpeakerToListenerEdge.KnownRumorIds.Contains(SourcePacket.RumorId))
	{
		return false;
	}

	// Relay odds depend on speaker gossip tendency, listener sociability, edge familiarity, and rumor intensity.
	const float TrustFactor = FMath::GetMappedRangeValueClamped(FVector2D(-100.0f, 100.0f), FVector2D(0.15f, 1.0f), SpeakerToListenerEdge.Trust);
	const float FamiliarityFactor = FMath::GetMappedRangeValueClamped(FVector2D(0.0f, 100.0f), FVector2D(0.25f, 1.0f), SpeakerToListenerEdge.Familiarity);
	const float RelayProbability = FMath::Clamp(
		(0.25f + 0.45f * Speaker.GossipTendency + 0.25f * Listener.Sociability) *
		(0.55f + 0.45f * SourcePacket.Intensity) *
		(0.50f + 0.50f * TrustFactor * FamiliarityFactor),
		0.05f,
		0.95f);

	if (Rng.FRand() > RelayProbability)
	{
		return false;
	}

	OutRelayedPacket = SourcePacket;
	OutRelayedPacket.HopCount = SourcePacket.HopCount + 1;
	// Credibility decays per retelling while urgent/scandal sentiment slows intensity decay slightly.
	const float DecayPerHop = (SourcePacket.Sentiment == ECountyGossipSentiment::Scandal || SourcePacket.Sentiment == ECountyGossipSentiment::Urgent) ? 0.88f : 0.78f;
	OutRelayedPacket.Credibility = FMath::Clamp(SourcePacket.Credibility * DecayPerHop, 0.05f, 1.0f);
	OutRelayedPacket.Intensity = FMath::Clamp(SourcePacket.Intensity * 0.86f, 0.05f, 1.0f);
	OutRelayedPacket.HeardByCommuterIds.AddUnique(Listener.CommuterId);

	SpeakerToListenerEdge.KnownRumorIds.AddUnique(SourcePacket.RumorId);

	// Shared conversation gently shapes trust/respect depending on rumor tone & credibility.
	float TrustDelta = 0.8f;
	float RespectDelta = 0.3f;
	switch (SourcePacket.Sentiment)
	{
	case ECountyGossipSentiment::Positive:
		TrustDelta = 2.4f * OutRelayedPacket.Credibility;
		RespectDelta = 1.6f * OutRelayedPacket.Credibility;
		break;
	case ECountyGossipSentiment::Scandal:
		TrustDelta = -1.8f * (1.0f - OutRelayedPacket.Credibility);
		RespectDelta = -1.2f * OutRelayedPacket.Intensity;
		break;
	case ECountyGossipSentiment::Negative:
		TrustDelta = -0.9f;
		RespectDelta = -0.4f;
		break;
	case ECountyGossipSentiment::Urgent:
		TrustDelta = 3.0f * OutRelayedPacket.Credibility;
		RespectDelta = 2.0f * OutRelayedPacket.Credibility;
		break;
	case ECountyGossipSentiment::Neutral:
	default:
		break;
	}
	UpdateRelationshipFromInteraction(SpeakerToListenerEdge, TrustDelta, RespectDelta, 3.5f, SimHour);
	return true;
}

FString UCountyTrafficDirectorSubsystem::GetDistrictDisplayName(ECountyTrafficDistrict District)
{
	switch (District)
	{
	case ECountyTrafficDistrict::Civic: return TEXT("Civic Center");
	case ECountyTrafficDistrict::MainStreet: return TEXT("Main Street");
	case ECountyTrafficDistrict::Residential: return TEXT("Residential");
	case ECountyTrafficDistrict::Industrial: return TEXT("Industrial Park");
	case ECountyTrafficDistrict::Roadside: return TEXT("Roadside Auto Row");
	case ECountyTrafficDistrict::RuralGateway: return TEXT("Rural Gateway");
	case ECountyTrafficDistrict::Lakefront: return TEXT("Lakefront");
	case ECountyTrafficDistrict::HighwayCorridor: return TEXT("Highway Corridor");
	default: return TEXT("County");
	}
}

FVector UCountyTrafficDirectorSubsystem::GetDistrictCenterLocation(ECountyTrafficDistrict District)
{
	// Coordinates match Docs/plan/WORLD_DESIGN.md (1m = 100cm, north +Y, east +X).
	switch (District)
	{
	case ECountyTrafficDistrict::Civic: return FVector(0.0f, 52000.0f, 0.0f);
	case ECountyTrafficDistrict::MainStreet: return FVector(0.0f, 12000.0f, 0.0f);
	case ECountyTrafficDistrict::Residential: return FVector(-18000.0f, 10000.0f, 0.0f);
	case ECountyTrafficDistrict::Industrial: return FVector(18000.0f, -12000.0f, 0.0f);
	case ECountyTrafficDistrict::Roadside: return FVector(18000.0f, 12000.0f, 0.0f);
	case ECountyTrafficDistrict::RuralGateway: return FVector(-30000.0f, -20000.0f, 0.0f);
	case ECountyTrafficDistrict::Lakefront: return FVector(-22000.0f, 36000.0f, 0.0f);
	case ECountyTrafficDistrict::HighwayCorridor: return FVector(34000.0f, 0.0f, 0.0f);
	default: return FVector::ZeroVector;
	}
}

// ============================================================================
// World Subsystem Initialization & Runtime Orchestration
// ============================================================================

void UCountyTrafficDirectorSubsystem::InitializeCountyNetwork(int32 Seed)
{
	Config.Seed = Seed;
	Rng.Initialize(Seed);

	SimClockSeconds = 0.0f;
	LastSimHour = 8.0f;
	LastDayOfWeek = 1;
	GossipAccumulatorSeconds = 0.0f;
	NextSegmentId = 1;
	NextLaneId = 1;
	NextCrosswalkId = 1;
	NextStallId = 1;
	NextAgentId = 1;
	NextRumorId = 1;

	Intersections.Reset();
	RoadSegments.Reset();
	Lanes.Reset();
	ParkingStalls.Reset();
	Agents.Reset();
	Commuters.Reset();
	Relationships.Reset();
	ActiveRumors.Reset();

	BuildRoadGraphAndIntersections();
	LinkLaneConnectivity();
	BuildParkingStalls();
	SeedCommutersAndRelationships();
	SpawnInitialVehiclePool();

	bInitialized = true;
}

void UCountyTrafficDirectorSubsystem::ResetWithConfig(const FCountyTrafficSpawnConfig& NewConfig)
{
	Config = NewConfig;
	InitializeCountyNetwork(Config.Seed);
}

void UCountyTrafficDirectorSubsystem::AddIntersectionNode(
	int32 Id,
	FName Name,
	ECountyTrafficDistrict District,
	const FVector& Pos,
	ECountySignalControlType ControlType)
{
	FCountyIntersectionState Node;
	Node.IntersectionId = Id;
	Node.IntersectionName = Name;
	Node.District = District;
	Node.WorldPosition = Pos;
	Node.ControlType = ControlType;
	Node.CurrentPhase = (Id % 2 == 0) ? ECountySignalPhase::NorthSouthGreen : ECountySignalPhase::EastWestGreen;
	Node.PhaseDurationSeconds = CountyTrafficInternal::ComputePhaseDuration(Node, Node.CurrentPhase);
	Node.PedestrianRequests.Init(false, 4);
	Node.ApproachDetectorCounts.Init(0, 4);
	Node.LeftTurnDetectorCounts.Init(0, 4);
	Intersections.Add(Node);
}

void UCountyTrafficDirectorSubsystem::AddBidirectionalRoad(
	int32 StartId,
	int32 EndId,
	FName Name,
	ECountyTrafficDistrict District,
	float BaseSpeedKmh,
	ECountyRoadZoneType ZoneType,
	int32 ForwardLanes,
	int32 ReverseLanes,
	bool bAddCrosswalks,
	int32 YieldPriority)
{
	const int32 StartIdx = FindIntersectionIndex(StartId);
	const int32 EndIdx = FindIntersectionIndex(EndId);
	if (StartIdx == INDEX_NONE || EndIdx == INDEX_NONE)
	{
		return;
	}

	FCountyRoadSegment Seg;
	Seg.SegmentId = NextSegmentId++;
	Seg.SegmentName = Name;
	Seg.District = District;
	Seg.StartIntersectionId = StartId;
	Seg.EndIntersectionId = EndId;
	Seg.StartPosition = Intersections[StartIdx].WorldPosition;
	Seg.EndPosition = Intersections[EndIdx].WorldPosition;
	Seg.LengthMeters = FMath::Max(18.0f, FVector::Dist2D(Seg.StartPosition, Seg.EndPosition) * CountyTrafficInternal::CmToMeters);
	Seg.BaseSpeedLimitKmh = BaseSpeedKmh;
	Seg.ActiveSpeedLimitKmh = ComputeEffectiveSpeedLimitKmh(BaseSpeedKmh, ZoneType, LastSimHour, 1.0f, Config.bSchoolDayActive);
	Seg.ZoneType = ZoneType;
	Seg.ForwardLaneCount = FMath::Max(1, ForwardLanes);
	Seg.ReverseLaneCount = FMath::Max(1, ReverseLanes);
	Seg.bHasSidewalks = (ZoneType != ECountyRoadZoneType::Highway);

	if (bAddCrosswalks)
	{
		FCountyRoadCrosswalk CWStart;
		CWStart.CrosswalkId = NextCrosswalkId++;
		CWStart.SegmentId = Seg.SegmentId;
		CWStart.NormalizedPosition = 0.08f;
		CWStart.WidthMeters = 4.2f;
		CWStart.bSignalized = (Intersections[StartIdx].ControlType == ECountySignalControlType::FixedCycleLight ||
			Intersections[StartIdx].ControlType == ECountySignalControlType::ActuatedLight);
		CWStart.WorldCenter = FMath::Lerp(Seg.StartPosition, Seg.EndPosition, CWStart.NormalizedPosition);
		Seg.Crosswalks.Add(CWStart);

		FCountyRoadCrosswalk CWEnd;
		CWEnd.CrosswalkId = NextCrosswalkId++;
		CWEnd.SegmentId = Seg.SegmentId;
		CWEnd.NormalizedPosition = 0.92f;
		CWEnd.WidthMeters = 4.2f;
		CWEnd.bSignalized = (Intersections[EndIdx].ControlType == ECountySignalControlType::FixedCycleLight ||
			Intersections[EndIdx].ControlType == ECountySignalControlType::ActuatedLight);
		CWEnd.WorldCenter = FMath::Lerp(Seg.StartPosition, Seg.EndPosition, CWEnd.NormalizedPosition);
		Seg.Crosswalks.Add(CWEnd);
	}

	const int32 CreatedSegId = Seg.SegmentId;
	RoadSegments.Add(Seg);
	Intersections[StartIdx].ConnectedSegmentIds.AddUnique(CreatedSegId);
	Intersections[EndIdx].ConnectedSegmentIds.AddUnique(CreatedSegId);

	auto SpawnDirectionLanes = [&](bool bForward, int32 Count)
	{
		TArray<int32> CreatedIds;
		for (int32 i = 0; i < Count; ++i)
		{
			FCountyLaneDefinition Lane;
			Lane.LaneId = NextLaneId++;
			Lane.SegmentId = CreatedSegId;
			Lane.LaneIndex = i;
			Lane.bForwardDirection = bForward;
			Lane.WidthMeters = (ZoneType == ECountyRoadZoneType::Highway) ? 3.7f : 3.5f;
			Lane.LengthMeters = Seg.LengthMeters;
			Lane.SpeedLimitKmh = Seg.ActiveSpeedLimitKmh;
			Lane.YieldPriority = YieldPriority;
			Lane.LaneType = ECountyLaneType::Driving;
			if (Count >= 2 && i == Count - 1)
			{
				Lane.TurnPermission = ECountyLaneTurnPermission::StraightOrLeft;
			}
			else if (Count >= 2 && i == 0)
			{
				Lane.TurnPermission = ECountyLaneTurnPermission::StraightOrRight;
			}
			else
			{
				Lane.TurnPermission = ECountyLaneTurnPermission::AllDirections;
			}
			CreatedIds.Add(Lane.LaneId);
			Lanes.Add(Lane);
		}

		// Link adjacent left/right lane neighbors for lane changes.
		for (int32 i = 0; i < CreatedIds.Num(); ++i)
		{
			const int32 LaneIdx = FindLaneIndex(CreatedIds[i]);
			if (LaneIdx == INDEX_NONE)
			{
				continue;
			}
			if (i > 0)
			{
				Lanes[LaneIdx].RightNeighborLaneId = CreatedIds[i - 1];
			}
			if (i + 1 < CreatedIds.Num())
			{
				Lanes[LaneIdx].LeftNeighborLaneId = CreatedIds[i + 1];
			}
		}
	};

	SpawnDirectionLanes(true, Seg.ForwardLaneCount);
	SpawnDirectionLanes(false, Seg.ReverseLaneCount);
}

void UCountyTrafficDirectorSubsystem::BuildRoadGraphAndIntersections()
{
	// 20 interconnected nodes covering all 8 county districts.
	// Civic (North)
	AddIntersectionNode(1, FName("Civic_Plaza_W"), ECountyTrafficDistrict::Civic, FVector(-10000.0f, 52000.0f, 0.0f), ECountySignalControlType::FourWayStop);
	AddIntersectionNode(2, FName("Civic_TownHall"), ECountyTrafficDistrict::Civic, FVector(0.0f, 52000.0f, 0.0f), ECountySignalControlType::ActuatedLight);
	AddIntersectionNode(3, FName("Civic_Courthouse_E"), ECountyTrafficDistrict::Civic, FVector(12000.0f, 52000.0f, 0.0f), ECountySignalControlType::FixedCycleLight);

	// Lakefront (North-West)
	AddIntersectionNode(4, FName("Lakefront_Point"), ECountyTrafficDistrict::Lakefront, FVector(-26000.0f, 42000.0f, 0.0f), ECountySignalControlType::FourWayStop);
	AddIntersectionNode(5, FName("Lakefront_Marina"), ECountyTrafficDistrict::Lakefront, FVector(-18000.0f, 30000.0f, 0.0f), ECountySignalControlType::YieldControlled);

	// Main Street (Central Core)
	AddIntersectionNode(6, FName("Main_West"), ECountyTrafficDistrict::MainStreet, FVector(-9000.0f, 12000.0f, 0.0f), ECountySignalControlType::FixedCycleLight);
	AddIntersectionNode(7, FName("Main_Central"), ECountyTrafficDistrict::MainStreet, FVector(0.0f, 12000.0f, 0.0f), ECountySignalControlType::ActuatedLight);
	AddIntersectionNode(8, FName("Main_East"), ECountyTrafficDistrict::MainStreet, FVector(9000.0f, 12000.0f, 0.0f), ECountySignalControlType::FixedCycleLight);
	AddIntersectionNode(9, FName("Main_South"), ECountyTrafficDistrict::MainStreet, FVector(0.0f, 0.0f, 0.0f), ECountySignalControlType::ActuatedLight);

	// Residential (West)
	AddIntersectionNode(10, FName("Res_Oak_N"), ECountyTrafficDistrict::Residential, FVector(-18000.0f, 12000.0f, 0.0f), ECountySignalControlType::FourWayStop);
	AddIntersectionNode(11, FName("Res_School_S"), ECountyTrafficDistrict::Residential, FVector(-18000.0f, -2000.0f, 0.0f), ECountySignalControlType::FourWayStop);
	AddIntersectionNode(12, FName("Res_Maple_W"), ECountyTrafficDistrict::Residential, FVector(-28000.0f, 10000.0f, 0.0f), ECountySignalControlType::TwoWayStop);

	// Roadside Auto Row (East)
	AddIntersectionNode(13, FName("Roadside_Dealer_N"), ECountyTrafficDistrict::Roadside, FVector(18000.0f, 12000.0f, 0.0f), ECountySignalControlType::ActuatedLight);
	AddIntersectionNode(14, FName("Roadside_Motel_S"), ECountyTrafficDistrict::Roadside, FVector(18000.0f, 0.0f, 0.0f), ECountySignalControlType::FixedCycleLight);

	// Industrial Park (South-East)
	AddIntersectionNode(15, FName("Ind_Depot_N"), ECountyTrafficDistrict::Industrial, FVector(18000.0f, -12000.0f, 0.0f), ECountySignalControlType::FourWayStop);
	AddIntersectionNode(16, FName("Ind_Foundry_S"), ECountyTrafficDistrict::Industrial, FVector(8000.0f, -18000.0f, 0.0f), ECountySignalControlType::TwoWayStop);

	// Rural Gateway (South-West)
	AddIntersectionNode(17, FName("Rural_Market"), ECountyTrafficDistrict::RuralGateway, FVector(-18000.0f, -18000.0f, 0.0f), ECountySignalControlType::YieldControlled);
	AddIntersectionNode(18, FName("Rural_Orchard"), ECountyTrafficDistrict::RuralGateway, FVector(-30000.0f, -20000.0f, 0.0f), ECountySignalControlType::Uncontrolled);

	// Highway Corridor (Far East Beltway)
	AddIntersectionNode(19, FName("Hwy_North_Exit"), ECountyTrafficDistrict::HighwayCorridor, FVector(34000.0f, 24000.0f, 0.0f), ECountySignalControlType::Roundabout);
	AddIntersectionNode(20, FName("Hwy_South_Exit"), ECountyTrafficDistrict::HighwayCorridor, FVector(34000.0f, -12000.0f, 0.0f), ECountySignalControlType::Roundabout);

	// Civic District Loop
	AddBidirectionalRoad(1, 2, FName("Civic_Blvd_W"), ECountyTrafficDistrict::Civic, 48.0f, ECountyRoadZoneType::DowntownSlow, 2, 2, true, 2);
	AddBidirectionalRoad(2, 3, FName("Civic_Blvd_E"), ECountyTrafficDistrict::Civic, 48.0f, ECountyRoadZoneType::DowntownSlow, 2, 2, true, 2);
	AddBidirectionalRoad(2, 7, FName("Capitol_Ave"), ECountyTrafficDistrict::Civic, 56.0f, ECountyRoadZoneType::Standard, 2, 2, true, 3);
	AddBidirectionalRoad(3, 19, FName("Civic_Connector"), ECountyTrafficDistrict::Civic, 72.0f, ECountyRoadZoneType::Standard, 2, 2, false, 2);

	// Lakefront Scenic Road
	AddBidirectionalRoad(1, 4, FName("North_Shore_Dr"), ECountyTrafficDistrict::Lakefront, 52.0f, ECountyRoadZoneType::Standard, 1, 1, false, 1);
	AddBidirectionalRoad(4, 5, FName("Marina_Loop"), ECountyTrafficDistrict::Lakefront, 45.0f, ECountyRoadZoneType::ResidentialCalm, 1, 1, true, 1);
	AddBidirectionalRoad(5, 10, FName("Lakeside_Parkway"), ECountyTrafficDistrict::Lakefront, 56.0f, ECountyRoadZoneType::Standard, 1, 1, false, 2);
	AddBidirectionalRoad(5, 6, FName("Park_Ave"), ECountyTrafficDistrict::Lakefront, 48.0f, ECountyRoadZoneType::Standard, 1, 1, true, 1);

	// Main Street Commercial Spine
	AddBidirectionalRoad(6, 7, FName("Main_St_W"), ECountyTrafficDistrict::MainStreet, 40.0f, ECountyRoadZoneType::DowntownSlow, 2, 2, true, 2);
	AddBidirectionalRoad(7, 8, FName("Main_St_E"), ECountyTrafficDistrict::MainStreet, 40.0f, ECountyRoadZoneType::DowntownSlow, 2, 2, true, 2);
	AddBidirectionalRoad(7, 9, FName("Center_St"), ECountyTrafficDistrict::MainStreet, 42.0f, ECountyRoadZoneType::DowntownSlow, 2, 2, true, 2);
	AddBidirectionalRoad(6, 10, FName("Oak_Gateway"), ECountyTrafficDistrict::MainStreet, 48.0f, ECountyRoadZoneType::Standard, 1, 1, true, 2);
	AddBidirectionalRoad(8, 13, FName("Auto_Row_Access"), ECountyTrafficDistrict::Roadside, 56.0f, ECountyRoadZoneType::Standard, 2, 2, true, 2);

	// Residential Neighborhood + School Zone
	AddBidirectionalRoad(10, 12, FName("Maple_Ln"), ECountyTrafficDistrict::Residential, 38.0f, ECountyRoadZoneType::ResidentialCalm, 1, 1, true, 1);
	AddBidirectionalRoad(10, 11, FName("Elm_School_Rd"), ECountyTrafficDistrict::Residential, 45.0f, ECountyRoadZoneType::SchoolZone, 1, 1, true, 1);
	AddBidirectionalRoad(11, 9, FName("Cedar_Cross"), ECountyTrafficDistrict::Residential, 44.0f, ECountyRoadZoneType::SchoolZone, 1, 1, true, 1);
	AddBidirectionalRoad(12, 18, FName("Ridge_Backroad"), ECountyTrafficDistrict::RuralGateway, 64.0f, ECountyRoadZoneType::Standard, 1, 1, false, 1);

	// Roadside Auto Row
	AddBidirectionalRoad(13, 14, FName("Dealership_Blvd"), ECountyTrafficDistrict::Roadside, 56.0f, ECountyRoadZoneType::Standard, 2, 2, true, 2);
	AddBidirectionalRoad(9, 14, FName("Motel_Row_Rd"), ECountyTrafficDistrict::Roadside, 48.0f, ECountyRoadZoneType::Standard, 1, 1, true, 2);
	AddBidirectionalRoad(13, 19, FName("East_OnRamp"), ECountyTrafficDistrict::HighwayCorridor, 80.0f, ECountyRoadZoneType::Standard, 2, 2, false, 2);

	// Industrial Park
	AddBidirectionalRoad(14, 15, FName("Freight_Way"), ECountyTrafficDistrict::Industrial, 56.0f, ECountyRoadZoneType::LoadingZone, 2, 2, false, 2);
	AddBidirectionalRoad(15, 16, FName("Foundry_Loop"), ECountyTrafficDistrict::Industrial, 52.0f, ECountyRoadZoneType::WorkZone, 2, 2, false, 2);
	AddBidirectionalRoad(9, 16, FName("Mill_Connector"), ECountyTrafficDistrict::Industrial, 56.0f, ECountyRoadZoneType::Standard, 1, 1, false, 2);
	AddBidirectionalRoad(15, 20, FName("Industrial_Hwy_Spur"), ECountyTrafficDistrict::HighwayCorridor, 76.0f, ECountyRoadZoneType::Bridge, 2, 2, false, 2);

	// Rural Gateway
	AddBidirectionalRoad(11, 17, FName("CoOp_Rd"), ECountyTrafficDistrict::RuralGateway, 64.0f, ECountyRoadZoneType::Standard, 1, 1, false, 1);
	AddBidirectionalRoad(16, 17, FName("Valley_Grange_Rd"), ECountyTrafficDistrict::RuralGateway, 68.0f, ECountyRoadZoneType::Standard, 1, 1, false, 1);
	AddBidirectionalRoad(17, 18, FName("Orchard_Pike"), ECountyTrafficDistrict::RuralGateway, 64.0f, ECountyRoadZoneType::Standard, 1, 1, false, 1);

	// Highway Corridor Spine
	AddBidirectionalRoad(19, 20, FName("County_Interstate_9"), ECountyTrafficDistrict::HighwayCorridor, 105.0f, ECountyRoadZoneType::Highway, 3, 3, false, 3);
}

void UCountyTrafficDirectorSubsystem::LinkLaneConnectivity()
{
	// Connect every lane's outbound intersection node to all departing lanes not reversing back on the same segment.
	for (FCountyLaneDefinition& Lane : Lanes)
	{
		const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
		if (SegIdx == INDEX_NONE)
		{
			continue;
		}
		const FCountyRoadSegment& Seg = RoadSegments[SegIdx];
		const int32 OutNodeId = Lane.bForwardDirection ? Seg.EndIntersectionId : Seg.StartIntersectionId;
		const int32 NodeIdx = FindIntersectionIndex(OutNodeId);
		if (NodeIdx == INDEX_NONE)
		{
			continue;
		}

		const FCountyIntersectionState& Node = Intersections[NodeIdx];
		Lane.bMustYieldAtEnd =
			(Node.ControlType == ECountySignalControlType::YieldControlled) ||
			(Node.ControlType == ECountySignalControlType::Roundabout);

		for (int32 CandidateSegId : Node.ConnectedSegmentIds)
		{
			if (CandidateSegId == Seg.SegmentId)
			{
				continue;
			}
			const int32 CandSegIdx = FindSegmentIndex(CandidateSegId);
			if (CandSegIdx == INDEX_NONE)
			{
				continue;
			}
			const FCountyRoadSegment& CandSeg = RoadSegments[CandSegIdx];
			const bool bDepartForward = (CandSeg.StartIntersectionId == OutNodeId);

			for (const FCountyLaneDefinition& CandLane : Lanes)
			{
				if (CandLane.SegmentId == CandidateSegId && CandLane.bForwardDirection == bDepartForward)
				{
					Lane.OutboundLaneIds.AddUnique(CandLane.LaneId);
				}
			}
		}

		// Ensure dead-end loops can safely U-turn back into the opposite carriageway.
		if (Lane.OutboundLaneIds.Num() == 0)
		{
			for (const FCountyLaneDefinition& CandLane : Lanes)
			{
				if (CandLane.SegmentId == Seg.SegmentId && CandLane.bForwardDirection != Lane.bForwardDirection)
				{
					Lane.OutboundLaneIds.AddUnique(CandLane.LaneId);
				}
			}
		}
	}
}

void UCountyTrafficDirectorSubsystem::BuildParkingStalls()
{
	// Create 64 structured parking stalls distributed across all 8 districts.
	const ECountyTrafficDistrict Districts[] = {
		ECountyTrafficDistrict::Civic,
		ECountyTrafficDistrict::MainStreet,
		ECountyTrafficDistrict::Residential,
		ECountyTrafficDistrict::Industrial,
		ECountyTrafficDistrict::Roadside,
		ECountyTrafficDistrict::RuralGateway,
		ECountyTrafficDistrict::Lakefront,
		ECountyTrafficDistrict::HighwayCorridor
	};

	for (ECountyTrafficDistrict Dist : Districts)
	{
		int32 DistrictSegmentId = INDEX_NONE;
		for (const FCountyRoadSegment& Seg : RoadSegments)
		{
			if (Seg.District == Dist)
			{
				DistrictSegmentId = Seg.SegmentId;
				break;
			}
		}

		const FVector Center = GetDistrictCenterLocation(Dist);
		const int32 StallsPerDistrict = 8;
		for (int32 i = 0; i < StallsPerDistrict; ++i)
		{
			FCountyParkingStall Stall;
			Stall.StallId = NextStallId++;
			Stall.District = Dist;
			Stall.SegmentId = DistrictSegmentId;
			Stall.WorldPosition = Center + FVector((i - 3.5f) * 320.0f, 950.0f, 0.0f);
			Stall.HeadingDeg = (Dist == ECountyTrafficDistrict::MainStreet) ? 45.0f : 90.0f;

			if (Dist == ECountyTrafficDistrict::Industrial && i < 3)
			{
				Stall.StallType = ECountyParkingStallType::LoadingBay;
				Stall.MaxVehicleLengthMeters = 18.0f;
				Stall.HourlyFeeCents = 0;
				Stall.MaxStayMinutes = 240;
			}
			else if (Dist == ECountyTrafficDistrict::Civic && i == 0)
			{
				Stall.StallType = ECountyParkingStallType::EmergencyOnly;
				Stall.MaxVehicleLengthMeters = 7.5f;
				Stall.HourlyFeeCents = 0;
			}
			else if ((Dist == ECountyTrafficDistrict::Civic || Dist == ECountyTrafficDistrict::MainStreet) && i == 1)
			{
				Stall.StallType = ECountyParkingStallType::EVCharging;
				Stall.MaxVehicleLengthMeters = 6.2f;
				Stall.HourlyFeeCents = 350;
			}
			else if (i == 2)
			{
				Stall.StallType = ECountyParkingStallType::Handicapped;
				Stall.MaxVehicleLengthMeters = 6.5f;
				Stall.HourlyFeeCents = 0;
			}
			else if (Dist == ECountyTrafficDistrict::MainStreet)
			{
				Stall.StallType = (i % 2 == 0) ? ECountyParkingStallType::Angled : ECountyParkingStallType::Parallel;
				Stall.MaxVehicleLengthMeters = (Stall.StallType == ECountyParkingStallType::Parallel) ? 5.8f : 6.2f;
				Stall.HourlyFeeCents = 150;
				Stall.MaxStayMinutes = 120;
			}
			else if (i == StallsPerDistrict - 1)
			{
				Stall.StallType = ECountyParkingStallType::Compact;
				Stall.MaxVehicleLengthMeters = 4.8f;
				Stall.HourlyFeeCents = 0;
			}
			else
			{
				Stall.StallType = ECountyParkingStallType::Perpendicular;
				Stall.MaxVehicleLengthMeters = 6.4f;
				Stall.HourlyFeeCents = 0;
			}

			ParkingStalls.Add(Stall);
		}
	}
}

void UCountyTrafficDirectorSubsystem::SeedCommutersAndRelationships()
{
	const ECountyTrafficDistrict AllDistricts[] = {
		ECountyTrafficDistrict::Civic,
		ECountyTrafficDistrict::MainStreet,
		ECountyTrafficDistrict::Residential,
		ECountyTrafficDistrict::Industrial,
		ECountyTrafficDistrict::Roadside,
		ECountyTrafficDistrict::RuralGateway,
		ECountyTrafficDistrict::Lakefront,
		ECountyTrafficDistrict::HighwayCorridor
	};

	const int32 TotalCommuters = 48;
	for (int32 i = 0; i < TotalCommuters; ++i)
	{
		FCountyCommuterProfile Profile;
		Profile.CommuterId = i + 1;
		Profile.HouseholdId = (i / 2) + 1;
		Profile.DisplayName = CountyTrafficInternal::BuildCommuterDisplayName(i, Rng);
		Profile.HomeDistrict = (i % 4 == 0)
			? ECountyTrafficDistrict::Lakefront
			: ((i % 7 == 0) ? ECountyTrafficDistrict::RuralGateway : ECountyTrafficDistrict::Residential);
		Profile.WorkDistrict = AllDistricts[i % 8];
		Profile.Occupation = CountyTrafficInternal::PickOccupationForDistrict(Profile.WorkDistrict, i);
		Profile.Age = Rng.RandRange(21, 66);
		Profile.ShiftStartHour = static_cast<float>(7 + (i % 4));
		Profile.ShiftLengthHours = (i % 5 == 0) ? 9.0f : 8.0f;
		Profile.Sociability = Rng.FRandRange(0.28f, 0.92f);
		Profile.GossipTendency = Rng.FRandRange(0.2f, 0.88f);
		Profile.Reliability = Rng.FRandRange(0.62f, 0.98f);
		Profile.bOwnsVehicle = (i % 5 != 4);
		Profile.CurrentDistrict = Profile.HomeDistrict;
		Profile.WorldLocation = GetDistrictCenterLocation(Profile.HomeDistrict) + FVector(Rng.FRandRange(-4500.0f, 4500.0f), Rng.FRandRange(-4500.0f, 4500.0f), 0.0f);

		Profile.Budget.HouseholdId = Profile.HouseholdId;
		Profile.Budget.HourlyWageCents = 1800 + (i % 7) * 350;
		Profile.Budget.CashOnHandCents = 45000 + Rng.RandRange(0, 140000);
		Profile.Budget.DailyAllowanceCents = 5500 + Rng.RandRange(0, 4500);
		Profile.Budget.GroceryReserveCents = 2500;
		Profile.Budget.TransitReserveCents = 1000;
		Profile.Budget.LeisureReserveCents = FMath::Max<int64>(500, Profile.Budget.DailyAllowanceCents - 3500);

		Profile.Schedule = BuildDefaultCommuterSchedule(Profile.ShiftStartHour, Profile.ShiftLengthHours, Profile.HomeDistrict, Profile.WorkDistrict, false);
		Profile.CurrentActivity = ComputeCommuterActivityForHour(Profile, LastSimHour, LastDayOfWeek);
		Profile.PreviousActivity = Profile.CurrentActivity;

		Commuters.Add(Profile);
	}

	// Build sparse social graph: household partners, coworkers, and neighborhood ties.
	for (int32 i = 0; i < Commuters.Num(); ++i)
	{
		for (int32 j = i + 1; j < Commuters.Num(); ++j)
		{
			const bool bSameHousehold = (Commuters[i].HouseholdId == Commuters[j].HouseholdId);
			const bool bCoworker = (Commuters[i].WorkDistrict == Commuters[j].WorkDistrict) && ((i + j) % 2 == 0);
			const bool bNeighbor = (Commuters[i].HomeDistrict == Commuters[j].HomeDistrict) && (Rng.FRand() < 0.14f);

			if (!bSameHousehold && !bCoworker && !bNeighbor)
			{
				continue;
			}

			const float BaseTrust = bSameHousehold ? Rng.FRandRange(55.0f, 88.0f) : (bCoworker ? Rng.FRandRange(10.0f, 45.0f) : Rng.FRandRange(-5.0f, 35.0f));
			const float BaseRespect = bSameHousehold ? Rng.FRandRange(50.0f, 85.0f) : Rng.FRandRange(5.0f, 48.0f);
			const float BaseFam = bSameHousehold ? Rng.FRandRange(75.0f, 98.0f) : (bCoworker ? Rng.FRandRange(28.0f, 62.0f) : Rng.FRandRange(12.0f, 40.0f));

			FCountyRelationshipEdge ForwardEdge;
			ForwardEdge.FromCommuterId = Commuters[i].CommuterId;
			ForwardEdge.ToCommuterId = Commuters[j].CommuterId;
			ForwardEdge.Trust = BaseTrust;
			ForwardEdge.Respect = BaseRespect;
			ForwardEdge.Familiarity = BaseFam;
			Relationships.Add(ForwardEdge);

			FCountyRelationshipEdge ReverseEdge;
			ReverseEdge.FromCommuterId = Commuters[j].CommuterId;
			ReverseEdge.ToCommuterId = Commuters[i].CommuterId;
			ReverseEdge.Trust = FMath::Clamp(BaseTrust + Rng.FRandRange(-8.0f, 8.0f), -100.0f, 100.0f);
			ReverseEdge.Respect = FMath::Clamp(BaseRespect + Rng.FRandRange(-8.0f, 8.0f), -100.0f, 100.0f);
			ReverseEdge.Familiarity = BaseFam;
			Relationships.Add(ReverseEdge);
		}
	}
}

ECountyTrafficVehicleArchetype UCountyTrafficDirectorSubsystem::PickWeightedArchetype()
{
	static const ECountyTrafficVehicleArchetype Pool[] = {
		ECountyTrafficVehicleArchetype::Sedan,
		ECountyTrafficVehicleArchetype::SUV,
		ECountyTrafficVehicleArchetype::Pickup,
		ECountyTrafficVehicleArchetype::Van,
		ECountyTrafficVehicleArchetype::Semi,
		ECountyTrafficVehicleArchetype::Bus,
		ECountyTrafficVehicleArchetype::Sports,
		ECountyTrafficVehicleArchetype::Patrol,
		ECountyTrafficVehicleArchetype::Ambulance,
		ECountyTrafficVehicleArchetype::Tractor
	};

	float TotalWeight = 0.0f;
	for (ECountyTrafficVehicleArchetype Type : Pool)
	{
		TotalWeight += GetArchetypeSpec(Type).SpawnWeight;
	}

	float Roll = Rng.FRandRange(0.0f, TotalWeight);
	for (ECountyTrafficVehicleArchetype Type : Pool)
	{
		Roll -= GetArchetypeSpec(Type).SpawnWeight;
		if (Roll <= 0.0f)
		{
			return Type;
		}
	}
	return ECountyTrafficVehicleArchetype::Sedan;
}

void UCountyTrafficDirectorSubsystem::SpawnInitialVehiclePool()
{
	if (Lanes.Num() == 0)
	{
		return;
	}

	const int32 DesiredCount = FMath::Clamp(Config.TargetActiveVehicles, 1, 200);
	for (int32 i = 0; i < DesiredCount; ++i)
	{
		const int32 LaneIdx = Rng.RandRange(0, Lanes.Num() - 1);
		FCountyLaneDefinition& Lane = Lanes[LaneIdx];
		const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
		if (SegIdx == INDEX_NONE)
		{
			continue;
		}

		FCountyTrafficAgentState Agent;
		Agent.AgentId = NextAgentId++;
		Agent.Archetype = (i == 0) ? ECountyTrafficVehicleArchetype::Patrol : ((i == 1) ? ECountyTrafficVehicleArchetype::Ambulance : PickWeightedArchetype());
		Agent.District = RoadSegments[SegIdx].District;
		Agent.CurrentLaneId = Lane.LaneId;
		Agent.LongitudinalMeters = Rng.FRandRange(5.0f, FMath::Max(6.0f, Lane.LengthMeters - 10.0f));
		Agent.DesiredSpeedFactor = Rng.FRandRange(0.88f, 1.12f);

		const FCountyTrafficArchetypeSpec Spec = GetArchetypeSpec(Agent.Archetype);
		const float LaneLimitMps = Lane.SpeedLimitKmh * CountyTrafficInternal::KmhToMps;
		Agent.SpeedMps = FMath::Min(Spec.MaxSpeedMps, LaneLimitMps * Agent.DesiredSpeedFactor * 0.78f);
		Agent.WorldLocation = EvaluateLaneWorldPosition(Lane, Agent.LongitudinalMeters, 0.0f, Agent.HeadingDeg);
		Agent.RandomSeed = Rng.RandRange(1, MAX_int32 - 1);

		if (i < Commuters.Num() && Commuters[i].bOwnsVehicle)
		{
			Agent.DriverCommuterId = Commuters[i].CommuterId;
			Commuters[i].AssignedVehicleAgentId = Agent.AgentId;
		}

		Lane.CurrentOccupancy++;
		Agents.Add(Agent);
	}

	RecomputeVehicleLODTiers(FVector::ZeroVector);
}

FVector UCountyTrafficDirectorSubsystem::EvaluateLaneWorldPosition(
	const FCountyLaneDefinition& Lane,
	float LongitudinalMeters,
	float LateralOffsetMeters,
	float& OutHeadingDeg) const
{
	const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
	if (SegIdx == INDEX_NONE)
	{
		OutHeadingDeg = 0.0f;
		return FVector::ZeroVector;
	}

	const FCountyRoadSegment& Seg = RoadSegments[SegIdx];
	const FVector Start = Lane.bForwardDirection ? Seg.StartPosition : Seg.EndPosition;
	const FVector End = Lane.bForwardDirection ? Seg.EndPosition : Seg.StartPosition;
	const FVector Dir = (End - Start).GetSafeNormal2D();
	// Right-hand perpendicular vector in Unreal XY plane (+X east, +Y north).
	const FVector RightVec(Dir.Y, -Dir.X, 0.0f);

	const float T = FMath::Clamp(LongitudinalMeters / FMath::Max(1.0f, Lane.LengthMeters), 0.0f, 1.0f);
	const float BaseLaneOffsetM = ((static_cast<float>(Lane.LaneIndex) + 0.5f) * Lane.WidthMeters) + LateralOffsetMeters;
	OutHeadingDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	return FMath::Lerp(Start, End, T) + (RightVec * BaseLaneOffsetM * CountyTrafficInternal::MetersToCm);
}

void UCountyTrafficDirectorSubsystem::AdvanceTrafficSimulation(
	float DeltaSeconds,
	float SimHour,
	int32 DayOfWeek,
	float WeatherRainIntensity01,
	const FVector& ObserverLocation)
{
	if (!bInitialized)
	{
		InitializeCountyNetwork(Config.Seed);
	}

	const float Dt = FMath::Clamp(DeltaSeconds, 0.0f, 1.0f);
	if (Dt <= 0.0f)
	{
		return;
	}

	SimClockSeconds += Dt;
	LastSimHour = CountyTrafficInternal::NormalizeHour(SimHour);
	LastDayOfWeek = ((DayOfWeek % 7) + 7) % 7;

	const float Rain = FMath::Clamp(WeatherRainIntensity01, 0.0f, 1.0f);
	const float WeatherSpeedMult = FMath::Lerp(1.0f, 0.78f, Rain);

	// Refresh road zone and lane speed limits dynamically.
	for (FCountyRoadSegment& Seg : RoadSegments)
	{
		Seg.ActiveSpeedLimitKmh = ComputeEffectiveSpeedLimitKmh(Seg.BaseSpeedLimitKmh, Seg.ZoneType, LastSimHour, WeatherSpeedMult, Config.bSchoolDayActive);
		for (FCountyRoadCrosswalk& CW : Seg.Crosswalks)
		{
			CW.bWalkPhaseActive = false;
		}
	}
	for (FCountyLaneDefinition& Lane : Lanes)
	{
		const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
		if (SegIdx != INDEX_NONE)
		{
			Lane.SpeedLimitKmh = RoadSegments[SegIdx].ActiveSpeedLimitKmh;
		}
		Lane.CurrentOccupancy = 0;
	}

	// Count active agents per lane before advancing intersections.
	for (const FCountyTrafficAgentState& Agent : Agents)
	{
		if (Agent.Mode == ECountyTrafficAgentMode::Parked || Agent.Mode == ECountyTrafficAgentMode::Despawned)
		{
			continue;
		}
		const int32 LaneIdx = FindLaneIndex(Agent.CurrentLaneId);
		if (LaneIdx != INDEX_NONE)
		{
			Lanes[LaneIdx].CurrentOccupancy++;
		}
	}

	// Advance every intersection signal and 4-way stop FIFO controller.
	for (FCountyIntersectionState& Intersection : Intersections)
	{
		Intersection.ApproachDetectorCounts.Init(0, 4);
		Intersection.LeftTurnDetectorCounts.Init(0, 4);

		for (const FCountyTrafficAgentState& Agent : Agents)
		{
			if (Agent.Mode == ECountyTrafficAgentMode::Parked || Agent.Mode == ECountyTrafficAgentMode::Despawned)
			{
				continue;
			}
			const int32 LaneIdx = FindLaneIndex(Agent.CurrentLaneId);
			if (LaneIdx == INDEX_NONE)
			{
				continue;
			}
			const FCountyLaneDefinition& Lane = Lanes[LaneIdx];
			const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
			if (SegIdx == INDEX_NONE)
			{
				continue;
			}
			const int32 OutNodeId = Lane.bForwardDirection ? RoadSegments[SegIdx].EndIntersectionId : RoadSegments[SegIdx].StartIntersectionId;
			if (OutNodeId == Intersection.IntersectionId && (Lane.LengthMeters - Agent.LongitudinalMeters) <= 28.0f)
			{
				const int32 Approach = FindApproachDirection(Intersection, RoadSegments[SegIdx]);
				if (Approach >= 0 && Approach < 4)
				{
					Intersection.ApproachDetectorCounts[Approach]++;
					if (Lane.TurnPermission == ECountyLaneTurnPermission::LeftOnly)
					{
						Intersection.LeftTurnDetectorCounts[Approach]++;
					}
				}
			}
		}

		AdvanceSignalController(Intersection, Dt, SimClockSeconds);
	}

	UpdateVehicleAgents(Dt, LastSimHour, WeatherSpeedMult, ObserverLocation);
	UpdateCommuters(Dt, LastSimHour, LastDayOfWeek, Rain);
	RecomputeVehicleLODTiers(ObserverLocation);

	// Periodically run a gossip diffusion pass.
	GossipAccumulatorSeconds += Dt;
	if (GossipAccumulatorSeconds >= 30.0f)
	{
		GossipAccumulatorSeconds = 0.0f;
		if (ActiveRumors.Num() > 0)
		{
			RunGossipRound(LastSimHour);
		}
	}
}

void UCountyTrafficDirectorSubsystem::UpdateVehicleAgents(
	float DeltaSeconds,
	float SimHour,
	float WeatherSpeedMultiplier,
	const FVector& ObserverLocation)
{
	// Gather active siren locations for yielding behavior.
	TArray<FVector> ActiveSirenPositions;
	for (const FCountyTrafficAgentState& Agent : Agents)
	{
		if (Agent.bSirenActive && !Agent.bIsStalled && Agent.Mode != ECountyTrafficAgentMode::Parked)
		{
			ActiveSirenPositions.Add(Agent.WorldLocation);
		}
	}

	for (int32 i = 0; i < Agents.Num(); ++i)
	{
		FCountyTrafficAgentState& Agent = Agents[i];
		if (Agent.Mode == ECountyTrafficAgentMode::Despawned)
		{
			continue;
		}

		// Handle stalled / awaiting-tow vehicles.
		if (Agent.bIsStalled || Agent.Mode == ECountyTrafficAgentMode::Stalled || Agent.Mode == ECountyTrafficAgentMode::AwaitingTow)
		{
			Agent.SpeedMps = FMath::Max(0.0f, Agent.SpeedMps - 4.0f * DeltaSeconds);
			Agent.bHazardLightsOn = true;
			Agent.StallElapsedSeconds += DeltaSeconds;
			if (Agent.StallElapsedSeconds > 20.0f && !Agent.bTowRequested)
			{
				Agent.bTowRequested = true;
				Agent.Mode = ECountyTrafficAgentMode::AwaitingTow;
			}
			continue;
		}

		// Handle parked dwell timer.
		if (Agent.Mode == ECountyTrafficAgentMode::Parked)
		{
			Agent.SpeedMps = 0.0f;
			Agent.DwellRemainingSeconds -= DeltaSeconds;
			if (Agent.DwellRemainingSeconds <= 0.0f)
			{
				if (Agent.ReservedParkingStallId != INDEX_NONE)
				{
					ReleaseParkingStall(Agent.ReservedParkingStallId);
					Agent.ReservedParkingStallId = INDEX_NONE;
				}
				Agent.Mode = ECountyTrafficAgentMode::Cruising;
			}
			continue;
		}

		const int32 LaneIdx = FindLaneIndex(Agent.CurrentLaneId);
		if (LaneIdx == INDEX_NONE)
		{
			continue;
		}
		const FCountyLaneDefinition& Lane = Lanes[LaneIdx];
		const int32 SegIdx = FindSegmentIndex(Lane.SegmentId);
		if (SegIdx == INDEX_NONE)
		{
			continue;
		}
		const FCountyRoadSegment& Seg = RoadSegments[SegIdx];
		Agent.District = Seg.District;

		const FCountyTrafficArchetypeSpec Spec = GetArchetypeSpec(Agent.Archetype);

		// Optional stochastic mechanical breakdown check (never during siren response).
		if (Config.bEnableRandomBreakdowns && !Agent.bSirenActive && Agent.SpeedMps > 5.0f)
		{
			const float BreakdownProb = Spec.BreakdownChancePerHour * (DeltaSeconds / 3600.0f);
			if (BreakdownProb > 0.0f && Rng.FRand() < BreakdownProb)
			{
				Agent.bIsStalled = true;
				Agent.bHazardLightsOn = true;
				Agent.Mode = ECountyTrafficAgentMode::Stalled;
				Agent.BreakdownReason = CountyTrafficInternal::PickArchetypeBreakdownReason(Agent.Archetype, Rng);
				Agent.StallElapsedSeconds = 0.0f;
				continue;
			}
		}

		// Yield to nearby emergency sirens by pulling right and slowing smoothly.
		bool bShouldYieldToSiren = false;
		if (!Agent.bSirenActive && ActiveSirenPositions.Num() > 0)
		{
			const float SirenRadiusCm = Config.SirenYieldRadiusMeters * CountyTrafficInternal::MetersToCm;
			for (const FVector& SirenPos : ActiveSirenPositions)
			{
				if (FVector::DistSquared2D(Agent.WorldLocation, SirenPos) <= SirenRadiusCm * SirenRadiusCm)
				{
					bShouldYieldToSiren = true;
					break;
				}
			}
		}

		// Find nearest lead vehicle ahead in the same lane.
		float NearestLeadGapM = 1000.0f;
		float NearestLeadSpeedMps = Spec.MaxSpeedMps;
		bool bHasLead = false;
		for (int32 j = 0; j < Agents.Num(); ++j)
		{
			if (i == j)
			{
				continue;
			}
			const FCountyTrafficAgentState& Other = Agents[j];
			if (Other.CurrentLaneId != Agent.CurrentLaneId || Other.Mode == ECountyTrafficAgentMode::Parked || Other.Mode == ECountyTrafficAgentMode::Despawned)
			{
				continue;
			}
			const float DeltaLong = Other.LongitudinalMeters - Agent.LongitudinalMeters;
			if (DeltaLong > 0.0f)
			{
				const FCountyTrafficArchetypeSpec OtherSpec = GetArchetypeSpec(Other.Archetype);
				const float BumperGap = DeltaLong - OtherSpec.LengthMeters;
				if (BumperGap < NearestLeadGapM)
				{
					NearestLeadGapM = BumperGap;
					NearestLeadSpeedMps = Other.SpeedMps;
					bHasLead = true;
				}
			}
		}

		// Evaluate signal or 4-way stop line constraint at end of lane.
		const float DistToStopLineM = Lane.LengthMeters - Agent.LongitudinalMeters;
		const int32 OutNodeId = Lane.bForwardDirection ? Seg.EndIntersectionId : Seg.StartIntersectionId;
		const int32 NodeIdx = FindIntersectionIndex(OutNodeId);
		bool bMustStopAtLine = false;

		if (NodeIdx != INDEX_NONE && DistToStopLineM <= 26.0f && DistToStopLineM >= 0.0f)
		{
			FCountyIntersectionState& Node = Intersections[NodeIdx];
			const int32 Approach = FindApproachDirection(Node, Seg);

			if (Node.ControlType == ECountySignalControlType::FourWayStop)
			{
				if (Node.ActiveClearanceAgentId == Agent.AgentId)
				{
					Agent.bIsEnqueuedAtFourWayStop = false;
					bMustStopAtLine = false;
				}
				else
				{
					if (!Agent.bIsEnqueuedAtFourWayStop && DistToStopLineM <= 12.0f && Agent.SpeedMps <= 1.8f)
					{
						EnqueueFourWayStop(Node, Agent.AgentId, Approach, SimClockSeconds, 0);
						Agent.bIsEnqueuedAtFourWayStop = true;
					}
					bMustStopAtLine = true;
					Agent.Mode = ECountyTrafficAgentMode::WaitingAtStop;
				}
			}
			else if (Node.ControlType == ECountySignalControlType::FixedCycleLight ||
				Node.ControlType == ECountySignalControlType::ActuatedLight)
			{
				const bool bProtectedLeft = (Lane.TurnPermission == ECountyLaneTurnPermission::LeftOnly);
				const ECountySignalAspect Aspect = QuerySignalAspectForApproach(Node, Approach, bProtectedLeft);
				if (Aspect == ECountySignalAspect::Red || Aspect == ECountySignalAspect::Yellow || Aspect == ECountySignalAspect::ProtectedLeftYellow)
				{
					if (Agent.bSirenActive)
					{
						const int32 Axis = (Approach == 0 || Approach == 2) ? 0 : 1;
						ApplyEmergencyPreemption(Node, Axis, Agent.AgentId, 16.0f);
					}
					else
					{
						bMustStopAtLine = true;
						Agent.Mode = ECountyTrafficAgentMode::WaitingAtSignal;
					}
				}
			}
		}

		if (bMustStopAtLine && (DistToStopLineM - 2.0f) < NearestLeadGapM)
		{
			NearestLeadGapM = FMath::Max(0.0f, DistToStopLineM - 2.0f);
			NearestLeadSpeedMps = 0.0f;
			bHasLead = true;
		}

		// Compute IDM longitudinal acceleration.
		const float LaneSpeedLimitMps = Lane.SpeedLimitKmh * CountyTrafficInternal::KmhToMps;
		float TargetSpeedMps = FMath::Min(Spec.MaxSpeedMps, LaneSpeedLimitMps * Agent.DesiredSpeedFactor);
		if (Agent.bSirenActive)
		{
			TargetSpeedMps = FMath::Min(Spec.MaxSpeedMps, TargetSpeedMps * 1.32f);
		}
		if (bShouldYieldToSiren)
		{
			TargetSpeedMps = FMath::Min(TargetSpeedMps, 2.2f);
			Agent.LateralOffsetMeters = FMath::FInterpTo(Agent.LateralOffsetMeters, 1.35f, DeltaSeconds, 2.2f);
			Agent.Mode = ECountyTrafficAgentMode::PullingOverForSiren;
			Agent.BlinkerState = 1;
		}
		else
		{
			Agent.LateralOffsetMeters = FMath::FInterpTo(Agent.LateralOffsetMeters, 0.0f, DeltaSeconds, 1.8f);
			if (!bMustStopAtLine)
			{
				Agent.Mode = ECountyTrafficAgentMode::Cruising;
				Agent.BlinkerState = 0;
			}
		}

		FCountyIDMParameters IDM;
		IDM.DesiredSpeedMps = FMath::Max(0.5f, TargetSpeedMps);
		IDM.CurrentSpeedMps = Agent.SpeedMps;
		IDM.LeadGapMeters = NearestLeadGapM;
		IDM.LeadSpeedMps = NearestLeadSpeedMps;
		IDM.MaxAccelMps2 = Spec.IDMMaxAccelMps2;
		IDM.ComfortDecelMps2 = Spec.IDMComfortDecelMps2;
		IDM.MinGapMeters = Spec.MinGapMeters;
		IDM.DesiredTimeHeadwaySeconds = Spec.DesiredTimeHeadwaySeconds;
		IDM.MaxBrakingMps2 = Spec.MaxBrakingMps2 * FMath::Lerp(1.0f, 0.72f, 1.0f - WeatherSpeedMultiplier);
		IDM.bHasLeadObstacle = bHasLead;

		Agent.AccelerationMps2 = ComputeIDMAcceleration(IDM);
		Agent.SpeedMps = FMath::Clamp(Agent.SpeedMps + Agent.AccelerationMps2 * DeltaSeconds, 0.0f, Spec.MaxSpeedMps);

		const float StepMeters = Agent.SpeedMps * DeltaSeconds;
		Agent.LongitudinalMeters += StepMeters;
		Agent.OdometerMeters += StepMeters;

		// Transition smoothly to next connected lane when passing the outbound intersection node.
		if (Agent.LongitudinalMeters >= Lane.LengthMeters)
		{
			Agent.bIsEnqueuedAtFourWayStop = false;
			if (NodeIdx != INDEX_NONE && Intersections[NodeIdx].ActiveClearanceAgentId == Agent.AgentId)
			{
				Intersections[NodeIdx].ActiveClearanceAgentId = INDEX_NONE;
				Intersections[NodeIdx].ClearanceElapsedSeconds = 0.0f;
				Intersections[NodeIdx].VehiclesCleared++;
			}

			if (Lane.OutboundLaneIds.Num() > 0)
			{
				const int32 PickIdx = Rng.RandRange(0, Lane.OutboundLaneIds.Num() - 1);
				Agent.CurrentLaneId = Lane.OutboundLaneIds[PickIdx];
				Agent.LongitudinalMeters = 0.0f;
			}
			else
			{
				Agent.LongitudinalMeters = FMath::Max(0.0f, Lane.LengthMeters - 1.0f);
				Agent.SpeedMps = 0.0f;
			}
		}

		const int32 UpdatedLaneIdx = FindLaneIndex(Agent.CurrentLaneId);
		if (UpdatedLaneIdx != INDEX_NONE)
		{
			Agent.WorldLocation = EvaluateLaneWorldPosition(Lanes[UpdatedLaneIdx], Agent.LongitudinalMeters, Agent.LateralOffsetMeters, Agent.HeadingDeg);
		}
		Agent.DistanceToObserverCm = FVector::Dist2D(Agent.WorldLocation, ObserverLocation);
	}

	(void)SimHour;
}

void UCountyTrafficDirectorSubsystem::UpdateCommuters(float DeltaSeconds, float SimHour, int32 DayOfWeek, float WeatherRainIntensity01)
{
	const float DeltaHours = DeltaSeconds / 3600.0f;
	const float WeatherComfort = FMath::Lerp(1.0f, 0.58f, FMath::Clamp(WeatherRainIntensity01, 0.0f, 1.0f));

	for (FCountyCommuterProfile& Profile : Commuters)
	{
		Profile.PreviousActivity = Profile.CurrentActivity;
		Profile.CurrentActivity = ComputeCommuterActivityForHour(Profile, SimHour, DayOfWeek);

		float Safety01 = 0.85f;
		switch (Profile.CurrentActivity)
		{
		case ECountyCommuterActivity::Sleep:
			Profile.CurrentDistrict = Profile.HomeDistrict;
			Safety01 = 0.96f;
			break;
		case ECountyCommuterActivity::WorkShift:
			Profile.CurrentDistrict = Profile.WorkDistrict;
			Safety01 = (Profile.WorkDistrict == ECountyTrafficDistrict::Industrial) ? 0.78f : 0.88f;
			break;
		case ECountyCommuterActivity::Lunch:
		case ECountyCommuterActivity::Errands:
			Profile.CurrentDistrict = ECountyTrafficDistrict::MainStreet;
			Safety01 = 0.86f;
			break;
		case ECountyCommuterActivity::Leisure:
			Profile.CurrentDistrict = (DayOfWeek == 0 || DayOfWeek == 6) ? ECountyTrafficDistrict::Lakefront : ECountyTrafficDistrict::Civic;
			Safety01 = 0.90f;
			break;
		case ECountyCommuterActivity::CommuteWork:
		case ECountyCommuterActivity::CommuteHome:
			Profile.CommuteProgress = FMath::Fmod(Profile.CommuteProgress + DeltaSeconds * 0.04f, 1.0f);
			Safety01 = FMath::Lerp(0.84f, 0.68f, WeatherRainIntensity01);
			break;
		default:
			break;
		}

		// Move commuter anchor toward assigned vehicle when driving, else district hub.
		if ((Profile.CurrentActivity == ECountyCommuterActivity::CommuteWork ||
			Profile.CurrentActivity == ECountyCommuterActivity::CommuteHome) &&
			Profile.AssignedVehicleAgentId != INDEX_NONE)
		{
			const int32 VehIdx = FindAgentIndex(Profile.AssignedVehicleAgentId);
			if (VehIdx != INDEX_NONE)
			{
				Profile.WorldLocation = Agents[VehIdx].WorldLocation;
			}
		}
		else
		{
			const FVector DistrictTarget = GetDistrictCenterLocation(Profile.CurrentDistrict);
			Profile.WorldLocation = FMath::VInterpTo(Profile.WorldLocation, DistrictTarget, DeltaSeconds, 0.1f);
		}

		TickCommuterNeedsAndMood(Profile, DeltaHours, Safety01, WeatherComfort);
	}
}

void UCountyTrafficDirectorSubsystem::RecomputeVehicleLODTiers(const FVector& ObserverLocation)
{
	TArray<int32> SortedIndices;
	SortedIndices.Reserve(Agents.Num());
	for (int32 i = 0; i < Agents.Num(); ++i)
	{
		Agents[i].DistanceToObserverCm = FVector::Dist2D(Agents[i].WorldLocation, ObserverLocation);
		SortedIndices.Add(i);
	}

	SortedIndices.Sort([this](int32 A, int32 B)
	{
		return Agents[A].DistanceToObserverCm < Agents[B].DistanceToObserverCm;
	});

	int32 FullUsed = 0;
	int32 ReducedUsed = 0;
	for (int32 Idx : SortedIndices)
	{
		FCountyTrafficAgentState& Agent = Agents[Idx];
		ECountyTrafficLODTier Tier = ComputeAgentLODTier(
			Agent.DistanceToObserverCm,
			Config.FullLODRadiusCm,
			Config.ReducedLODRadiusCm,
			Agent.bSirenActive);

		if (Tier == ECountyTrafficLODTier::Full && FullUsed >= Config.MaxFullLODVehicles)
		{
			Tier = ECountyTrafficLODTier::Reduced;
		}
		if (Tier == ECountyTrafficLODTier::Reduced && ReducedUsed >= Config.MaxReducedLODVehicles)
		{
			Tier = ECountyTrafficLODTier::Virtual;
		}

		Agent.LODTier = Tier;
		if (Tier == ECountyTrafficLODTier::Full)
		{
			FullUsed++;
		}
		else if (Tier == ECountyTrafficLODTier::Reduced)
		{
			ReducedUsed++;
		}
	}
}

// ============================================================================
// Runtime Actions & Queries
// ============================================================================

bool UCountyTrafficDirectorSubsystem::RequestIntersectionPreemption(int32 IntersectionId, int32 PriorityAxis, int32 CallerAgentId, float HoldSeconds)
{
	const int32 Idx = FindIntersectionIndex(IntersectionId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	return ApplyEmergencyPreemption(Intersections[Idx], PriorityAxis, CallerAgentId, HoldSeconds);
}

bool UCountyTrafficDirectorSubsystem::ClearIntersectionPreemption(int32 IntersectionId)
{
	const int32 Idx = FindIntersectionIndex(IntersectionId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	FCountyIntersectionState& Node = Intersections[Idx];
	if (!Node.bEmergencyPreemptionActive)
	{
		return false;
	}
	const int32 WasAxis = Node.ActivePreemptionAxis;
	Node.bEmergencyPreemptionActive = false;
	Node.ActivePreemptionAxis = INDEX_NONE;
	Node.PendingPreemptionAxis = INDEX_NONE;
	Node.PreemptionCallerAgentId = INDEX_NONE;
	Node.PreemptionRemainingSeconds = 0.0f;
	CountyTrafficInternal::EnterPhase(Node, (WasAxis == 0) ? ECountySignalPhase::NorthSouthYellow : ECountySignalPhase::EastWestYellow);
	return true;
}

bool UCountyTrafficDirectorSubsystem::RequestPedestrianCrossing(int32 IntersectionId, int32 ApproachDirection)
{
	const int32 Idx = FindIntersectionIndex(IntersectionId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	FCountyIntersectionState& Node = Intersections[Idx];
	CountyTrafficInternal::EnsureArraySizes(Node);
	const int32 Dir = ((ApproachDirection % 4) + 4) % 4;
	Node.PedestrianRequests[Dir] = true;
	return true;
}

bool UCountyTrafficDirectorSubsystem::TriggerVehicleBreakdown(int32 AgentId, const FString& Reason, bool bRequestTow)
{
	const int32 Idx = FindAgentIndex(AgentId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	FCountyTrafficAgentState& Agent = Agents[Idx];
	Agent.bIsStalled = true;
	Agent.bHazardLightsOn = true;
	Agent.bTowRequested = bRequestTow;
	Agent.BreakdownReason = Reason.IsEmpty() ? TEXT("Mechanical stall") : Reason;
	Agent.StallElapsedSeconds = 0.0f;
	Agent.Mode = bRequestTow ? ECountyTrafficAgentMode::AwaitingTow : ECountyTrafficAgentMode::Stalled;
	return true;
}

bool UCountyTrafficDirectorSubsystem::RequestTowService(int32 AgentId)
{
	const int32 Idx = FindAgentIndex(AgentId);
	if (Idx == INDEX_NONE || !Agents[Idx].bIsStalled)
	{
		return false;
	}
	Agents[Idx].bTowRequested = true;
	Agents[Idx].Mode = ECountyTrafficAgentMode::AwaitingTow;
	return true;
}

bool UCountyTrafficDirectorSubsystem::CompleteTowService(int32 AgentId, bool bRepairInPlace)
{
	const int32 Idx = FindAgentIndex(AgentId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	FCountyTrafficAgentState& Agent = Agents[Idx];
	Agent.bIsStalled = false;
	Agent.bTowRequested = false;
	Agent.bHazardLightsOn = false;
	Agent.BreakdownReason.Reset();
	Agent.StallElapsedSeconds = 0.0f;
	Agent.Mode = bRepairInPlace ? ECountyTrafficAgentMode::Cruising : ECountyTrafficAgentMode::Despawned;
	return true;
}

bool UCountyTrafficDirectorSubsystem::SetAgentSirenActive(int32 AgentId, bool bActive)
{
	const int32 Idx = FindAgentIndex(AgentId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	const FCountyTrafficArchetypeSpec Spec = GetArchetypeSpec(Agents[Idx].Archetype);
	if (!Spec.bSirenCapable)
	{
		return false;
	}
	Agents[Idx].bSirenActive = bActive;
	return true;
}

int32 UCountyTrafficDirectorSubsystem::FindAvailableParkingStall(
	ECountyTrafficDistrict District,
	const FVector& NearLocation,
	float VehicleLengthMeters,
	bool bAllowPaid) const
{
	int32 BestStallId = INDEX_NONE;
	float BestDistSq = TNumericLimits<float>::Max();
	for (const FCountyParkingStall& Stall : ParkingStalls)
	{
		if (Stall.District != District || Stall.bOccupied || Stall.ReservedByAgentId != INDEX_NONE)
		{
			continue;
		}
		if (Stall.StallType == ECountyParkingStallType::EmergencyOnly)
		{
			continue;
		}
		if (!bAllowPaid && Stall.HourlyFeeCents > 0)
		{
			continue;
		}
		if (VehicleLengthMeters > Stall.MaxVehicleLengthMeters)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(Stall.WorldPosition, NearLocation);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestStallId = Stall.StallId;
		}
	}
	return BestStallId;
}

bool UCountyTrafficDirectorSubsystem::ReserveParkingStall(int32 StallId, int32 AgentId)
{
	const int32 StallIdx = FindStallIndex(StallId);
	if (StallIdx == INDEX_NONE)
	{
		return false;
	}
	FCountyParkingStall& Stall = ParkingStalls[StallIdx];
	if (Stall.bOccupied || (Stall.ReservedByAgentId != INDEX_NONE && Stall.ReservedByAgentId != AgentId))
	{
		return false;
	}
	Stall.ReservedByAgentId = AgentId;
	Stall.bOccupied = true;

	const int32 AgentIdx = FindAgentIndex(AgentId);
	if (AgentIdx != INDEX_NONE)
	{
		Agents[AgentIdx].ReservedParkingStallId = StallId;
		Agents[AgentIdx].Mode = ECountyTrafficAgentMode::Parked;
		Agents[AgentIdx].SpeedMps = 0.0f;
		Agents[AgentIdx].WorldLocation = Stall.WorldPosition;
		Agents[AgentIdx].HeadingDeg = Stall.HeadingDeg;
		Agents[AgentIdx].DwellRemainingSeconds = 120.0f;
	}
	return true;
}

bool UCountyTrafficDirectorSubsystem::ReleaseParkingStall(int32 StallId)
{
	const int32 StallIdx = FindStallIndex(StallId);
	if (StallIdx == INDEX_NONE)
	{
		return false;
	}
	ParkingStalls[StallIdx].ReservedByAgentId = INDEX_NONE;
	ParkingStalls[StallIdx].bOccupied = false;
	return true;
}

int32 UCountyTrafficDirectorSubsystem::PostGossipRumor(
	int32 OriginCommuterId,
	ECountyGossipTopic Topic,
	ECountyGossipSentiment Sentiment,
	FName SubjectId,
	const FString& SummaryText,
	float Credibility,
	float LifetimeHours)
{
	FCountyGossipPacket Packet;
	Packet.RumorId = NextRumorId++;
	Packet.Topic = Topic;
	Packet.Sentiment = Sentiment;
	Packet.OriginCommuterId = OriginCommuterId;
	Packet.SubjectId = SubjectId;
	Packet.SummaryText = SummaryText;
	Packet.Intensity = (Sentiment == ECountyGossipSentiment::Scandal || Sentiment == ECountyGossipSentiment::Urgent) ? 0.92f : 0.65f;
	Packet.Credibility = FMath::Clamp(Credibility, 0.1f, 1.0f);
	Packet.HopCount = 0;
	Packet.MaxHops = 5;
	Packet.CreatedSimHour = LastSimHour;
	Packet.ExpirySimHour = LastSimHour + FMath::Max(2.0f, LifetimeHours);
	Packet.HeardByCommuterIds.AddUnique(OriginCommuterId);

	ActiveRumors.Add(Packet);
	return Packet.RumorId;
}

int32 UCountyTrafficDirectorSubsystem::RunGossipRound(float SimHour)
{
	// Prune expired rumors first.
	ActiveRumors.RemoveAll([SimHour](const FCountyGossipPacket& Packet)
	{
		return SimHour >= Packet.ExpirySimHour;
	});

	int32 RelayCount = 0;
	TArray<FCountyGossipPacket> NewlyCreated;

	for (FCountyGossipPacket& Packet : ActiveRumors)
	{
		if (Packet.HopCount >= Packet.MaxHops)
		{
			continue;
		}
		for (FCountyRelationshipEdge& Edge : Relationships)
		{
			if (!Packet.HeardByCommuterIds.Contains(Edge.FromCommuterId))
			{
				continue;
			}
			const int32 SpeakerIdx = FindCommuterIndex(Edge.FromCommuterId);
			const int32 ListenerIdx = FindCommuterIndex(Edge.ToCommuterId);
			if (SpeakerIdx == INDEX_NONE || ListenerIdx == INDEX_NONE)
			{
				continue;
			}

			FCountyGossipPacket Relayed;
			if (PropagateGossipStep(Packet, Commuters[SpeakerIdx], Commuters[ListenerIdx], Edge, SimHour, Rng, Relayed))
			{
				Packet.HeardByCommuterIds.AddUnique(Edge.ToCommuterId);
				Packet.HopCount = FMath::Max(Packet.HopCount, Relayed.HopCount);
				Packet.Credibility = FMath::Min(Packet.Credibility, Relayed.Credibility);
				RelayCount++;
			}
		}
	}

	(void)NewlyCreated;
	return RelayCount;
}

bool UCountyTrafficDirectorSubsystem::GetIntersectionState(int32 IntersectionId, FCountyIntersectionState& OutState) const
{
	const int32 Idx = FindIntersectionIndex(IntersectionId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutState = Intersections[Idx];
	return true;
}

bool UCountyTrafficDirectorSubsystem::GetRoadSegment(int32 SegmentId, FCountyRoadSegment& OutSegment) const
{
	const int32 Idx = FindSegmentIndex(SegmentId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutSegment = RoadSegments[Idx];
	return true;
}

bool UCountyTrafficDirectorSubsystem::GetLaneDefinition(int32 LaneId, FCountyLaneDefinition& OutLane) const
{
	const int32 Idx = FindLaneIndex(LaneId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutLane = Lanes[Idx];
	return true;
}

bool UCountyTrafficDirectorSubsystem::GetAgentState(int32 AgentId, FCountyTrafficAgentState& OutAgent) const
{
	const int32 Idx = FindAgentIndex(AgentId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutAgent = Agents[Idx];
	return true;
}

TArray<FCountyTrafficAgentState> UCountyTrafficDirectorSubsystem::GetAgentsInDistrict(ECountyTrafficDistrict District) const
{
	TArray<FCountyTrafficAgentState> Results;
	for (const FCountyTrafficAgentState& Agent : Agents)
	{
		if (Agent.District == District && Agent.Mode != ECountyTrafficAgentMode::Despawned)
		{
			Results.Add(Agent);
		}
	}
	return Results;
}

bool UCountyTrafficDirectorSubsystem::GetCommuterProfile(int32 CommuterId, FCountyCommuterProfile& OutProfile) const
{
	const int32 Idx = FindCommuterIndex(CommuterId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutProfile = Commuters[Idx];
	return true;
}

bool UCountyTrafficDirectorSubsystem::GetRelationshipEdge(int32 FromCommuterId, int32 ToCommuterId, FCountyRelationshipEdge& OutEdge) const
{
	const int32 Idx = FindRelationshipIndex(FromCommuterId, ToCommuterId);
	if (Idx == INDEX_NONE)
	{
		return false;
	}
	OutEdge = Relationships[Idx];
	return true;
}

TArray<FCountyDistrictFootTrafficSample> UCountyTrafficDirectorSubsystem::GetAllDistrictFootTraffic(
	float SimHour,
	int32 DayOfWeek,
	float WeatherRainIntensity01) const
{
	static const ECountyTrafficDistrict Districts[] = {
		ECountyTrafficDistrict::Civic,
		ECountyTrafficDistrict::MainStreet,
		ECountyTrafficDistrict::Residential,
		ECountyTrafficDistrict::Industrial,
		ECountyTrafficDistrict::Roadside,
		ECountyTrafficDistrict::RuralGateway,
		ECountyTrafficDistrict::Lakefront,
		ECountyTrafficDistrict::HighwayCorridor
	};
	TArray<FCountyDistrictFootTrafficSample> Samples;
	Samples.Reserve(UE_ARRAY_COUNT(Districts));
	for (ECountyTrafficDistrict Dist : Districts)
	{
		Samples.Add(EvaluateDistrictFootTraffic(Dist, SimHour, DayOfWeek, WeatherRainIntensity01));
	}
	return Samples;
}

FCountyTrafficLODSummary UCountyTrafficDirectorSubsystem::GetLODSummary() const
{
	FCountyTrafficLODSummary Summary;
	float SpeedSum = 0.0f;
	int32 MovingCount = 0;

	for (const FCountyTrafficAgentState& Agent : Agents)
	{
		if (Agent.Mode == ECountyTrafficAgentMode::Despawned)
		{
			continue;
		}
		Summary.TotalAgents++;
		switch (Agent.LODTier)
		{
		case ECountyTrafficLODTier::Full: Summary.FullLODCount++; break;
		case ECountyTrafficLODTier::Reduced: Summary.ReducedLODCount++; break;
		case ECountyTrafficLODTier::Virtual: Summary.VirtualLODCount++; break;
		}
		if (Agent.Mode == ECountyTrafficAgentMode::Parked)
		{
			Summary.ParkedCount++;
		}
		if (Agent.bIsStalled)
		{
			Summary.StalledCount++;
		}
		if (Agent.bTowRequested)
		{
			Summary.TowRequestedCount++;
		}
		if (Agent.bSirenActive)
		{
			Summary.ActiveSirenCount++;
		}
		if (Agent.SpeedMps > 0.5f)
		{
			SpeedSum += Agent.SpeedMps;
			MovingCount++;
		}
	}

	Summary.AverageMovingSpeedMps = (MovingCount > 0) ? (SpeedSum / static_cast<float>(MovingCount)) : 0.0f;
	for (const FCountyIntersectionState& Node : Intersections)
	{
		Summary.TotalIntersectionClearances += Node.VehiclesCleared;
	}
	return Summary;
}

FCountyTrafficSnapshot UCountyTrafficDirectorSubsystem::BuildSnapshot() const
{
	FCountyTrafficSnapshot Snap;
	Snap.Seed = Config.Seed;
	Snap.SimHour = LastSimHour;
	Snap.DayOfWeek = LastDayOfWeek;
	Snap.IntersectionCount = Intersections.Num();
	Snap.RoadSegmentCount = RoadSegments.Num();
	Snap.LaneCount = Lanes.Num();
	Snap.ParkingStallCount = ParkingStalls.Num();
	for (const FCountyParkingStall& Stall : ParkingStalls)
	{
		if (!Stall.bOccupied)
		{
			Snap.AvailableParkingCount++;
		}
	}
	Snap.CommuterCount = Commuters.Num();
	Snap.ActiveRumorCount = ActiveRumors.Num();
	Snap.LODSummary = GetLODSummary();
	return Snap;
}

int32 UCountyTrafficDirectorSubsystem::FindApproachDirection(const FCountyIntersectionState& Intersection, const FCountyRoadSegment& Segment) const
{
	const FVector OtherPos = (Segment.EndIntersectionId == Intersection.IntersectionId) ? Segment.StartPosition : Segment.EndPosition;
	const FVector ToApproach = (OtherPos - Intersection.WorldPosition).GetSafeNormal2D();
	// 0=North (+Y), 1=East (+X), 2=South (-Y), 3=West (-X).
	if (FMath::Abs(ToApproach.Y) >= FMath::Abs(ToApproach.X))
	{
		return (ToApproach.Y >= 0.0f) ? 0 : 2;
	}
	return (ToApproach.X >= 0.0f) ? 1 : 3;
}

int32 UCountyTrafficDirectorSubsystem::FindRelationshipIndex(int32 FromId, int32 ToId) const
{
	for (int32 i = 0; i < Relationships.Num(); ++i)
	{
		if (Relationships[i].FromCommuterId == FromId && Relationships[i].ToCommuterId == ToId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindIntersectionIndex(int32 IntersectionId) const
{
	for (int32 i = 0; i < Intersections.Num(); ++i)
	{
		if (Intersections[i].IntersectionId == IntersectionId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindSegmentIndex(int32 SegmentId) const
{
	for (int32 i = 0; i < RoadSegments.Num(); ++i)
	{
		if (RoadSegments[i].SegmentId == SegmentId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindLaneIndex(int32 LaneId) const
{
	for (int32 i = 0; i < Lanes.Num(); ++i)
	{
		if (Lanes[i].LaneId == LaneId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindAgentIndex(int32 AgentId) const
{
	for (int32 i = 0; i < Agents.Num(); ++i)
	{
		if (Agents[i].AgentId == AgentId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindStallIndex(int32 StallId) const
{
	for (int32 i = 0; i < ParkingStalls.Num(); ++i)
	{
		if (ParkingStalls[i].StallId == StallId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UCountyTrafficDirectorSubsystem::FindCommuterIndex(int32 CommuterId) const
{
	for (int32 i = 0; i < Commuters.Num(); ++i)
	{
		if (Commuters[i].CommuterId == CommuterId)
		{
			return i;
		}
	}
	return INDEX_NONE;
}
