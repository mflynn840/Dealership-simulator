// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CountyVehicleCustomizationAndTuning.generated.h"

/** Automotive paint surface finish category. */
UENUM(BlueprintType)
enum class ECountyVehModPaintFinish : uint8
{
	Solid UMETA(DisplayName = "Solid Gloss"),
	Metallic UMETA(DisplayName = "Metallic"),
	Pearlescent UMETA(DisplayName = "Pearlescent"),
	Matte UMETA(DisplayName = "Matte"),
	Satin UMETA(DisplayName = "Satin"),
	Chrome UMETA(DisplayName = "Chrome"),
	TwoTone UMETA(DisplayName = "Two-Tone")
};

/** Wheel rim style catalog (12 curated designs). */
UENUM(BlueprintType)
enum class ECountyVehModRimStyle : uint8
{
	Steelie UMETA(DisplayName = "Utility Steelie"),
	FiveSpokeClassic UMETA(DisplayName = "5-Spoke Classic"),
	MultiSpokeMesh UMETA(DisplayName = "Multi-Spoke Mesh"),
	SplitTenSpoke UMETA(DisplayName = "Split 10-Spoke"),
	DeepDishRetro UMETA(DisplayName = "Deep-Dish Retro"),
	ForgedTrack UMETA(DisplayName = "Forged Track"),
	AeroTurbine UMETA(DisplayName = "Aero Turbine"),
	OffroadBeadlock UMETA(DisplayName = "Offroad Beadlock"),
	ChromeLuxury UMETA(DisplayName = "Chrome Luxury"),
	RallyBronze UMETA(DisplayName = "Rally Bronze"),
	CarbonBlade UMETA(DisplayName = "Carbon Aero Blade"),
	HeavyDutyDually UMETA(DisplayName = "Heavy-Duty Dually")
};

/** Rear spoiler / aerodynamic body package. */
UENUM(BlueprintType)
enum class ECountyVehModAeroStyle : uint8
{
	None UMETA(DisplayName = "None / Factory"),
	LipSpoiler UMETA(DisplayName = "Trunk Lip Spoiler"),
	Ducktail UMETA(DisplayName = "Ducktail Spoiler"),
	StreetWing UMETA(DisplayName = "Street Wing"),
	GTWing UMETA(DisplayName = "GT Race Wing"),
	ActiveAero UMETA(DisplayName = "Active Aero Wing"),
	RoofRack UMETA(DisplayName = "Utility Roof Rack")
};

/** Exhaust system tuning kit. */
UENUM(BlueprintType)
enum class ECountyVehModExhaustStyle : uint8
{
	Stock UMETA(DisplayName = "Stock Quiet"),
	AxleBack UMETA(DisplayName = "Axle-Back Sport"),
	CatBack UMETA(DisplayName = "Cat-Back Performance"),
	DualPerformance UMETA(DisplayName = "Dual Flow Performance"),
	TitaniumTrack UMETA(DisplayName = "Titanium Track"),
	StraightPipe UMETA(DisplayName = "Straight Pipe"),
	EVSilent UMETA(DisplayName = "EV Silent")
};

/** Suspension configuration preset. */
UENUM(BlueprintType)
enum class ECountyVehModSuspensionPreset : uint8
{
	Comfort UMETA(DisplayName = "Comfort Touring"),
	Stock UMETA(DisplayName = "Factory Stock"),
	LoweringSprings UMETA(DisplayName = "Lowering Springs"),
	CoiloverTrack UMETA(DisplayName = "Track Coilovers"),
	OffroadLift UMETA(DisplayName = "Offroad Lift Kit")
};

/** Engine ECU / forced-induction tuning package. */
UENUM(BlueprintType)
enum class ECountyVehModEngineTune : uint8
{
	Stock UMETA(DisplayName = "Factory Stock"),
	Eco UMETA(DisplayName = "Eco Efficiency"),
	Street UMETA(DisplayName = "Stage 1 Street"),
	Sport UMETA(DisplayName = "Stage 2 Sport"),
	Track UMETA(DisplayName = "Stage 3 Track"),
	Turbo UMETA(DisplayName = "Turbocharger Kit"),
	Supercharger UMETA(DisplayName = "Supercharger Kit")
};

/** Braking package upgrade level. */
UENUM(BlueprintType)
enum class ECountyVehModBrakeKit : uint8
{
	Stock UMETA(DisplayName = "Factory Cast Iron"),
	CeramicStreet UMETA(DisplayName = "Ceramic Street"),
	SlottedSport UMETA(DisplayName = "Slotted Sport"),
	BigBrakeKit UMETA(DisplayName = "6-Piston Big Brake Kit"),
	CarbonCeramic UMETA(DisplayName = "Carbon-Ceramic Track")
};

/** Tire compound category. */
UENUM(BlueprintType)
enum class ECountyVehModTireCompound : uint8
{
	AllSeason UMETA(DisplayName = "All-Season"),
	Summer UMETA(DisplayName = "Summer Performance"),
	Winter UMETA(DisplayName = "Winter Snow"),
	OffRoad UMETA(DisplayName = "All-Terrain / Off-Road"),
	Slick UMETA(DisplayName = "Track Slick")
};

/** Custom horn sound preset. */
UENUM(BlueprintType)
enum class ECountyVehModHornStyle : uint8
{
	Standard UMETA(DisplayName = "Standard Dual"),
	CompactBeep UMETA(DisplayName = "Compact City Beep"),
	DualToneEuro UMETA(DisplayName = "Dual-Tone Euro"),
	MuscleClassic UMETA(DisplayName = "Classic Muscle"),
	AirHorn UMETA(DisplayName = "Pneumatic Air Horn"),
	TrainHorn UMETA(DisplayName = "Locomotive Train Horn"),
	MusicalChime UMETA(DisplayName = "Musical Chime")
};

/** Vehicle title legality brand impacting resale and financing. */
UENUM(BlueprintType)
enum class ECountyVehFinanceTitleStatus : uint8
{
	Clean UMETA(DisplayName = "Clean Title"),
	LienActive UMETA(DisplayName = "Lien Active"),
	Rebuilt UMETA(DisplayName = "Rebuilt Title"),
	Salvage UMETA(DisplayName = "Salvage Title")
};

/** Credit score rate tier for dealership financing. */
UENUM(BlueprintType)
enum class ECountyVehFinanceCreditTier : uint8
{
	SuperPrime UMETA(DisplayName = "Super Prime (780+)"),
	Prime UMETA(DisplayName = "Prime (720-779)"),
	NearPrime UMETA(DisplayName = "Near Prime (660-719)"),
	Subprime UMETA(DisplayName = "Subprime (580-659)"),
	DeepSubprime UMETA(DisplayName = "Deep Subprime (<580)")
};

/** Wholesale auction lot lifecycle status. */
UENUM(BlueprintType)
enum class ECountyVehFinanceAuctionStatus : uint8
{
	Pending UMETA(DisplayName = "Pending"),
	Active UMETA(DisplayName = "Active"),
	Sold UMETA(DisplayName = "Sold"),
	PassedNoReserve UMETA(DisplayName = "Passed (Reserve Not Met)"),
	Cancelled UMETA(DisplayName = "Cancelled")
};

/** Factory palette entry with PBR color values and finish upcharge. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModPaintSwatch
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FString Code;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FString HexCode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FLinearColor LinearColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	ECountyVehModPaintFinish DefaultFinish = ECountyVehModPaintFinish::Metallic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	int64 UpchargeCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	bool bPremiumEdition = false;
};

/** Resolved PBR shader parameters for rendering a paint job. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModPaintShaderParams
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	FLinearColor PrimaryColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	FLinearColor SecondaryColor = FLinearColor::Black;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	float Metallic = 0.25f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	float Roughness = 0.22f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	float ClearCoat = 0.85f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	float ClearCoatRoughness = 0.08f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	float PearlescentShift = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Paint")
	bool bTwoToneActive = false;
};

/** Complete cosmetic and mechanical modification loadout on a vehicle. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModLoadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	ECountyVehModPaintFinish PaintFinish = ECountyVehModPaintFinish::Metallic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FLinearColor PrimaryPaintColor = FLinearColor(0.18f, 0.28f, 0.44f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FLinearColor SecondaryPaintColor = FLinearColor(0.08f, 0.09f, 0.11f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClearCoatIntensity = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Paint")
	FString PaintPaletteCode = TEXT("EC-001");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Wheels")
	ECountyVehModRimStyle RimStyle = ECountyVehModRimStyle::FiveSpokeClassic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Wheels", meta = (ClampMin = "15", ClampMax = "22"))
	int32 RimDiameterInches = 17;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Wheels", meta = (ClampMin = "6.5", ClampMax = "12.5"))
	float RimWidthInches = 8.0f;

	/** Window tint darkness percentage (0 = crystal clear, 70 = heavy dark limo tint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Cosmetic", meta = (ClampMin = "0.0", ClampMax = "70.0"))
	float WindowTintPercent = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Aero")
	ECountyVehModAeroStyle AeroStyle = ECountyVehModAeroStyle::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Exhaust")
	ECountyVehModExhaustStyle ExhaustStyle = ECountyVehModExhaustStyle::Stock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Suspension")
	ECountyVehModSuspensionPreset SuspensionPreset = ECountyVehModSuspensionPreset::Stock;

	/** Ride height offset from stock in centimeters (-6.0 slammed to +10.0 lifted). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Suspension", meta = (ClampMin = "-6.0", ClampMax = "10.0"))
	float RideHeightDeltaCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Suspension", meta = (ClampMin = "0.7", ClampMax = "2.0"))
	float SpringRateMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Suspension", meta = (ClampMin = "0.7", ClampMax = "2.0"))
	float DamperRateMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Performance")
	ECountyVehModEngineTune EngineTune = ECountyVehModEngineTune::Stock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Performance")
	ECountyVehModBrakeKit BrakeKit = ECountyVehModBrakeKit::Stock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Performance")
	ECountyVehModTireCompound TireCompound = ECountyVehModTireCompound::AllSeason;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Cosmetic")
	ECountyVehModHornStyle HornStyle = ECountyVehModHornStyle::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Cosmetic")
	FString LicensePlateText = TEXT("CNTY 01");
};

/** Baseline factory specs passed into the derived performance delta calculator. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModBaseSpecs
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	int32 BaseHorsepower = 220;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	int32 BaseTorqueNm = 320;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseCurbWeightKg = 1520.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseDragCoefficient = 0.30f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float FrontalAreaSqM = 2.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseMpgCombined = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseTopSpeedKmh = 215.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseBraking100To0M = 39.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float BaseLateralG = 0.86f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	float DrivetrainTractionBonus = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	bool bIsElectric = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mod|Base")
	int64 BaseMsrpCents = 2950000;
};

/** Output summary of derived performance, audio, legality, and resale metrics. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModPerformanceReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int32 EffectiveHorsepower = 220;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int32 EffectiveTorqueNm = 320;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EffectiveCurbWeightKg = 1520.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float PeakBoostPsi = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float ZeroTo60MphSec = 6.8f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float ZeroTo100KmhSec = 7.1f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float QuarterMileSec = 15.1f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EstimatedTopSpeedKmh = 215.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EstimatedMpgCombined = 28.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EstimatedLitersPer100Km = 8.4f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float Braking100To0M = 39.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float LateralG = 0.86f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float DownforceAt100KmhN = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EffectiveDragCoefficient = 0.30f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float BrakeFadeThresholdBonusC = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float TireGripDry = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float TireGripWet = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float TireGripSnow = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float TireGripOffroad = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float ReliabilityMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float ExhaustPitchMultiplier = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float ExhaustGainDb = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	float EstimatedNoiseDb = 72.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bStreetLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bWindowTintLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bExhaustNoiseLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bTiresStreetLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bSuspensionHeightLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bEmissionsLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	bool bHornStreetLegal = true;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	TArray<FString> LegalViolations;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int64 TotalPartsCostCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int64 TotalInstallLaborCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int64 TotalModValueCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Report")
	int64 RetainedResaleModValueCents = 0;
};

/** License plate validation outcome. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehModPlateValidation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Plate")
	bool bIsValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Plate")
	FString NormalizedPlate;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Plate")
	FString RejectionReason;

	UPROPERTY(BlueprintReadOnly, Category = "Mod|Plate")
	int64 FeeCents = 0;
};

/** Inputs to dealership appraisal & trade-in valuation. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceAppraisalInput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	int64 OriginalMsrpCents = 3200000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal", meta = (ClampMin = "0.0", ClampMax = "40.0"))
	float AgeYears = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal", meta = (ClampMin = "0.0"))
	float OdometerKm = 48000.0f;

	/** Condition in basis points (10000 = showroom mint, 5000 = heavily worn). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal", meta = (ClampMin = "0", ClampMax = "10000"))
	int32 ConditionBps = 8800;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	int32 ReportedAccidentCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	bool bCompleteServiceHistory = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	ECountyVehFinanceTitleStatus TitleStatus = ECountyVehFinanceTitleStatus::Clean;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	int64 InstalledModCostCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	bool bHasIllegalMods = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	float MarketDemandMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	int64 OutstandingLoanPayoffCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Appraisal")
	int32 SalesTaxRateBps = 750;
};

/** Itemized dealership appraisal and trade-in offer in integer cents. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceAppraisalResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 RetailMarketValueCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 PrivatePartyValueCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 TradeInOfferCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 WholesaleFloorCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 ReconditioningDeductionCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 ModValueAddedCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 NetTradeInEquityCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Appraisal")
	int64 EstimatedTaxCreditSavingsCents = 0;
};

/** Single monthly row in a loan amortization schedule (integer cents). */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinancePaymentRow
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int32 MonthIndex = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 StartingBalanceCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 PaymentCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 PrincipalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 InterestCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 EndingBalanceCents = 0;
};

/** Financing request parameters. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceLoanRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int64 VehiclePriceCents = 3000000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int64 DownPaymentCents = 500000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int64 TradeInNetEquityCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int64 TradeInTaxCreditCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int32 SalesTaxRateBps = 750;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int64 DocFeeCents = 49500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan", meta = (ClampMin = "300", ClampMax = "850"))
	int32 CreditScore = 710;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan", meta = (ClampMin = "12", ClampMax = "84"))
	int32 TermMonths = 60;

	/** Optional APR override in basis points (0 = use credit-score tier table). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	int32 OverrideAprBps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Loan")
	bool bIsUsedVehicle = false;
};

/** Complete financing quote with exact monthly amortization schedule. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceLoanQuote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	bool bApproved = false;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	FString StatusReason;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	ECountyVehFinanceCreditTier CreditTier = ECountyVehFinanceCreditTier::Prime;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int32 AprBps = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int32 TermMonths = 60;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 SalesTaxCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 TotalOutTheDoorCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 AmountFinancedCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 MonthlyPaymentCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 TotalInterestCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 TotalOfPaymentsCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	float LoanToValueRatio = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	TArray<FCountyVehFinancePaymentRow> AmortizationSchedule;
};

/** Early payoff calculation result in integer cents. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinancePayoffQuote
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int32 PaymentsCompleted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 RemainingPrincipalCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 AccruedInterestCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 PrepaymentFeeCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 TotalPayoffCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Loan")
	int64 InterestSavedCents = 0;
};

/** Bid record placed in a wholesale dealership auction. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceAuctionBid
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	FString BidderId;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 BidAmountCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 MaxProxyBidCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	float TimestampSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	bool bIsBuyNow = false;
};

/** Live wholesale auction lot state machine. */
USTRUCT(BlueprintType)
struct TP_VEHICLEADV_API FCountyVehFinanceAuctionLot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	FString LotId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	FString VehicleTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	ECountyVehFinanceAuctionStatus Status = ECountyVehFinanceAuctionStatus::Pending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	int64 StartingBidCents = 500000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	int64 ReservePriceCents = 1200000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	int64 BuyNowPriceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	int64 MinIncrementCents = 25000;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 CurrentBidCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	FString HighBidderId;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 HighBidderProxyMaxCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	float RemainingSeconds = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	float SoftCloseThresholdSeconds = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Finance|Auction")
	float SoftCloseExtensionSeconds = 20.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	float ElapsedSeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 BuyerFeeCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 SellerFeeCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	int64 SellerNetProceedsCents = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Finance|Auction")
	TArray<FCountyVehFinanceAuctionBid> BidHistory;
};

/**
 * Stateless Blueprint/C++ library housing curated paint palettes, customization legality rules,
 * derived performance delta calculations, dealership appraisals, exact integer-cents financing
 * amortization, and wholesale auction bidding mechanics.
 */
UCLASS()
class TP_VEHICLEADV_API UCountyVehicleCustomizationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns the curated 34-color factory paint palette with hex codes and linear values. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static TArray<FCountyVehModPaintSwatch> GetFactoryPaintPalette();

	/** Looks up a swatch by palette code (e.g. "EC-001"). Returns false if missing. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static bool FindPaintSwatchByCode(const FString& Code, FCountyVehModPaintSwatch& OutSwatch);

	/** Resolves PBR material shader parameters for a paint finish and color combination. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static FCountyVehModPaintShaderParams ComputePaintShaderParams(
		ECountyVehModPaintFinish Finish,
		const FLinearColor& PrimaryColor,
		const FLinearColor& SecondaryColor,
		float ClearCoatIntensity);

	/** Converts an sRGB hex string ("#RRGGBB" or "RRGGBB") into a linear FLinearColor. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static FLinearColor HexToLinearColor(const FString& HexCode);

	/** Validates a custom license plate against length, allowed charset, profanity, and reserved prefixes. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static FCountyVehModPlateValidation ValidateLicensePlate(const FString& RawPlate);

	/** Computes derived performance, aero, tire grip, audio, legality flags, mod value, and resale retention. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static FCountyVehModPerformanceReport ComputePerformanceReport(
		const FCountyVehModBaseSpecs& BaseSpecs,
		const FCountyVehModLoadout& Loadout,
		float LegalMaxTintPercent = 35.0f,
		float LegalMaxExhaustDb = 95.0f);

	/** Computes depreciated resale value in cents given age, mileage, condition, and mod value. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static int64 ComputeResaleDepreciationCents(
		int64 BaseMsrpCents,
		float AgeYears,
		float OdometerKm,
		int32 ConditionBps,
		int64 ModCostCents,
		bool bHasIllegalMods);

	/** Computes full dealership retail, private-party, trade-in, and wholesale appraisal in cents. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static FCountyVehFinanceAppraisalResult AppraiseVehicle(const FCountyVehFinanceAppraisalInput& Input);

	/** Maps a credit score (300..850) to its lending tier. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static ECountyVehFinanceCreditTier GetCreditTierForScore(int32 CreditScore);

	/** Returns baseline APR in basis points (e.g. 549 = 5.49%) for a credit score and vehicle age flag. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static int32 GetBaselineAprBps(int32 CreditScore, bool bIsUsedVehicle);

	/** Builds an exact integer-cents financing quote and full month-by-month amortization schedule. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static FCountyVehFinanceLoanQuote CalculateLoanQuote(const FCountyVehFinanceLoanRequest& Request);

	/** Computes early payoff amount including optional prepayment penalty and saved future interest. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Finance")
	static FCountyVehFinancePayoffQuote CalculateEarlyPayoff(
		const FCountyVehFinanceLoanQuote& Quote,
		int32 PaymentsCompleted,
		int32 DaysSinceLastPayment,
		int32 PrepaymentPenaltyBps = 0);

	/** Computes wholesale auction buyer fee schedule in integer cents based on hammer price. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Auction")
	static int64 ComputeAuctionBuyerFeeCents(int64 HammerPriceCents);

	/** Computes wholesale auction seller fee in integer cents based on hammer price. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Auction")
	static int64 ComputeAuctionSellerFeeCents(int64 HammerPriceCents);

	/** Starts a pending auction lot. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Auction")
	static void StartAuctionLot(FCountyVehFinanceAuctionLot& Lot);

	/** Places a bid (with optional proxy max bid) and applies soft-close extension rules. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Auction")
	static bool PlaceAuctionBid(
		FCountyVehFinanceAuctionLot& Lot,
		const FString& BidderId,
		int64 BidAmountCents,
		int64 MaxProxyBidCents,
		FString& OutReason);

	/** Executes an immediate Buy-Now purchase if enabled and available. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Auction")
	static bool ExecuteAuctionBuyNow(
		FCountyVehFinanceAuctionLot& Lot,
		const FString& BidderId,
		FString& OutReason);

	/** Advances auction countdown clock and automatically resolves when expired. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Auction")
	static void TickAuctionLot(FCountyVehFinanceAuctionLot& Lot, float DeltaSeconds);

	/** Finalizes an auction lot computing buyer/seller fees and net proceeds. */
	UFUNCTION(BlueprintCallable, Category = "Vehicle|Auction")
	static void ResolveAuctionLot(FCountyVehFinanceAuctionLot& Lot);

	/** Display name helper for rim styles. */
	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	static FString GetRimStyleDisplayName(ECountyVehModRimStyle Style);
};

/**
 * Actor component storing a vehicle's active customization loadout and exposing derived
 * performance/legality reports and paint shader parameters for Blueprint/Material binding.
 */
UCLASS(ClassGroup = (CountyVehicle), meta = (BlueprintSpawnableComponent))
class TP_VEHICLEADV_API UCountyVehicleCustomizationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyVehicleCustomizationComponent();

	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	const FCountyVehModLoadout& GetLoadout() const { return Loadout; }

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Customization")
	void SetLoadout(const FCountyVehModLoadout& NewLoadout);

	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	const FCountyVehModBaseSpecs& GetBaseSpecs() const { return BaseSpecs; }

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Customization")
	void SetBaseSpecs(const FCountyVehModBaseSpecs& NewSpecs);

	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	const FCountyVehModPerformanceReport& GetCachedReport() const { return CachedReport; }

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Customization")
	FCountyVehModPerformanceReport RebuildPerformanceReport();

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Customization")
	bool ApplyPaintByPaletteCode(const FString& Code);

	UFUNCTION(BlueprintCallable, Category = "Vehicle|Customization")
	FCountyVehModPlateValidation TrySetLicensePlate(const FString& RawPlate);

	UFUNCTION(BlueprintPure, Category = "Vehicle|Customization")
	FCountyVehModPaintShaderParams GetActivePaintShaderParams() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Customization")
	float LegalMaxTintPercent = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Customization")
	float LegalMaxExhaustDb = 95.0f;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Customization")
	FCountyVehModBaseSpecs BaseSpecs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle|Customization")
	FCountyVehModLoadout Loadout;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle|Customization")
	FCountyVehModPerformanceReport CachedReport;
};
