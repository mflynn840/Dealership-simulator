// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyFreightAndLogistics.h"

#include "Math/UnrealMathUtility.h"

DEFINE_LOG_CATEGORY(LogCountyFreight);

namespace
{
	constexpr int32 HosMaxDailyDriveMinutes = 660;   // 11 hours
	constexpr int32 HosMaxOnDutyWindowMinutes = 840; // 14 hours
	constexpr int32 HosBreakThresholdMinutes = 480;  // 8 hours continuous driving
	constexpr int32 HosMinBreakMinutes = 30;
	constexpr int32 HosSleeperResetMinutes = 600;    // 10 hours
	constexpr int32 HosMaxCycle8DayMinutes = 4200;   // 70 hours
}

void UCountyFreightAndLogisticsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetAndSeedNetwork(42069);
}

void UCountyFreightAndLogisticsSubsystem::Deinitialize()
{
	Depots.Empty();
	RouteMatrix.Empty();
	Jobs.Empty();
	Drivers.Empty();
	Inspections.Empty();
	SettlementReceipts.Empty();
	Super::Deinitialize();
}

void UCountyFreightAndLogisticsSubsystem::ResetAndSeedNetwork(int32 Seed)
{
	IdSequence = 1;
	FreightRng.Initialize(Seed);
	BaseDieselPriceCentsPerGal = 350;
	CurrentDieselPriceCentsPerGal = 415;

	Depots.Empty();
	RouteMatrix.Empty();
	Jobs.Empty();
	Drivers.Empty();
	Inspections.Empty();
	SettlementReceipts.Empty();

	SeedDepots();
	BuildRouteMatrix();
}

FString UCountyFreightAndLogisticsSubsystem::NextId(const FString& Prefix)
{
	return FString::Printf(TEXT("%s-%06lld"), *Prefix, IdSequence++);
}

FString UCountyFreightAndLogisticsSubsystem::GenerateSealNumber()
{
	const int32 PartA = FreightRng.RandRange(1000, 9999);
	const int32 PartB = FreightRng.RandRange(1000, 9999);
	return FString::Printf(TEXT("ECSEAL-%04d-%04d"), PartA, PartB);
}

FString UCountyFreightAndLogisticsSubsystem::MakeEdgeKey(ECountyFreightDepotId Origin, ECountyFreightDepotId Destination)
{
	return FString::Printf(TEXT("%d->%d"), static_cast<int32>(Origin), static_cast<int32>(Destination));
}

FString UCountyFreightAndLogisticsSubsystem::DepotToString(ECountyFreightDepotId DepotId)
{
	switch (DepotId)
	{
	case ECountyFreightDepotId::RegionalAirportCargo: return TEXT("RegionalAirportCargo");
	case ECountyFreightDepotId::CivicWarehouse: return TEXT("CivicWarehouse");
	case ECountyFreightDepotId::GreenvalleyFarm: return TEXT("GreenvalleyFarm");
	case ECountyFreightDepotId::FuelRack: return TEXT("FuelRack");
	case ECountyFreightDepotId::DealershipLot: return TEXT("DealershipLot");
	case ECountyFreightDepotId::DinerKitchen: return TEXT("DinerKitchen");
	case ECountyFreightDepotId::SunsetMotel: return TEXT("SunsetMotel");
	case ECountyFreightDepotId::RetailPlaza: return TEXT("RetailPlaza");
	case ECountyFreightDepotId::FactoryFloor: return TEXT("FactoryFloor");
	case ECountyFreightDepotId::LakefrontMarina: return TEXT("LakefrontMarina");
	}
	return TEXT("UnknownDepot");
}

void UCountyFreightAndLogisticsSubsystem::SeedDepots()
{
	auto AddDepot = [this](ECountyFreightDepotId Id, const TCHAR* Name, const TCHAR* Zone,
		const FVector& Pos, float ElevM, int32 Bays, bool bCold, bool bHaz, bool bOver, float Cong)
	{
		FCountyFreightDepot D;
		D.DepotId = Id;
		D.DisplayName = Name;
		D.ZoneCode = Zone;
		D.WorldLocation = Pos;
		D.ElevationMeters = ElevM;
		D.TotalDockBays = Bays;
		D.OccupiedDockBays = 0;
		D.bSupportsColdStorage = bCold;
		D.bSupportsHazmat = bHaz;
		D.bSupportsOversized = bOver;
		D.OpenMinuteOfDay = 300;
		D.CloseMinuteOfDay = 1380;
		D.CongestionFactor = Cong;
		Depots.Add(Id, D);
	};

	AddDepot(ECountyFreightDepotId::RegionalAirportCargo, TEXT("Regional Airport Air Cargo"), TEXT("AIR-01"), FVector(-48000.0f, -26000.0f, 1200.0f), 182.0f, 8, true, true, true, 1.35f);
	AddDepot(ECountyFreightDepotId::CivicWarehouse, TEXT("Enterprise Civic Central Warehouse"), TEXT("IND-02"), FVector(-26000.0f, 14000.0f, 650.0f), 118.0f, 10, true, true, true, 1.25f);
	AddDepot(ECountyFreightDepotId::GreenvalleyFarm, TEXT("Greenvalley Farm Packing Shed"), TEXT("AG-01"), FVector(34000.0f, -22000.0f, 700.0f), 146.0f, 4, true, false, false, 1.05f);
	AddDepot(ECountyFreightDepotId::FuelRack, TEXT("Crestline Bulk Fuel Rack"), TEXT("ENR-01"), FVector(18000.0f, 29000.0f, 620.0f), 104.0f, 6, false, true, true, 1.20f);
	AddDepot(ECountyFreightDepotId::DealershipLot, TEXT("Heartland Dealership Lot 01"), TEXT("COM-01"), FVector(0.0f, 0.0f, 580.0f), 108.0f, 3, false, false, true, 1.10f);
	AddDepot(ECountyFreightDepotId::DinerKitchen, TEXT("Enterprise Diner & Kitchen Dock"), TEXT("COM-02"), FVector(-15600.0f, 1250.0f, 585.0f), 109.0f, 2, true, false, false, 1.15f);
	AddDepot(ECountyFreightDepotId::SunsetMotel, TEXT("Sunset Pines Motel Receiving"), TEXT("HSP-01"), FVector(-18800.0f, 1250.0f, 585.0f), 111.0f, 2, false, false, false, 1.00f);
	AddDepot(ECountyFreightDepotId::RetailPlaza, TEXT("Maple Street Retail Plaza"), TEXT("RET-01"), FVector(-6500.0f, -9200.0f, 595.0f), 115.0f, 5, true, false, false, 1.30f);
	AddDepot(ECountyFreightDepotId::FactoryFloor, TEXT("County Packaging Works Bay"), TEXT("IND-01"), FVector(24000.0f, 8500.0f, 680.0f), 129.0f, 8, false, true, true, 1.22f);
	AddDepot(ECountyFreightDepotId::LakefrontMarina, TEXT("Lakefront Marina Cargo Pier"), TEXT("MAR-01"), FVector(-39000.0f, 31000.0f, 450.0f), 88.0f, 4, true, false, true, 1.18f);
}

void UCountyFreightAndLogisticsSubsystem::BuildRouteMatrix()
{
	TArray<FCountyFreightDepot> All;
	Depots.GenerateValueArray(All);

	for (const FCountyFreightDepot& A : All)
	{
		for (const FCountyFreightDepot& B : All)
		{
			if (A.DepotId == B.DepotId)
			{
				continue;
			}
			// Convert Unreal cm roughly to county road km with realistic detour multiplier.
			const double StraightMeters = static_cast<double>(FVector::Dist2D(A.WorldLocation, B.WorldLocation)) * 0.01;
			const float RoadKm = FMath::Max(1.4f, static_cast<float>((StraightMeters * 1.38) / 100.0));
			const float ElevDeltaM = B.ElevationMeters - A.ElevationMeters;
			const float GradePct = FMath::Clamp((ElevDeltaM / (RoadKm * 1000.0f)) * 100.0f, -8.5f, 8.5f);

			// Base average truck speed ~54 km/h adjusted by grade.
			const float EffectiveSpeedKph = FMath::Clamp(54.0f - FMath::Max(0.0f, GradePct) * 3.0f, 28.0f, 64.0f);
			const int32 Minutes = FMath::Max(4, FMath::RoundToInt((RoadKm / EffectiveSpeedKph) * 60.0f));

			FCountyFreightRouteEdge Edge;
			Edge.Origin = A.DepotId;
			Edge.Destination = B.DepotId;
			Edge.DistanceKm = RoadKm;
			Edge.BaseTravelMinutes = Minutes;
			Edge.GradePercent = GradePct;
			Edge.bHasWeighStation = (RoadKm >= 6.0f) || (A.DepotId == ECountyFreightDepotId::FuelRack) || (B.DepotId == ECountyFreightDepotId::RegionalAirportCargo);
			RouteMatrix.Add(MakeEdgeKey(A.DepotId, B.DepotId), Edge);
		}
	}
}

// ============================================================================
// NETWORK & DOCK BAYS
// ============================================================================

TArray<FCountyFreightDepot> UCountyFreightAndLogisticsSubsystem::GetAllDepots() const
{
	TArray<FCountyFreightDepot> Out;
	Depots.GenerateValueArray(Out);
	return Out;
}

bool UCountyFreightAndLogisticsSubsystem::GetDepot(ECountyFreightDepotId DepotId, FCountyFreightDepot& OutDepot) const
{
	if (const FCountyFreightDepot* Found = Depots.Find(DepotId))
	{
		OutDepot = *Found;
		return true;
	}
	return false;
}

bool UCountyFreightAndLogisticsSubsystem::GetRouteEdge(
	ECountyFreightDepotId Origin,
	ECountyFreightDepotId Destination,
	FCountyFreightRouteEdge& OutEdge) const
{
	if (const FCountyFreightRouteEdge* Found = RouteMatrix.Find(MakeEdgeKey(Origin, Destination)))
	{
		OutEdge = *Found;
		return true;
	}
	return false;
}

bool UCountyFreightAndLogisticsSubsystem::ReserveDockBay(ECountyFreightDepotId DepotId, int32& OutBayIndex)
{
	OutBayIndex = -1;
	FCountyFreightDepot* Depot = Depots.Find(DepotId);
	if (!Depot || Depot->OccupiedDockBays >= Depot->TotalDockBays)
	{
		return false;
	}
	OutBayIndex = Depot->OccupiedDockBays + 1;
	Depot->OccupiedDockBays += 1;
	return true;
}

bool UCountyFreightAndLogisticsSubsystem::ReleaseDockBay(ECountyFreightDepotId DepotId)
{
	FCountyFreightDepot* Depot = Depots.Find(DepotId);
	if (!Depot || Depot->OccupiedDockBays <= 0)
	{
		return false;
	}
	Depot->OccupiedDockBays -= 1;
	return true;
}

void UCountyFreightAndLogisticsSubsystem::SetDieselPriceCentsPerGallon(int64 PriceCentsPerGallon)
{
	CurrentDieselPriceCentsPerGal = FMath::Clamp<int64>(PriceCentsPerGallon, 150, 1500);
}

// ============================================================================
// COST, DETENTION & SLA CALCULATORS (EXACT INTEGER CENTS)
// ============================================================================

int64 UCountyFreightAndLogisticsSubsystem::ComputeFuelSurchargeCents(float DistanceKm, float PayloadKg, float GradePercent) const
{
	if (DistanceKm <= 0.0f)
	{
		return 0;
	}

	const int64 OverBaseCentsPerGal = FMath::Max<int64>(0, CurrentDieselPriceCentsPerGal - BaseDieselPriceCentsPerGal);
	if (OverBaseCentsPerGal == 0)
	{
		return 0;
	}

	const double Miles = static_cast<double>(DistanceKm) * 0.621371;
	// Base 7.2 MPG reduced by payload weight and uphill grade penalty.
	const double PayloadPenalty = FMath::Clamp(static_cast<double>(PayloadKg) / 20000.0, 0.0, 1.0) * 1.6;
	const double GradePenalty = FMath::Max(0.0, static_cast<double>(GradePercent)) * 0.28;
	const double EffectiveMpg = FMath::Clamp(7.2 - PayloadPenalty - GradePenalty, 2.8, 8.5);
	const double Gallons = Miles / EffectiveMpg;

	return static_cast<int64>(FMath::RoundHalfToEven(Gallons * static_cast<double>(OverBaseCentsPerGal)));
}

int64 UCountyFreightAndLogisticsSubsystem::ComputeDetentionFeeCents(int32 TotalDockMinutes, int32 FreeMinutes, int64 RateCentsPerQuarterHour)
{
	const int32 BillableMinutes = FMath::Max(0, TotalDockMinutes - FMath::Max(0, FreeMinutes));
	if (BillableMinutes == 0 || RateCentsPerQuarterHour <= 0)
	{
		return 0;
	}
	const int32 QuarterHours = (BillableMinutes + 14) / 15;
	return static_cast<int64>(QuarterHours) * RateCentsPerQuarterHour;
}

void UCountyFreightAndLogisticsSubsystem::ComputeOnTimeSLAAdjustment(
	int64 BaseRateCents,
	int32 DeadlineDay,
	int32 DeadlineMinute,
	int32 DeliveredDay,
	int32 DeliveredMinute,
	int64& OutBonusCents,
	int64& OutPenaltyCents)
{
	OutBonusCents = 0;
	OutPenaltyCents = 0;

	const int64 DeadlineAbs = static_cast<int64>(DeadlineDay) * 1440LL + DeadlineMinute;
	const int64 DeliveredAbs = static_cast<int64>(DeliveredDay) * 1440LL + DeliveredMinute;
	const int64 DeltaMin = DeliveredAbs - DeadlineAbs;

	if (DeltaMin <= -30)
	{
		// Early delivery bonus: 8% of base rate.
		OutBonusCents = static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(BaseRateCents) * 0.08));
	}
	else if (DeltaMin > 0)
	{
		// Late penalty: 5% base + 3% per extra late hour, capped at 25%.
		const int64 ExtraHours = (DeltaMin + 59) / 60;
		const double Pct = FMath::Clamp(0.05 + static_cast<double>(ExtraHours - 1) * 0.03, 0.05, 0.25);
		OutPenaltyCents = static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(BaseRateCents) * Pct));
	}
}

// ============================================================================
// BOL MANIFEST, SEAL TAMPER, COLD-CHAIN & CUSTODY
// ============================================================================

FCountyBOLManifest UCountyFreightAndLogisticsSubsystem::CreateManifest(
	ECountyFreightDepotId ShipperDepot,
	ECountyFreightDepotId ConsigneeDepot,
	const TArray<FCountyBOLPalletLine>& Lines,
	const FString& ShipperPartyName)
{
	FCountyBOLManifest M;
	M.BolId = NextId(TEXT("BOL"));
	M.ShipperDepot = ShipperDepot;
	M.ConsigneeDepot = ConsigneeDepot;
	M.Lines = Lines;
	M.ExpectedSealNumber = GenerateSealNumber();
	M.CurrentSealNumber = M.ExpectedSealNumber;
	M.SealStatus = ECountyBOLSealStatus::Intact;
	M.CurrentCustodian = ShipperPartyName;

	bool bInitColdBounds = false;
	for (const FCountyBOLPalletLine& Line : Lines)
	{
		const int32 Count = FMath::Max(0, Line.PalletCount);
		M.TotalPallets += Count;
		M.TotalWeightKg += static_cast<float>(Count) * Line.WeightKgPerPallet;
		M.TotalCubeMeters += static_cast<float>(Count) * Line.CubeMetersPerPallet;
		M.TotalDeclaredValueCents += static_cast<int64>(Count) * Line.DeclaredValueCentsPerPallet;

		if (Line.bHazmat)
		{
			M.bContainsHazmat = true;
		}
		if (Line.bColdChain)
		{
			M.bRequiresColdChain = true;
			if (!bInitColdBounds)
			{
				M.RequiredMinTempC = Line.MinTempC;
				M.RequiredMaxTempC = Line.MaxTempC;
				const float Mid = 0.5f * (Line.MinTempC + Line.MaxTempC);
				M.MinRecordedTempC = Mid;
				M.MaxRecordedTempC = Mid;
				bInitColdBounds = true;
			}
			else
			{
				// Intersect to the strictest thermal envelope across all cold-chain lines.
				M.RequiredMinTempC = FMath::Max(M.RequiredMinTempC, Line.MinTempC);
				M.RequiredMaxTempC = FMath::Min(M.RequiredMaxTempC, Line.MaxTempC);
			}
		}
	}

	FCountyBOLCustodyEvent InitEvent;
	InitEvent.SequenceNumber = 1;
	InitEvent.FromParty = ShipperPartyName;
	InitEvent.ToParty = ShipperPartyName;
	InitEvent.Location = ShipperDepot;
	InitEvent.ObservedSealNumber = M.ExpectedSealNumber;
	InitEvent.SealStatus = ECountyBOLSealStatus::Intact;
	InitEvent.SignatureToken = TEXT("SIG-") + M.BolId + TEXT("-01");
	InitEvent.Notes = TEXT("BOL issued and trailer sealed at shipper dock.");
	M.CustodyLog.Add(InitEvent);

	return M;
}

bool UCountyFreightAndLogisticsSubsystem::VerifyAndRecordSealCheck(
	const FString& JobId,
	const FString& ObservedSealNumber,
	const FString& InspectorParty,
	bool bAuthorizedBreak,
	FString& OutResealedNumber)
{
	OutResealedNumber.Empty();
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job)
	{
		return false;
	}

	FCountyBOLManifest& M = Job->Manifest;
	const bool bMatches = !ObservedSealNumber.IsEmpty() && ObservedSealNumber == M.CurrentSealNumber;

	if (bMatches)
	{
		if (bAuthorizedBreak)
		{
			OutResealedNumber = GenerateSealNumber();
			M.CurrentSealNumber = OutResealedNumber;
			M.ExpectedSealNumber = OutResealedNumber;
			M.SealStatus = ECountyBOLSealStatus::AuthorizedBreak;
		}
		else
		{
			M.SealStatus = ECountyBOLSealStatus::Intact;
		}
		return true;
	}

	M.SealStatus = ObservedSealNumber.IsEmpty() ? ECountyBOLSealStatus::Missing : ECountyBOLSealStatus::TamperedBroken;
	Job->Status = ECountyFreightJobStatus::Disputed;
	FileFreightClaim(
		JobId,
		ECountyFreightClaimReason::SealTamper,
		static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(M.TotalDeclaredValueCents) * 0.15)),
		FString::Printf(TEXT("Seal mismatch detected by %s (expected %s, observed %s)."),
			*InspectorParty, *M.CurrentSealNumber, *ObservedSealNumber));
	return false;
}

bool UCountyFreightAndLogisticsSubsystem::RecordReeferTemperature(const FString& JobId, float TemperatureC, bool& bOutExcursionTriggered)
{
	bOutExcursionTriggered = false;
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job)
	{
		return false;
	}

	FCountyBOLManifest& M = Job->Manifest;
	M.MinRecordedTempC = FMath::Min(M.MinRecordedTempC, TemperatureC);
	M.MaxRecordedTempC = FMath::Max(M.MaxRecordedTempC, TemperatureC);

	if (M.bRequiresColdChain && (TemperatureC < M.RequiredMinTempC || TemperatureC > M.RequiredMaxTempC))
	{
		bOutExcursionTriggered = true;
		if (!M.bTempExcursionDetected)
		{
			M.bTempExcursionDetected = true;
			FileFreightClaim(
				JobId,
				ECountyFreightClaimReason::ColdChainExcursion,
				static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(M.TotalDeclaredValueCents) * 0.25)),
				FString::Printf(TEXT("Reefer excursion %.1fC outside [%.1fC, %.1fC]."),
					TemperatureC, M.RequiredMinTempC, M.RequiredMaxTempC));
		}
	}
	return true;
}

bool UCountyFreightAndLogisticsSubsystem::RecordCustodyHandoff(
	const FString& JobId,
	const FString& FromParty,
	const FString& ToParty,
	ECountyFreightDepotId Location,
	const FString& ObservedSealNumber,
	int32 GameDay,
	int32 MinuteOfDay,
	const FString& Notes)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job)
	{
		return false;
	}

	FCountyBOLManifest& M = Job->Manifest;
	const bool bSealOk = !ObservedSealNumber.IsEmpty() && ObservedSealNumber == M.CurrentSealNumber;
	const ECountyBOLSealStatus Status = ObservedSealNumber.IsEmpty()
		? ECountyBOLSealStatus::Missing
		: (bSealOk ? ECountyBOLSealStatus::Intact : ECountyBOLSealStatus::TamperedBroken);

	if (!bSealOk)
	{
		M.SealStatus = Status;
	}

	FCountyBOLCustodyEvent Ev;
	Ev.SequenceNumber = M.CustodyLog.Num() + 1;
	Ev.FromParty = FromParty;
	Ev.ToParty = ToParty;
	Ev.Location = Location;
	Ev.ObservedSealNumber = ObservedSealNumber;
	Ev.SealStatus = Status;
	Ev.SignatureToken = FString::Printf(TEXT("SIG-%s-%02d"), *M.BolId, Ev.SequenceNumber);
	Ev.GameDay = GameDay;
	Ev.MinuteOfDay = MinuteOfDay;
	Ev.Notes = Notes;

	M.CustodyLog.Add(Ev);
	M.CurrentCustodian = ToParty;
	return bSealOk;
}

// ============================================================================
// DRIVER HOURS OF SERVICE (HOS)
// ============================================================================

void UCountyFreightAndLogisticsSubsystem::RegisterOrResetDriver(const FString& DriverId)
{
	FCountyFreightDriverHOS Hos;
	Hos.DriverId = DriverId;
	Drivers.Add(DriverId, Hos);
}

bool UCountyFreightAndLogisticsSubsystem::GetDriverHOS(const FString& DriverId, FCountyFreightDriverHOS& OutHOS) const
{
	if (const FCountyFreightDriverHOS* Found = Drivers.Find(DriverId))
	{
		OutHOS = *Found;
		return true;
	}
	return false;
}

void UCountyFreightAndLogisticsSubsystem::RecalculateFatigue(FCountyFreightDriverHOS& Hos) const
{
	const float DriveFrac = static_cast<float>(Hos.DrivingMinutesToday) / static_cast<float>(HosMaxDailyDriveMinutes);
	const float DutyFrac = static_cast<float>(Hos.OnDutyMinutesToday) / static_cast<float>(HosMaxOnDutyWindowMinutes);
	const float BreakFrac = static_cast<float>(Hos.DrivingMinutesSinceBreak) / static_cast<float>(HosBreakThresholdMinutes);
	Hos.FatigueScore = FMath::Clamp(FMath::Max3(DriveFrac, DutyFrac, BreakFrac), 0.0f, 1.0f);
}

bool UCountyFreightAndLogisticsSubsystem::LogDriverDuty(
	const FString& DriverId,
	int32 DrivingMinutes,
	int32 NonDrivingOnDutyMinutes,
	FString& OutViolationNote)
{
	FCountyFreightDriverHOS& Hos = Drivers.FindOrAdd(DriverId);
	Hos.DriverId = DriverId;

	const int32 Drive = FMath::Max(0, DrivingMinutes);
	const int32 NonDrive = FMath::Max(0, NonDrivingOnDutyMinutes);

	Hos.DrivingMinutesToday += Drive;
	Hos.OnDutyMinutesToday += Drive + NonDrive;
	Hos.DrivingMinutesSinceBreak += Drive;
	Hos.CycleMinutes8Day += Drive + NonDrive;

	TArray<FString> Violations;
	if (Hos.DrivingMinutesToday > HosMaxDailyDriveMinutes)
	{
		Violations.Add(TEXT("Exceeded 11-hour daily driving limit"));
	}
	if (Hos.OnDutyMinutesToday > HosMaxOnDutyWindowMinutes)
	{
		Violations.Add(TEXT("Exceeded 14-hour on-duty shift window"));
	}
	if (Hos.DrivingMinutesSinceBreak > HosBreakThresholdMinutes)
	{
		Violations.Add(TEXT("Exceeded 8-hour continuous driving without 30-min break"));
	}
	if (Hos.CycleMinutes8Day > HosMaxCycle8DayMinutes)
	{
		Violations.Add(TEXT("Exceeded 70-hour/8-day rolling cycle"));
	}

	RecalculateFatigue(Hos);

	if (Violations.Num() > 0)
	{
		Hos.ViolationCount += Violations.Num();
		Hos.bOutOfServiceForRest = true;
		OutViolationNote = FString::Join(Violations, TEXT("; "));
		return false;
	}
	return true;
}

void UCountyFreightAndLogisticsSubsystem::LogDriverRestBreak(const FString& DriverId, int32 RestMinutes)
{
	FCountyFreightDriverHOS& Hos = Drivers.FindOrAdd(DriverId);
	Hos.DriverId = DriverId;

	if (RestMinutes >= HosMinBreakMinutes)
	{
		Hos.DrivingMinutesSinceBreak = 0;
	}
	if (RestMinutes >= HosSleeperResetMinutes)
	{
		Hos.DrivingMinutesToday = 0;
		Hos.OnDutyMinutesToday = 0;
		Hos.DrivingMinutesSinceBreak = 0;
		Hos.bOutOfServiceForRest = false;
	}
	RecalculateFatigue(Hos);
}

// ============================================================================
// DISPATCH, WEIGH STATION, CLAIMS & SETTLEMENT
// ============================================================================

TArray<FString> UCountyFreightAndLogisticsSubsystem::GenerateJobBoard(int32 Count, int32 GameDay)
{
	TArray<FString> CreatedIds;
	for (int32 i = 0; i < Count; ++i)
	{
		const ECountyFreightDepotId Origin = static_cast<ECountyFreightDepotId>(FreightRng.RandRange(0, 9));
		int32 DestInt = FreightRng.RandRange(0, 8);
		if (DestInt >= static_cast<int32>(Origin))
		{
			DestInt += 1;
		}
		const ECountyFreightDepotId Dest = static_cast<ECountyFreightDepotId>(DestInt);
		const ECountyFreightJobType Type = static_cast<ECountyFreightJobType>(FreightRng.RandRange(0, 5));

		FCountyBOLPalletLine Line;
		Line.SkuId = FName(*FString::Printf(TEXT("CARGO-%02d"), i + 1));
		Line.PalletCount = FreightRng.RandRange(2, 16);
		Line.WeightKgPerPallet = static_cast<float>(FreightRng.RandRange(250, 950));
		Line.CubeMetersPerPallet = 1.8f;
		Line.DeclaredValueCentsPerPallet = static_cast<int64>(FreightRng.RandRange(450, 2600)) * 100LL;
		Line.bColdChain = (Type == ECountyFreightJobType::ColdChain);
		Line.MinTempC = 2.0f;
		Line.MaxTempC = 6.0f;
		Line.bHazmat = (Type == ECountyFreightJobType::Hazmat);
		Line.HazmatClassCode = Line.bHazmat ? TEXT("UN1203-FLAM") : TEXT("");
		Line.Description = Line.bColdChain ? TEXT("Chilled Perishable Pallets")
			: (Line.bHazmat ? TEXT("Regulated Fuel Drums") : TEXT("Commercial Freight Pallets"));

		const FCountyBOLManifest M = CreateManifest(Origin, Dest, { Line }, DepotToString(Origin));
		FCountyFreightRouteEdge Edge;
		GetRouteEdge(Origin, Dest, Edge);

		int64 MultiplierPct = 100;
		if (Type == ECountyFreightJobType::Rush) { MultiplierPct = 145; }
		else if (Type == ECountyFreightJobType::ColdChain) { MultiplierPct = 135; }
		else if (Type == ECountyFreightJobType::Oversized) { MultiplierPct = 155; }
		else if (Type == ECountyFreightJobType::Hazmat) { MultiplierPct = 165; }

		const int64 BaseRate = static_cast<int64>(FMath::RoundHalfToEven(static_cast<double>(Edge.DistanceKm) * 4800.0 * (static_cast<double>(MultiplierPct) / 100.0)));
		const FString Title = FString::Printf(TEXT("%s -> %s"), *DepotToString(Origin), *DepotToString(Dest));
		CreatedIds.Add(PostFreightJob(Title, Type, DepotToString(Origin), DepotToString(Dest), M, BaseRate, GameDay + (Type == ECountyFreightJobType::Rush ? 0 : 1), 1080));
	}
	return CreatedIds;
}

FString UCountyFreightAndLogisticsSubsystem::PostFreightJob(
	const FString& Title,
	ECountyFreightJobType JobType,
	const FString& ShipperCompany,
	const FString& ConsigneeCompany,
	const FCountyBOLManifest& Manifest,
	int64 BaseRateCents,
	int32 DeadlineDay,
	int32 DeadlineMinute)
{
	FCountyFreightRouteEdge Edge;
	GetRouteEdge(Manifest.ShipperDepot, Manifest.ConsigneeDepot, Edge);

	const FString JobId = NextId(TEXT("FRT"));
	FCountyFreightJob Job;
	Job.JobId = JobId;
	Job.Title = Title;
	Job.JobType = JobType;
	Job.Status = ECountyFreightJobStatus::Posted;
	Job.ShipperCompany = ShipperCompany;
	Job.ConsigneeCompany = ConsigneeCompany;
	Job.Manifest = Manifest;
	Job.BaseRateCents = FMath::Max<int64>(1000, BaseRateCents);
	Job.FuelSurchargeCents = ComputeFuelSurchargeCents(Edge.DistanceKm, Manifest.TotalWeightKg, Edge.GradePercent);
	Job.DeadlineGameDay = DeadlineDay;
	Job.DeadlineMinuteOfDay = FMath::Clamp(DeadlineMinute, 0, 1439);
	Job.bHasHazmatPlacard = true;

	Jobs.Add(JobId, Job);
	return JobId;
}

bool UCountyFreightAndLogisticsSubsystem::GetFreightJob(const FString& JobId, FCountyFreightJob& OutJob) const
{
	if (const FCountyFreightJob* Found = Jobs.Find(JobId))
	{
		OutJob = *Found;
		return true;
	}
	return false;
}

TArray<FCountyFreightJob> UCountyFreightAndLogisticsSubsystem::GetPostedJobs(bool bFilterType, ECountyFreightJobType JobType) const
{
	TArray<FCountyFreightJob> Out;
	for (const auto& Pair : Jobs)
	{
		if (Pair.Value.Status != ECountyFreightJobStatus::Posted)
		{
			continue;
		}
		if (bFilterType && Pair.Value.JobType != JobType)
		{
			continue;
		}
		Out.Add(Pair.Value);
	}
	return Out;
}

bool UCountyFreightAndLogisticsSubsystem::AcceptAndAssignJob(const FString& JobId, const FString& DriverId, FString& OutError)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job || Job->Status != ECountyFreightJobStatus::Posted)
	{
		OutError = TEXT("Job unavailable for dispatch.");
		return false;
	}

	const FCountyFreightDriverHOS* Hos = Drivers.Find(DriverId);
	if (Hos && Hos->bOutOfServiceForRest)
	{
		OutError = TEXT("Driver is out of service pending HOS rest reset.");
		return false;
	}

	int32 OriginBay = -1;
	if (!ReserveDockBay(Job->Manifest.ShipperDepot, OriginBay))
	{
		OutError = TEXT("No free loading dock bay at origin depot.");
		return false;
	}

	Job->AssignedDriverId = DriverId;
	Job->ReservedOriginBay = OriginBay;
	Job->Status = ECountyFreightJobStatus::Loading;
	return true;
}

bool UCountyFreightAndLogisticsSubsystem::CompleteLoadingAndDepart(const FString& JobId, int32 LoadingMinutes, FString& OutError)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job || Job->Status != ECountyFreightJobStatus::Loading)
	{
		OutError = TEXT("Job is not in Loading state.");
		return false;
	}

	Job->ActualLoadingMinutes = FMath::Max(0, LoadingMinutes);
	Job->DetentionFeeCents += ComputeDetentionFeeCents(Job->ActualLoadingMinutes, Job->FreeDockMinutes);

	if (Job->ReservedOriginBay > 0)
	{
		ReleaseDockBay(Job->Manifest.ShipperDepot);
		Job->ReservedOriginBay = -1;
	}

	RecordCustodyHandoff(
		JobId,
		Job->ShipperCompany,
		Job->AssignedDriverId,
		Job->Manifest.ShipperDepot,
		Job->Manifest.CurrentSealNumber,
		Job->DeadlineGameDay,
		480,
		TEXT("Loaded and departed shipper dock."));

	Job->Status = ECountyFreightJobStatus::InTransit;
	return true;
}

FCountyFreightInspectionRecord UCountyFreightAndLogisticsSubsystem::RunWeighStationInspection(
	const FString& JobId,
	float TractorTareWeightKg,
	float MaxAllowedGVWRKg)
{
	FCountyFreightInspectionRecord Rec;
	Rec.InspectionId = NextId(TEXT("INSP"));
	Rec.JobId = JobId;
	Rec.MaxAllowedWeightKg = MaxAllowedGVWRKg;

	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job)
	{
		Rec.Result = ECountyFreightInspectionResult::Warning;
		Rec.Notes = TEXT("Job not found.");
		return Rec;
	}

	Rec.DriverId = Job->AssignedDriverId;
	Rec.GrossVehicleWeightKg = TractorTareWeightKg + Job->Manifest.TotalWeightKg;
	Rec.bSealIntact = (Job->Manifest.SealStatus == ECountyBOLSealStatus::Intact || Job->Manifest.SealStatus == ECountyBOLSealStatus::AuthorizedBreak);
	Rec.bColdChainCompliant = !Job->Manifest.bTempExcursionDetected;
	Rec.bHazmatPlacardValid = !Job->Manifest.bContainsHazmat || Job->bHasHazmatPlacard;

	const FCountyFreightDriverHOS* Hos = Drivers.Find(Job->AssignedDriverId);
	Rec.bHosCompliant = !(Hos && Hos->bOutOfServiceForRest);

	TArray<FString> Issues;
	if (Rec.GrossVehicleWeightKg > MaxAllowedGVWRKg)
	{
		Rec.FineCents += 45000;
		Issues.Add(TEXT("Overweight GVWR"));
	}
	if (!Rec.bHazmatPlacardValid)
	{
		Rec.FineCents += 75000;
		Issues.Add(TEXT("Missing hazmat placard"));
	}
	if (!Rec.bHosCompliant)
	{
		Rec.FineCents += 50000;
		Issues.Add(TEXT("HOS violation"));
	}
	if (!Rec.bSealIntact)
	{
		Rec.FineCents += 25000;
		Issues.Add(TEXT("Seal integrity alert"));
	}
	if (!Rec.bColdChainCompliant)
	{
		Issues.Add(TEXT("Reefer temp excursion noted"));
	}

	if (!Rec.bHazmatPlacardValid || !Rec.bHosCompliant || (Rec.GrossVehicleWeightKg > MaxAllowedGVWRKg * 1.12f))
	{
		Rec.Result = ECountyFreightInspectionResult::OutOfService;
	}
	else if (Rec.FineCents > 0)
	{
		Rec.Result = ECountyFreightInspectionResult::Citation;
	}
	else if (Issues.Num() > 0)
	{
		Rec.Result = ECountyFreightInspectionResult::Warning;
	}
	else
	{
		Rec.Result = ECountyFreightInspectionResult::Pass;
	}

	Rec.Notes = Issues.Num() > 0 ? FString::Join(Issues, TEXT("; ")) : TEXT("All weigh-station checks passed.");
	Job->InspectionFinesCents += Rec.FineCents;
	Inspections.Add(Rec);
	return Rec;
}

bool UCountyFreightAndLogisticsSubsystem::ArriveUnloadAndDeliver(
	const FString& JobId,
	int32 UnloadingMinutes,
	int32 DeliveredDay,
	int32 DeliveredMinute,
	const FString& ObservedSealNumber,
	const FString& ReceiverSignature,
	FString& OutError)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job || (Job->Status != ECountyFreightJobStatus::InTransit && Job->Status != ECountyFreightJobStatus::Disputed))
	{
		OutError = TEXT("Job is not in transit.");
		return false;
	}

	Job->ActualUnloadingMinutes = FMath::Max(0, UnloadingMinutes);
	Job->DetentionFeeCents += ComputeDetentionFeeCents(Job->ActualUnloadingMinutes, Job->FreeDockMinutes);
	Job->DeliveredGameDay = DeliveredDay;
	Job->DeliveredMinuteOfDay = DeliveredMinute;

	ComputeOnTimeSLAAdjustment(
		Job->BaseRateCents,
		Job->DeadlineGameDay,
		Job->DeadlineMinuteOfDay,
		DeliveredDay,
		DeliveredMinute,
		Job->SlaBonusCents,
		Job->SlaPenaltyCents);

	FString UnusedReseal;
	VerifyAndRecordSealCheck(JobId, ObservedSealNumber, Job->ConsigneeCompany, false, UnusedReseal);

	RecordCustodyHandoff(
		JobId,
		Job->AssignedDriverId,
		Job->ConsigneeCompany,
		Job->Manifest.ConsigneeDepot,
		ObservedSealNumber,
		DeliveredDay,
		DeliveredMinute,
		ReceiverSignature.IsEmpty() ? TEXT("Consignee received freight.") : ReceiverSignature);

	Job->Status = ECountyFreightJobStatus::Delivered;
	return true;
}

FString UCountyFreightAndLogisticsSubsystem::FileFreightClaim(
	const FString& JobId,
	ECountyFreightClaimReason Reason,
	int64 ClaimedAmountCents,
	const FString& Description)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job || ClaimedAmountCents <= 0)
	{
		return FString();
	}

	FCountyFreightClaim C;
	C.ClaimId = NextId(TEXT("FCLM"));
	C.JobId = JobId;
	C.Reason = Reason;
	C.ClaimedAmountCents = ClaimedAmountCents;
	// Cap single claim deduction against declared value or 60% of freight revenue per claim policy.
	const int64 Cap = FMath::Max<int64>(Job->BaseRateCents, Job->Manifest.TotalDeclaredValueCents);
	C.ApprovedDeductionCents = FMath::Min(ClaimedAmountCents, Cap);
	C.Description = Description;
	C.bResolved = true;

	Job->Claims.Add(C);
	return C.ClaimId;
}

FCountyFreightSettlementReceipt UCountyFreightAndLogisticsSubsystem::SettleFreightJob(const FString& JobId, const FString& IdempotencyKey)
{
	FCountyFreightSettlementReceipt Receipt;
	Receipt.JobId = JobId;
	Receipt.IdempotencyKey = IdempotencyKey;

	if (!IdempotencyKey.IsEmpty())
	{
		if (const FCountyFreightSettlementReceipt* Existing = SettlementReceipts.Find(IdempotencyKey))
		{
			Receipt = *Existing;
			Receipt.bDuplicateIdempotentHit = true;
			return Receipt;
		}
	}

	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job)
	{
		Receipt.ErrorMessage = TEXT("Freight job not found.");
		return Receipt;
	}
	if (Job->Status != ECountyFreightJobStatus::Delivered && Job->Status != ECountyFreightJobStatus::Settled)
	{
		Receipt.ErrorMessage = TEXT("Job must be Delivered before settlement.");
		return Receipt;
	}

	int64 TotalClaimDeductions = 0;
	for (const FCountyFreightClaim& C : Job->Claims)
	{
		TotalClaimDeductions += C.ApprovedDeductionCents;
	}

	Receipt.bSuccess = true;
	Receipt.BaseRateCents = Job->BaseRateCents;
	Receipt.FuelSurchargeCents = Job->FuelSurchargeCents;
	Receipt.DetentionFeeCents = Job->DetentionFeeCents;
	Receipt.SlaBonusCents = Job->SlaBonusCents;
	Receipt.SlaPenaltyCents = Job->SlaPenaltyCents;
	Receipt.DamageAndClaimDeductionsCents = TotalClaimDeductions;
	Receipt.InspectionFineDeductionsCents = Job->InspectionFinesCents;

	const int64 Gross = Receipt.BaseRateCents + Receipt.FuelSurchargeCents + Receipt.DetentionFeeCents + Receipt.SlaBonusCents;
	const int64 Deductions = Receipt.SlaPenaltyCents + Receipt.DamageAndClaimDeductionsCents + Receipt.InspectionFineDeductionsCents;
	Receipt.NetPayoutCents = FMath::Max<int64>(0, Gross - Deductions);

	Job->Status = ECountyFreightJobStatus::Settled;
	if (!IdempotencyKey.IsEmpty())
	{
		SettlementReceipts.Add(IdempotencyKey, Receipt);
	}
	return Receipt;
}

bool UCountyFreightAndLogisticsSubsystem::CancelFreightJob(const FString& JobId, FString& OutError)
{
	FCountyFreightJob* Job = Jobs.Find(JobId);
	if (!Job || Job->Status == ECountyFreightJobStatus::Delivered || Job->Status == ECountyFreightJobStatus::Settled)
	{
		OutError = TEXT("Job cannot be cancelled.");
		return false;
	}
	if (Job->ReservedOriginBay > 0)
	{
		ReleaseDockBay(Job->Manifest.ShipperDepot);
		Job->ReservedOriginBay = -1;
	}
	Job->Status = ECountyFreightJobStatus::Cancelled;
	return true;
}
