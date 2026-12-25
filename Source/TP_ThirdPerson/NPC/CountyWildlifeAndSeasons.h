// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyWildlifeAndSeasons.generated.h"

/** Four meteorological seasons driving almanac, snow, foliage, farming GDD, and wildlife cycles. */
UENUM(BlueprintType)
enum class ECountySeason : uint8
{
	Spring UMETA(DisplayName="Spring"),
	Summer UMETA(DisplayName="Summer"),
	Autumn UMETA(DisplayName="Autumn"),
	Winter UMETA(DisplayName="Winter")
};

/** Advisory and hazard alerts derived from temperature, snow, pollen, and rainfall deficit. */
UENUM(BlueprintType)
enum class ECountyWeatherAlert : uint8
{
	None UMETA(DisplayName="None"),
	FrostAdvisory UMETA(DisplayName="Frost Advisory"),
	HardFreeze UMETA(DisplayName="Hard Freeze"),
	HeatAdvisory UMETA(DisplayName="Heat Advisory"),
	ExtremeHeatwave UMETA(DisplayName="Extreme Heatwave"),
	HighPollenAlert UMETA(DisplayName="High Pollen Alert"),
	HeavySnowAdvisory UMETA(DisplayName="Heavy Snow Advisory"),
	IceWarning UMETA(DisplayName="Ice Warning"),
	DroughtWatch UMETA(DisplayName="Drought Watch")
};

/** Synodic lunar phase used for nighttime ambience and moonrise almanac cues. */
UENUM(BlueprintType)
enum class ECountyMoonPhase : uint8
{
	NewMoon UMETA(DisplayName="New Moon"),
	WaxingCrescent UMETA(DisplayName="Waxing Crescent"),
	FirstQuarter UMETA(DisplayName="First Quarter"),
	WaxingGibbous UMETA(DisplayName="Waxing Gibbous"),
	FullMoon UMETA(DisplayName="Full Moon"),
	WaningGibbous UMETA(DisplayName="Waning Gibbous"),
	LastQuarter UMETA(DisplayName="Last Quarter"),
	WaningCrescent UMETA(DisplayName="Waning Crescent")
};

/** All 12 county wildlife species cataloged across land, sky, and water habitats. */
UENUM(BlueprintType)
enum class ECountyWildlifeSpecies : uint8
{
	Deer UMETA(DisplayName="White-Tailed Deer"),
	Elk UMETA(DisplayName="Rocky Mountain Elk"),
	RedFox UMETA(DisplayName="Red Fox"),
	Rabbit UMETA(DisplayName="Eastern Cottontail"),
	WildTurkey UMETA(DisplayName="Wild Turkey"),
	BaldEagle UMETA(DisplayName="Bald Eagle"),
	Hawk UMETA(DisplayName="Red-Tailed Hawk"),
	MallardDuck UMETA(DisplayName="Mallard Duck"),
	Coyote UMETA(DisplayName="Coyote"),
	BlackBear UMETA(DisplayName="Black Bear"),
	Bass UMETA(DisplayName="Largemouth Bass"),
	Trout UMETA(DisplayName="Rainbow Trout")
};

/** Taxonomic class for ecosystem filtering and rendering dispatch. */
UENUM(BlueprintType)
enum class ECountyWildlifeClass : uint8
{
	Mammal UMETA(DisplayName="Mammal"),
	Bird UMETA(DisplayName="Bird"),
	Fish UMETA(DisplayName="Fish")
};

/** Trophic role used for predator-prey balance calculations. */
UENUM(BlueprintType)
enum class ECountyWildlifeDiet : uint8
{
	Herbivore UMETA(DisplayName="Herbivore"),
	Carnivore UMETA(DisplayName="Carnivore"),
	Omnivore UMETA(DisplayName="Omnivore"),
	Piscivore UMETA(DisplayName="Piscivore")
};

/** Biome habitat type preferred by a species or herd group. */
UENUM(BlueprintType)
enum class ECountyWildlifeHabitat : uint8
{
	Forest UMETA(DisplayName="Forest"),
	Meadow UMETA(DisplayName="Meadow"),
	Wetland UMETA(DisplayName="Wetland"),
	Lakefront UMETA(DisplayName="Lakefront"),
	RiverStream UMETA(DisplayName="River Stream"),
	FarmlandEdge UMETA(DisplayName="Farmland Edge"),
	RidgeLine UMETA(DisplayName="Ridge Line"),
	SuburbanFringe UMETA(DisplayName="Suburban Fringe")
};

/** Behavioral state machine for wildlife herds, flocks, packs, and fish schools. */
UENUM(BlueprintType)
enum class ECountyHerdBehaviorState : uint8
{
	Grazing UMETA(DisplayName="Grazing"),
	Drinking UMETA(DisplayName="Drinking"),
	Bedding UMETA(DisplayName="Bedding"),
	Foraging UMETA(DisplayName="Foraging"),
	Traveling UMETA(DisplayName="Traveling"),
	Alert UMETA(DisplayName="Alert"),
	SpookedFleeing UMETA(DisplayName="Spooked / Fleeing"),
	Rutting UMETA(DisplayName="Rutting"),
	Migrating UMETA(DisplayName="Migrating"),
	Hunting UMETA(DisplayName="Hunting"),
	Swimming UMETA(DisplayName="Swimming")
};

/** Legal designation governing hunting and fishing inside a county zone. */
UENUM(BlueprintType)
enum class ECountyHuntingZoneType : uint8
{
	ProhibitedUrban UMETA(DisplayName="Prohibited (Urban)"),
	WildlifeSanctuary UMETA(DisplayName="Wildlife Sanctuary"),
	GeneralHunting UMETA(DisplayName="General Hunting"),
	BowOnlyHunting UMETA(DisplayName="Bow-Only Hunting"),
	CatchAndReleaseFishing UMETA(DisplayName="Catch & Release Fishing"),
	GeneralFishing UMETA(DisplayName="General Fishing"),
	ClosedSeason UMETA(DisplayName="Closed Season")
};

/** Region tags used by wildlife herds, sighting logs, and seasonal zone rules. */
UENUM(BlueprintType)
enum class ECountySeasonRegion : uint8
{
	Civic UMETA(DisplayName="Civic"),
	MainStreet UMETA(DisplayName="Main Street"),
	Residential UMETA(DisplayName="Residential"),
	Industrial UMETA(DisplayName="Industrial"),
	Roadside UMETA(DisplayName="Roadside"),
	RuralGateway UMETA(DisplayName="Rural Gateway"),
	Lakefront UMETA(DisplayName="Lakefront"),
	ForestRidge UMETA(DisplayName="Forest Ridge")
};

/** Calendar progression across the 365-day year. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySeasonCalendarState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	int32 DayOfYear = 105;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	int32 YearIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	ECountySeason Season = ECountySeason::Spring;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	int32 DayInSeason = 26;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	float SeasonProgress01 = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	float YearProgress01 = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	float LatitudeDegrees = 41.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Calendar")
	FString SeasonDisplayName = TEXT("Spring");
};

/** Astronomical sunrise, sunset, day-length, compass azimuth, and lunar almanac output. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySolarAlmanac
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	int32 DayOfYear = 105;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float LatitudeDegrees = 41.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SolarDeclinationDeg = 9.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SunriseHour = 6.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SunsetHour = 19.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float DayLengthHours = 13.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SolarNoonHour = 13.0f;

	/** Compass bearing in degrees clockwise from North (0=N, 90=E, 180=S, 270=W). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SunriseAzimuthDeg = 76.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float SunsetAzimuthDeg = 284.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float MoonriseHour = 21.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float MoonriseAzimuthDeg = 104.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	float MoonIllumination01 = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	ECountyMoonPhase MoonPhase = ECountyMoonPhase::FirstQuarter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Solar")
	FString MoonPhaseName = TEXT("First Quarter");
};

/** Diurnal ambient temperature, apparent feel, and frost/heat risk evaluation. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyTemperatureSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	int32 DayOfYear = 105;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float HourOfDay = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float AmbientTempC = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float AmbientTempF = 57.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float DailyLowC = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float DailyHighC = 19.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float FeelsLikeC = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float WindChillC = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float HeatIndexC = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float DewPointC = 6.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float FrostRisk01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Temperature")
	float HeatStress01 = 0.0f;
};

/** Snow cover physics, seasonal foliage color ramp, pollen index, and road ice risk. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountySnowAndFoliageState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float SnowDepthCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float SnowfallRateCmPerHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float MeltRateCmPerHour = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float GroundAlbedoBoost01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float FoliageGreenWeight = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float FoliageGoldWeight = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float FoliageCrimsonWeight = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float FoliageBareWeight = 0.05f;

	/** Ready-to-push tint for MPC_CountyWeather or foliage materials. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	FLinearColor FoliageTintColor = FLinearColor(0.28f, 0.56f, 0.22f, 1.0f);

	/** Allergen index on a 0..100 scale peaking during late spring tree/grass bloom. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float PollenIndex = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float RoadIceRisk01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Surface")
	float WetnessFromMelt01 = 0.0f;
};

/** Agricultural growing degree day (GDD) and orchard chill-hour tracking for CountyFarmAndMarket. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyGrowingDegreeSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float DailyGDD = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float CumulativeAnnualGDD = 0.0f;

	/** Accumulated hours between 0C and 7.2C required for orchard fruit dormancy break. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float CumulativeChillHours = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	bool bSafePlantingWindow = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float FrostCropDamageRisk01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float IrrigationDemand01 = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Farming")
	float HarvestBonusMultiplier = 1.0f;
};

/** Combined seasonal almanac report exposing lighting, thermal, surface, and farming hooks. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyAlmanacReport
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FCountySeasonCalendarState Calendar;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FCountySolarAlmanac Solar;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FCountyTemperatureSample Temperature;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FCountySnowAndFoliageState Surface;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FCountyGrowingDegreeSample Farming;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	TArray<ECountyWeatherAlert> ActiveAlerts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FString DaylightPhaseLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FString FarmingAdvisory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Seasons|Almanac")
	FString WildlifeAdvisory;
};

/** Ecological definition for one county wildlife species. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWildlifeSpeciesDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	ECountyWildlifeSpecies Species = ECountyWildlifeSpecies::Deer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	FString ScientificName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	ECountyWildlifeClass WildlifeClass = ECountyWildlifeClass::Mammal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	ECountyWildlifeDiet Diet = ECountyWildlifeDiet::Herbivore;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	ECountyWildlifeHabitat PrimaryHabitat = ECountyWildlifeHabitat::Forest;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	ECountyWildlifeHabitat SecondaryHabitat = ECountyWildlifeHabitat::Meadow;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 MinGroupSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 MaxGroupSize = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float AdultMassKg = 68.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float WalkSpeedMps = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float FleeSpeedMps = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float AlertRadiusMeters = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float SpookRadiusMeters = 24.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float DawnActivityWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float DayActivityWeight = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float DuskActivityWeight = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float NightActivityWeight = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float BaseRoadCrossingRisk01 = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	bool bHasRutSeason = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 RutStartDayOfYear = 290;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 RutEndDayOfYear = 335;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	bool bMigratesSeasonally = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 MigrationStartDayOfYear = 265;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 MigrationEndDayOfYear = 315;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	bool bHibernatesInWinter = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 HibernationStartDayOfYear = 325;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 HibernationEndDayOfYear = 85;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	bool bIsProtectedSpecies = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	int32 DailyBagLimit = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float RarityScore = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Species")
	float MinLegalFishLengthCm = 0.0f;
};

/** Individual member inside a simulated herd, flock, pack, or fish school. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyHerdMember
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	int32 MemberId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float AgeYears = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float MassKg = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	bool bIsMale = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	bool bIsJuvenile = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Stamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Alertness01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	FVector LocalOffsetCm = FVector::ZeroVector;
};

/** Runtime state for one wildlife herd, flock, pack, or aquatic school. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyHerdGroup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	int32 HerdId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	ECountyWildlifeSpecies Species = ECountyWildlifeSpecies::Deer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	ECountyWildlifeHabitat Habitat = ECountyWildlifeHabitat::Forest;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	ECountySeasonRegion Region = ECountySeasonRegion::ForestRidge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	FVector CenterLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	FVector LastThreatLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float HeadingDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float SpeedMps = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	ECountyHerdBehaviorState BehaviorState = ECountyHerdBehaviorState::Grazing;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float StateElapsedSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float SpookCooldownSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Hunger = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Thirst = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float Stress01 = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float RutIntensity01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float MigrationProgress01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	bool bIsHibernating = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float NearestRoadDistanceMeters = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	float ActiveRoadCrossingRisk01 = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	int32 CarryingCapacity = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Herd")
	TArray<FCountyHerdMember> Members;
};

/** Road-crossing hazard assessment highlighting dawn/dusk and rutting windows. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWildlifeRoadCrossingRisk
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	ECountyWildlifeSpecies Species = ECountyWildlifeSpecies::Deer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	ECountySeasonRegion Region = ECountySeasonRegion::RuralGateway;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	float HourOfDay = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	int32 DayOfYear = 300;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	float RiskScore01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	bool bInDawnWindow = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	bool bInDuskWindow = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	bool bInRutSeason = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	float RecommendedCautionKmh = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Safety")
	FString AdvisoryText;
};

/** Logged wildlife journal entry recorded when a player observes or photographs a group. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWildlifeSightingEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	int32 SightingId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	ECountyWildlifeSpecies Species = ECountyWildlifeSpecies::Deer;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	int32 HerdId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	ECountySeasonRegion Region = ECountySeasonRegion::ForestRidge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	int32 DayOfYear = 105;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	float HourOfDay = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	ECountySeason Season = ECountySeason::Spring;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	int32 CountObserved = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	ECountyHerdBehaviorState ObservedBehavior = ECountyHerdBehaviorState::Grazing;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	float PhotoQuality01 = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	float RarityScore = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	bool bFirstDiscovery = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Journal")
	FString Notes;
};

/** Hunting, bow-only, sanctuary, or fishing regulation polygon in Enterprise County. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWildlifeZoneRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 ZoneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	FName ZoneName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	ECountySeasonRegion Region = ECountySeasonRegion::ForestRidge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	ECountyHuntingZoneType ZoneType = ECountyHuntingZoneType::GeneralHunting;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	FVector CenterLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	float RadiusCm = 45000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	TArray<ECountyWildlifeSpecies> PermittedSpecies;

	/** Inclusive day-of-year season bounds. Supports wrap-around across Dec 31 -> Jan 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 OpenSeasonStartDay = 285;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 OpenSeasonEndDay = 365;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 DailyBagLimit = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	bool bRequiresLicense = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	bool bCatchAndReleaseOnly = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	float MinimumFishLengthCm = 0.0f;
};

/** Result of checking hunting or fishing legality for a zone, species, and day-of-year. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyHuntingPermissionResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	bool bPermitted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 ZoneId = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	bool bSeasonOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	bool bLicenseValid = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	int32 RemainingDailyBag = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Regulations")
	FString Reason;
};

/** Lotka-Volterra inspired ecological balance readout across active herds. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPredatorPreyBalance
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	int32 TotalHerbivores = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	int32 TotalCarnivores = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	int32 TotalOmnivores = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	int32 TotalBirds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	int32 TotalFish = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	float PredatorToPreyRatio = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	float EcosystemHealth01To100 = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	float OvergrazingRisk01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	float PredatorStarvationRisk01 = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wildlife|Ecology")
	FString StatusLabel;
};

/**
 * World subsystem managing Enterprise County's 4-season astronomical almanac, diurnal
 * temperature/frost/heat curves, snow accumulation & melt, foliage tint ramp, pollen
 * index, agricultural Growing Degree Days (GDD), and the 12-species wildlife ecosystem.
 *
 * Every physical curve and behavioral rule is exposed as a pure static function for
 * deterministic headless automation testing without requiring a UWorld.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyWildlifeAndSeasonsSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	// ---- Pure Deterministic Almanac & Season Helpers ----

	/** Maps day-of-year (1..365) to Spring/Summer/Autumn/Winter calendar metadata. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static FCountySeasonCalendarState ComputeSeasonCalendar(int32 DayOfYear, int32 YearIndex = 1, float LatitudeDegrees = 41.5f);

	/** Computes NOAA-style solar declination, sunrise/sunset, azimuths, and synodic moon phase. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static FCountySolarAlmanac EvaluateSolarAlmanac(int32 DayOfYear, float LatitudeDegrees = 41.5f, int32 YearIndex = 1);

	/** Evaluates ambient temperature, wind chill, heat index, dew point, frost, and heat stress. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static FCountyTemperatureSample EvaluateTemperature(int32 DayOfYear, float HourOfDay, float LatitudeDegrees = 41.5f, float WeatherTempOffsetC = 0.0f, float WindSpeedMps = 2.5f, float Humidity01 = 0.55f);

	/** Classifies active frost, freeze, heatwave, snow, ice, pollen, and drought advisories. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static TArray<ECountyWeatherAlert> EvaluateWeatherAlerts(const FCountyTemperatureSample& TempSample, float SnowfallRateCmPerHour, float SnowDepthCm, float PollenIndex, float DaysSinceRain);

	/** Integrates snowpack accumulation and degree-day + rain-on-snow melt over DeltaHours. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static float StepSnowDepth(float CurrentDepthCm, float AmbientTempC, float PrecipitationMmPerHour, float SolarIntensity01, float WindSpeedMps, float DeltaHours, float& OutSnowfallRateCmH, float& OutMeltRateCmH);

	/** Evaluates seasonal foliage color weights, tint color, pollen index, and road ice risk. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static FCountySnowAndFoliageState EvaluateFoliageAndPollen(int32 DayOfYear, float AmbientTempC, float RainIntensity01, float SnowDepthCm, float SnowfallRateCmH, float MeltRateCmH);

	/** Computes standard agricultural Growing Degree Days (base 10C, ceiling 30C by default). */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static float ComputeDailyGDD(float DailyLowC, float DailyHighC, float BaseTempC = 10.0f, float CapTempC = 30.0f);

	/** Tests whether DayOfYear lies within an inclusive [StartDay, EndDay] range, supporting year wrap. */
	UFUNCTION(BlueprintPure, Category="Seasons|Model")
	static bool IsDayInRange(int32 DayOfYear, int32 StartDay, int32 EndDay);

	// ---- Pure Deterministic Wildlife Helpers ----

	/** Returns the complete catalog definition for one of the 12 county wildlife species. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FCountyWildlifeSpeciesDef GetSpeciesDefinition(ECountyWildlifeSpecies Species);

	/** Returns display name for a wildlife species enum value. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FString GetSpeciesDisplayName(ECountyWildlifeSpecies Species);

	/** Returns display name for a season region enum value. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FString GetRegionDisplayName(ECountySeasonRegion Region);

	/** Evaluates wildlife road-crossing hazard score with strong dawn/dusk and rut-season peaks. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FCountyWildlifeRoadCrossingRisk EvaluateRoadCrossingRisk(ECountyWildlifeSpecies Species, ECountySeasonRegion Region, float HourOfDay, int32 DayOfYear, float LatitudeDegrees, float NearestRoadDistanceMeters);

	/** Triggers an immediate alert or spook/flee response on a wildlife herd from a threat location. */
	UFUNCTION(BlueprintCallable, Category="Wildlife|Model")
	static bool TriggerHerdSpook(UPARAM(ref) FCountyHerdGroup& Herd, const FVector& ThreatLocation, float ThreatLoudness01, float DistanceMeters);

	/** Advances a herd's seasonal/diurnal state machine, needs, rutting, migration, and motion. */
	static void StepHerdBehavior(
		FCountyHerdGroup& Herd,
		float HourOfDay,
		int32 DayOfYear,
		float LatitudeDegrees,
		float AmbientTempC,
		float DeltaSeconds,
		const FVector& WaterLocation,
		const FVector& ShelterLocation,
		const FVector& ForageLocation,
		FRandomStream& Rng);

	/** Computes trophic predator-prey ratios, overgrazing/starvation risk, and ecosystem health. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FCountyPredatorPreyBalance EvaluatePredatorPreyBalance(const TArray<FCountyHerdGroup>& Herds);

	/** Validates hunting or fishing legality against zone rules, season bounds, license, and bag limit. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Model")
	static FCountyHuntingPermissionResult CheckHuntingOrFishingPermission(const FCountyWildlifeZoneRule& Rule, ECountyWildlifeSpecies Species, int32 DayOfYear, int32 AlreadyHarvestedToday, bool bHasValidLicense, float FishLengthCm = 0.0f);

	// ---- World Subsystem Runtime Control & Queries ----

	/** Seeds the seasonal almanac, spawns herds/flocks/packs/schools, and creates zone regulations. */
	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void InitializeWorldEcosystem(int32 Seed = 202607, float LatitudeDegrees = 41.5f, int32 StartDayOfYear = 105);

	/** Advances almanac day rollover, snowpack physics, GDD/chill hours, foliage tint, and wildlife herds. */
	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void AdvanceSeasonsAndWildlife(float DeltaSeconds, float SimHour, float PrecipitationMmPerHour = 0.0f, float WindSpeedMps = 2.5f, float Humidity01 = 0.55f, const FVector& ObserverLocation = FVector::ZeroVector, bool bObserverLoudVehicle = false);

	/** Directly jumps to a specific day of year (1..365) and refreshes all almanac outputs. */
	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void SetDayOfYear(int32 NewDayOfYear, int32 NewYearIndex = 1);

	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void SetLatitudeDegrees(float NewLatitudeDegrees);

	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void SetSnowDepthCm(float NewSnowDepthCm);

	UFUNCTION(BlueprintCallable, Category="Seasons|Runtime")
	void SetWeatherTemperatureOffsetC(float NewOffsetC);

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	FCountyAlmanacReport GetAlmanacReport(float HourOfDay) const;

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	ECountySeason GetCurrentSeason() const { return CalendarState.Season; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	const FCountySeasonCalendarState& GetCalendarState() const { return CalendarState; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	const FCountySolarAlmanac& GetSolarAlmanac() const { return SolarAlmanac; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	const FCountyTemperatureSample& GetCurrentTemperature() const { return CurrentTemperature; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	const FCountySnowAndFoliageState& GetCurrentSnowAndFoliage() const { return CurrentSurfaceState; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	const FCountyGrowingDegreeSample& GetCurrentGDD() const { return CurrentGDD; }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	TArray<ECountyWeatherAlert> GetActiveAlerts() const { return ActiveAlerts; }

	/** Spooks every non-hibernating herd within range of ThreatLocation. Returns number of herds startled. */
	UFUNCTION(BlueprintCallable, Category="Wildlife|Runtime")
	int32 SpookHerdsNearLocation(const FVector& ThreatLocation, float ThreatLoudness01 = 0.85f);

	/** Logs a player sighting/photograph in the wildlife journal, marking first-time species discovery. */
	UFUNCTION(BlueprintCallable, Category="Wildlife|Journal")
	int32 RecordWildlifeSighting(int32 HerdId, float PhotoQuality01, const FString& Notes);

	/** Evaluates the highest active wildlife road-crossing hazard across all live herds. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Safety")
	FCountyWildlifeRoadCrossingRisk GetHighestRoadCrossingRisk(float HourOfDay) const;

	/** Evaluates road-crossing risks for every active land mammal herd at HourOfDay. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Safety")
	TArray<FCountyWildlifeRoadCrossingRisk> GetAllRoadCrossingRisks(float HourOfDay) const;

	/** Validates hunting/fishing legality at WorldLocation for Species. */
	UFUNCTION(BlueprintPure, Category="Wildlife|Regulations")
	FCountyHuntingPermissionResult EvaluateZonePermissionAtLocation(const FVector& WorldLocation, ECountyWildlifeSpecies Species, bool bHasValidLicense, float FishLengthCm = 0.0f) const;

	/** Records a legal harvest against today's species bag count and trims one herd member if matched. */
	UFUNCTION(BlueprintCallable, Category="Wildlife|Regulations")
	bool RegisterHarvest(ECountyWildlifeSpecies Species, int32 HerdId, bool bHasValidLicense, const FVector& WorldLocation, float FishLengthCm = 0.0f);

	UFUNCTION(BlueprintPure, Category="Wildlife|Ecology")
	FCountyPredatorPreyBalance GetPredatorPreyBalance() const;

	UFUNCTION(BlueprintPure, Category="Wildlife|Query")
	bool GetHerdById(int32 HerdId, FCountyHerdGroup& OutHerd) const;

	UFUNCTION(BlueprintPure, Category="Wildlife|Query")
	TArray<FCountyHerdGroup> GetActiveHerds() const { return Herds; }

	UFUNCTION(BlueprintPure, Category="Wildlife|Query")
	TArray<FCountyWildlifeSightingEntry> GetSightingJournal() const { return SightingJournal; }

	UFUNCTION(BlueprintPure, Category="Wildlife|Query")
	TArray<FCountyWildlifeZoneRule> GetZoneRules() const { return ZoneRules; }

	UFUNCTION(BlueprintPure, Category="Wildlife|Query")
	int32 GetDiscoveredSpeciesCount() const { return DiscoveredSpecies.Num(); }

	UFUNCTION(BlueprintPure, Category="Seasons|Query")
	bool IsEcosystemInitialized() const { return bInitialized; }

private:
	void RefreshAlmanacOutputs(float HourOfDay, float PrecipitationMmPerHour, float WindSpeedMps, float Humidity01);
	void SeedWildlifeHerds();
	void SpawnHerdGroup(ECountyWildlifeSpecies Species, ECountyWildlifeHabitat Habitat, ECountySeasonRegion Region, const FVector& AnchorPos, int32 MemberCount, float RoadDistanceMeters);
	void SeedZoneRules();
	void AdvanceDayRollover(float WindSpeedMps, float Humidity01);
	FVector GetRegionAnchorLocation(ECountySeasonRegion Region) const;
	int32 FindHerdIndex(int32 HerdId) const;
	int32 GetHarvestedCountToday(ECountyWildlifeSpecies Species) const;

	bool bInitialized = false;
	int32 WorldSeed = 202607;
	FRandomStream Rng;

	float LastSimHour = 7.5f;
	float WeatherTempOffsetC = 0.0f;
	float DaysSinceRain = 1.5f;
	float CurrentSnowDepthCm = 0.0f;
	float CumulativeAnnualGDD = 0.0f;
	float CumulativeChillHours = 0.0f;

	int32 NextHerdId = 1;
	int32 NextMemberId = 1;
	int32 NextSightingId = 1;

	FCountySeasonCalendarState CalendarState;
	FCountySolarAlmanac SolarAlmanac;
	FCountyTemperatureSample CurrentTemperature;
	FCountySnowAndFoliageState CurrentSurfaceState;
	FCountyGrowingDegreeSample CurrentGDD;
	TArray<ECountyWeatherAlert> ActiveAlerts;

	TArray<FCountyHerdGroup> Herds;
	TArray<FCountyWildlifeZoneRule> ZoneRules;
	TArray<FCountyWildlifeSightingEntry> SightingJournal;
	TSet<ECountyWildlifeSpecies> DiscoveredSpecies;
	TMap<ECountyWildlifeSpecies, int32> HarvestedTodayBySpecies;
};
