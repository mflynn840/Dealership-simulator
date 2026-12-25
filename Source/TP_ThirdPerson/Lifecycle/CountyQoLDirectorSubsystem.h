// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyQoLDirectorSubsystem.generated.h"

/** Waypoint marker categories used by the GPS route queue. */
UENUM(BlueprintType)
enum class ECountyWaypointType : uint8
{
	Pinned    UMETA(DisplayName = "Pinned"),
	Temporary UMETA(DisplayName = "Temporary"),
	Mission   UMETA(DisplayName = "Mission"),
	POI       UMETA(DisplayName = "POI")
};

/** Toast notification categories. */
UENUM(BlueprintType)
enum class ECountyToastCategory : uint8
{
	Info    UMETA(DisplayName = "Info"),
	Success UMETA(DisplayName = "Success"),
	Warning UMETA(DisplayName = "Warning"),
	Error   UMETA(DisplayName = "Error"),
	Mission UMETA(DisplayName = "Mission"),
	Money   UMETA(DisplayName = "Money"),
	Police  UMETA(DisplayName = "Police")
};

/** Toast display urgency used for priority sorting and mute bypass rules. */
UENUM(BlueprintType)
enum class ECountyToastPriority : uint8
{
	Low      UMETA(DisplayName = "Low"),
	Normal   UMETA(DisplayName = "Normal"),
	High     UMETA(DisplayName = "High"),
	Critical UMETA(DisplayName = "Critical")
};

/** Active gameplay contexts that drive dynamic input hint glyphs. */
UENUM(BlueprintType)
enum class ECountyInputContext : uint8
{
	OnFoot    UMETA(DisplayName = "On Foot"),
	Driving   UMETA(DisplayName = "Driving"),
	BuildMode UMETA(DisplayName = "Build Mode"),
	Dialogue  UMETA(DisplayName = "Dialogue"),
	Shop      UMETA(DisplayName = "Shop"),
	Combat    UMETA(DisplayName = "Combat"),
	Court     UMETA(DisplayName = "Court"),
	Kitchen   UMETA(DisplayName = "Kitchen")
};

/** Active input device glyph family. */
UENUM(BlueprintType)
enum class ECountyInputDevice : uint8
{
	KeyboardMouse UMETA(DisplayName = "Keyboard & Mouse"),
	Gamepad       UMETA(DisplayName = "Gamepad")
};

/** Color vision deficiency filter modes. */
UENUM(BlueprintType)
enum class ECountyQoLColorblindMode : uint8
{
	None         UMETA(DisplayName = "None"),
	Protanopia   UMETA(DisplayName = "Protanopia"),
	Deuteranopia UMETA(DisplayName = "Deuteranopia"),
	Tritanopia   UMETA(DisplayName = "Tritanopia")
};

/** Named accessibility and comfort profiles. */
UENUM(BlueprintType)
enum class ECountyQoLAccessibilityPreset : uint8
{
	Standard          UMETA(DisplayName = "Standard"),
	HighVisibility    UMETA(DisplayName = "High Visibility"),
	MotionSensitive   UMETA(DisplayName = "Motion Sensitive"),
	OneHandedFriendly UMETA(DisplayName = "One-Handed Friendly"),
	Custom            UMETA(DisplayName = "Custom")
};

/** Eight Photo Mode color grading filter presets. */
UENUM(BlueprintType)
enum class ECountyPhotoModeFilter : uint8
{
	Natural      UMETA(DisplayName = "Natural"),
	GoldenHour   UMETA(DisplayName = "Golden Hour"),
	Noir         UMETA(DisplayName = "Noir"),
	VintageFilm  UMETA(DisplayName = "Vintage Film"),
	CrispCinema  UMETA(DisplayName = "Crisp Cinema"),
	WarmAutumn   UMETA(DisplayName = "Warm Autumn"),
	CoolTwilight UMETA(DisplayName = "Cool Twilight"),
	HighContrast UMETA(DisplayName = "High Contrast")
};

// =============================================================================
// GPS Waypoint & Favorite Location Structs
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaypoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName WaypointId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	ECountyWaypointType Type = ECountyWaypointType::Pinned;

	/** World location in Unreal centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FVector WorldLocation = FVector::ZeroVector;

	/** Distance in meters inside which arrival auto-clears the marker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	float ArrivalRadiusMeters = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	bool bAutoClearOnArrival = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FLinearColor MarkerColor = FLinearColor(0.98f, 0.72f, 0.18f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName DistrictTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	int32 QueueOrder = 0;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyWaypointNavReadout
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	bool bHasActiveWaypoint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName WaypointId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FText Label;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	float DistanceMeters = 0.0f;

	/** Absolute compass bearing in degrees [0, 360), where 0 = North (+Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	float CompassBearingDeg = 0.0f;

	/** Relative bearing from viewer forward yaw in [-180, +180]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	float RelativeBearingDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FString CardinalDirection = TEXT("N");

	/** Estimated time of arrival in seconds at the supplied speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	float EtaSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	bool bInsideArrivalRadius = false;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyFavoriteLocation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName LocationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName CategoryTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|GPS")
	FName DistrictTag;
};

// =============================================================================
// Toast Notification Structs
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyToastMessage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	int64 ToastId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	ECountyToastCategory Category = ECountyToastCategory::Info;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	ECountyToastPriority Priority = ECountyToastPriority::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	FText Body;

	/** Optional deduplication key; matching messages within window merge & increment RepeatCount. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	FName DedupeKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	float DurationSeconds = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	float RemainingSeconds = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	int32 RepeatCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	bool bSticky = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	double CreatedTimestampSec = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Toast")
	FString UtcIso;
};

// =============================================================================
// Contextual Input Hint Structs
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyInputHintDescriptor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FName HintId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	ECountyInputContext Context = ECountyInputContext::OnFoot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FText ActionLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FName KeyboardKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FName KeyboardGlyphTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FName GamepadButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	FName GamepadGlyphTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	bool bHoldAction = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	float HoldDurationSeconds = 0.0f;

	/** Higher priority sorts earlier in the HUD prompt strip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	int32 Priority = 50;

	/** Optional flag indicating whether accessibility toggle mode can flip hold->toggle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Input")
	bool bSupportsToggleAccessibility = false;
};

// =============================================================================
// Accessibility & Comfort Settings
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyQoLAccessibilitySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	ECountyQoLAccessibilityPreset ActivePreset = ECountyQoLAccessibilityPreset::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	ECountyQoLColorblindMode ColorblindMode = ECountyQoLColorblindMode::None;

	/** Strength of colorblind adaptation (0.0 = off, 1.0 = full). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float ColorblindSeverity = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float SubtitleScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float SubtitleBackgroundOpacity = 0.70f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bShowSpeakerLabels = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bShowSpeakerColors = true;

	/** Global UI scale bounded to 0.80 .. 1.50 per UI_UX_DESIGN.md UX-03. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float UiScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bHighContrastMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bReduceMotion = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bReduceFlashes = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bDisableMotionBlur = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float CameraShakeScale = 0.50f;

	/** Default 0.0 per PLAYER_LIFE_DESIGN.md LIFE-02 (head bob off by default). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float HeadBobScale = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float OnFootFovDegrees = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float VehicleFovDegrees = 82.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bToggleSprint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bToggleCrouch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bToggleInteract = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	bool bToggleAim = false;

	/** Gamepad / comfort aim assist strength (0.0 .. 1.0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Accessibility")
	float AutoAimAssistScalar = 0.35f;

	void ClampAll();
};

// =============================================================================
// Photo Mode Camera State
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPhotoModeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	bool bActive = false;

	/** Lens focal length in millimeters [16, 200]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float FocalLengthMm = 35.0f;

	/** Aperture f-stop [1.4, 22.0] controlling depth-of-field blur radius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float ApertureFStop = 5.6f;

	/** Focus plane distance in meters [0.5, 500.0]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float FocusDistanceMeters = 12.0f;

	/** Exposure compensation in stops (EV) [-4.0, +4.0]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float ExposureEv = 0.0f;

	/** Camera roll in degrees [-45.0, +45.0]. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float RollDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	ECountyPhotoModeFilter ColorFilter = ECountyPhotoModeFilter::Natural;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float FilterIntensity = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float VignetteIntensity = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float FilmGrainIntensity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	bool bShowRuleOfThirdsGrid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	bool bHideHud = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	bool bRequestTimeFreeze = true;

	/** Free-camera offset relative to anchor position in Unreal cm (clamped within orbit radius). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	FVector CameraOffsetCm = FVector::ZeroVector;

	void ClampAll();
	float GetHorizontalFovDegrees() const;
	float GetDofBlurScalar() const;
};

/** Color grading preview descriptor for Photo Mode presets. */
USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPhotoModeFilterParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	ECountyPhotoModeFilter Filter = ECountyPhotoModeFilter::Natural;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float Saturation = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float Contrast = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	float TemperatureKelvinOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|PhotoMode")
	FLinearColor Tint = FLinearColor::White;
};

// =============================================================================
// Save Slot Metadata Struct
// =============================================================================

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyQoLSaveSlotMetadata
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString SlotId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString ThumbnailPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	int64 PlaytimeSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString SavedAtUtcIso;

	/** Monotonic epoch ticks used for deterministic sorting without parsing strings. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	int64 SavedAtUnixSeconds = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	int32 DynastyGeneration = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString DistrictName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	FString BusinessSummary;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	int64 WalletBalanceCents = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	bool bIsAutosave = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	bool bIsQuicksave = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="QoL|Saves")
	bool bCorruptedWarning = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyWaypointChanged, FName, ActiveWaypointId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyWaypointArrived, FName, WaypointId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyToastPosted, const FCountyToastMessage&, Toast);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyAccessibilityChanged, const FCountyQoLAccessibilitySettings&, Settings);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCountyPhotoModeToggled, bool, bActive);

/**
 * GameInstanceSubsystem providing county-wide Quality of Life systems:
 * - GPS Waypoint & Route Queue with bearing, ETA, auto-clear, and favorite locations
 * - Priority-sorted Toast Notification & Alert Bus with deduplication, history log, and mute toggles
 * - Contextual Input Hint Registry for Keyboard+Mouse & Gamepad across 8 contexts
 * - Accessibility & Comfort Presets with colorblind Daltonization transforms & contrast utilities
 * - Photo Mode Camera State with 8 color grading presets & lens math
 * - Save Slot Metadata Manager with autosave rotation and formatting helpers.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyQoLDirectorSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxActiveToasts = 4;
	static constexpr int32 MaxToastHistory = 64;
	static constexpr int32 MaxWaypoints = 12;
	static constexpr int32 DefaultMaxAutosaves = 5;
	static constexpr float DefaultDedupeWindowSec = 3.0f;
	static constexpr float MaxPhotoOrbitRadiusCm = 1800.0f; // 18m max camera drift

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Safe idempotent initializer usable directly in headless automation tests. */
	UFUNCTION(BlueprintCallable, Category="QoL")
	void EnsureInitialized();

	// -------------------------------------------------------------------------
	// Delegates
	// -------------------------------------------------------------------------
	UPROPERTY(BlueprintAssignable, Category="QoL|Events")
	FOnCountyWaypointChanged OnWaypointChanged;

	UPROPERTY(BlueprintAssignable, Category="QoL|Events")
	FOnCountyWaypointArrived OnWaypointArrived;

	UPROPERTY(BlueprintAssignable, Category="QoL|Events")
	FOnCountyToastPosted OnToastPosted;

	UPROPERTY(BlueprintAssignable, Category="QoL|Events")
	FOnCountyAccessibilityChanged OnAccessibilityChanged;

	UPROPERTY(BlueprintAssignable, Category="QoL|Events")
	FOnCountyPhotoModeToggled OnPhotoModeToggled;

	// -------------------------------------------------------------------------
	// GPS Waypoint & Route Queue
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool AddOrUpdateWaypoint(const FCountyWaypoint& Waypoint, bool bSetAsActive = true);

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool RemoveWaypoint(FName WaypointId);

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool SetActiveWaypoint(FName WaypointId);

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	FName CycleNextWaypoint();

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	void ClearTemporaryWaypoints();

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	void ClearAllWaypoints();

	UFUNCTION(BlueprintPure, Category="QoL|GPS")
	FName GetActiveWaypointId() const { return ActiveWaypointId; }

	UFUNCTION(BlueprintPure, Category="QoL|GPS")
	TArray<FCountyWaypoint> GetWaypointQueue() const;

	/**
	 * Evaluates distance (meters), compass bearing [0..360), relative bearing [-180..180],
	 * cardinal label, and ETA (seconds) from ViewerLocation/Yaw toward the active waypoint.
	 */
	UFUNCTION(BlueprintPure, Category="QoL|GPS")
	FCountyWaypointNavReadout ComputeActiveNavReadout(const FVector& ViewerLocation, float ViewerYawDeg, float TravelSpeedMetersPerSec = 4.5f) const;

	/** Updates viewer position and auto-clears any waypoints whose arrival radius is entered. */
	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	TArray<FName> UpdateViewerPositionForArrival(const FVector& ViewerLocation);

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool AddOrUpdateFavorite(const FCountyFavoriteLocation& Favorite);

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool RemoveFavorite(FName LocationId);

	UFUNCTION(BlueprintPure, Category="QoL|GPS")
	TArray<FCountyFavoriteLocation> GetFavoriteLocations() const { return FavoriteLocations; }

	UFUNCTION(BlueprintCallable, Category="QoL|GPS")
	bool PinFavoriteAsWaypoint(FName LocationId, bool bSetAsActive = true);

	static FString BearingToCardinal(float BearingDeg);

	// -------------------------------------------------------------------------
	// Toast Notification & Alert Bus
	// -------------------------------------------------------------------------
	/**
	 * Posts a toast notification with priority sorting, deduplication within DedupeWindowSec,
	 * active display cap, and per-category mute filtering. Returns ToastId (0 if muted/suppressed).
	 */
	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	int64 PushToast(
		ECountyToastCategory Category,
		ECountyToastPriority Priority,
		const FText& Title,
		const FText& Body,
		FName DedupeKey = NAME_None,
		float DurationSeconds = 4.5f,
		bool bSticky = false);

	/** Advances toast lifetimes, expires finished entries, and promotes queued notifications. */
	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	void TickToasts(float DeltaRealSeconds);

	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	bool DismissToast(int64 ToastId);

	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	void ClearToastsByCategory(ECountyToastCategory Category);

	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	void ClearAllActiveToasts();

	UFUNCTION(BlueprintPure, Category="QoL|Toast")
	const TArray<FCountyToastMessage>& GetActiveToasts() const { return ActiveToasts; }

	UFUNCTION(BlueprintPure, Category="QoL|Toast")
	const TArray<FCountyToastMessage>& GetToastHistory() const { return ToastHistory; }

	UFUNCTION(BlueprintPure, Category="QoL|Toast")
	int32 GetPendingToastCount() const { return PendingToasts.Num(); }

	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	void SetCategoryMuted(ECountyToastCategory Category, bool bMuted);

	UFUNCTION(BlueprintPure, Category="QoL|Toast")
	bool IsCategoryMuted(ECountyToastCategory Category) const;

	UFUNCTION(BlueprintCallable, Category="QoL|Toast")
	void SetDedupeWindowSeconds(float WindowSec);

	// -------------------------------------------------------------------------
	// Contextual Input Hint Registry
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="QoL|Input")
	void SetInputContext(ECountyInputContext NewContext);

	UFUNCTION(BlueprintPure, Category="QoL|Input")
	ECountyInputContext GetInputContext() const { return ActiveInputContext; }

	UFUNCTION(BlueprintCallable, Category="QoL|Input")
	void SetActiveInputDevice(ECountyInputDevice Device);

	UFUNCTION(BlueprintPure, Category="QoL|Input")
	ECountyInputDevice GetActiveInputDevice() const { return ActiveInputDevice; }

	UFUNCTION(BlueprintCallable, Category="QoL|Input")
	void RegisterInputHint(const FCountyInputHintDescriptor& Hint);

	/** Returns hints for the specified context sorted by descending Priority. */
	UFUNCTION(BlueprintPure, Category="QoL|Input")
	TArray<FCountyInputHintDescriptor> GetHintsForContext(ECountyInputContext Context) const;

	/** Returns hints for the currently active context sorted by descending Priority. */
	UFUNCTION(BlueprintPure, Category="QoL|Input")
	TArray<FCountyInputHintDescriptor> GetActiveHints() const;

	/** Formats the prompt glyph label for the currently active device and accessibility mode. */
	UFUNCTION(BlueprintPure, Category="QoL|Input")
	FString FormatHintPrompt(const FCountyInputHintDescriptor& Hint) const;

	// -------------------------------------------------------------------------
	// Accessibility & Comfort Presets
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="QoL|Accessibility")
	const FCountyQoLAccessibilitySettings& GetAccessibilitySettings() const { return Accessibility; }

	UFUNCTION(BlueprintCallable, Category="QoL|Accessibility")
	void SetAccessibilitySettings(const FCountyQoLAccessibilitySettings& NewSettings);

	UFUNCTION(BlueprintCallable, Category="QoL|Accessibility")
	void ApplyAccessibilityPreset(ECountyQoLAccessibilityPreset Preset);

	UFUNCTION(BlueprintPure, Category="QoL|Accessibility")
	FLinearColor ApplyColorblindTransform(const FLinearColor& InputColor) const;

	UFUNCTION(BlueprintPure, Category="QoL|Accessibility")
	static FLinearColor SimulateColorblindColor(const FLinearColor& InputColor, ECountyQoLColorblindMode Mode, float Severity);

	UFUNCTION(BlueprintPure, Category="QoL|Accessibility")
	FLinearColor GetSpeakerSubtitleColor(FName SpeakerId) const;

	UFUNCTION(BlueprintCallable, Category="QoL|Accessibility")
	void SetSpeakerSubtitleColor(FName SpeakerId, const FLinearColor& Color);

	/** Computes WCAG 2.1 contrast ratio between two linear RGB colors (1.0 .. 21.0). */
	UFUNCTION(BlueprintPure, Category="QoL|Accessibility")
	static float ComputeContrastRatio(const FLinearColor& ColorA, const FLinearColor& ColorB);

	// -------------------------------------------------------------------------
	// Photo Mode Camera State
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category="QoL|PhotoMode")
	const FCountyPhotoModeState& GetPhotoModeState() const { return PhotoMode; }

	UFUNCTION(BlueprintCallable, Category="QoL|PhotoMode")
	void SetPhotoModeActive(bool bActive);

	UFUNCTION(BlueprintCallable, Category="QoL|PhotoMode")
	void UpdatePhotoModeState(const FCountyPhotoModeState& NewState);

	UFUNCTION(BlueprintCallable, Category="QoL|PhotoMode")
	void ResetPhotoModeDefaults();

	UFUNCTION(BlueprintCallable, Category="QoL|PhotoMode")
	void SetPhotoModeFilter(ECountyPhotoModeFilter Filter, float Intensity = 0.75f);

	UFUNCTION(BlueprintPure, Category="QoL|PhotoMode")
	FCountyPhotoModeFilterParams GetPhotoModeFilterParams(ECountyPhotoModeFilter Filter) const;

	UFUNCTION(BlueprintPure, Category="QoL|PhotoMode")
	TArray<FCountyPhotoModeFilterParams> GetAllPhotoModeFilters() const;

	// -------------------------------------------------------------------------
	// Save Slot Metadata Manager
	// -------------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category="QoL|Saves")
	bool UpsertSaveSlotMetadata(const FCountyQoLSaveSlotMetadata& Meta);

	UFUNCTION(BlueprintCallable, Category="QoL|Saves")
	bool DeleteSaveSlotMetadata(const FString& SlotId);

	UFUNCTION(BlueprintPure, Category="QoL|Saves")
	bool GetSaveSlotMetadata(const FString& SlotId, FCountyQoLSaveSlotMetadata& OutMeta) const;

	/** Returns all save slots sorted newest-first by SavedAtUnixSeconds. */
	UFUNCTION(BlueprintPure, Category="QoL|Saves")
	TArray<FCountyQoLSaveSlotMetadata> GetSortedSaveSlots() const;

	/**
	 * Registers a new autosave slot and rotates out oldest autosaves beyond MaxAutosaves.
	 * Returns the list of pruned SlotIds so disk storage can remove matching files.
	 */
	UFUNCTION(BlueprintCallable, Category="QoL|Saves")
	TArray<FString> RegisterAutosaveAndRotate(const FCountyQoLSaveSlotMetadata& NewAutosave, int32 MaxAutosaves = 5);

	UFUNCTION(BlueprintPure, Category="QoL|Saves")
	static FString FormatPlaytimeHHMMSS(int64 PlaytimeSeconds);

	UFUNCTION(BlueprintPure, Category="QoL|Saves")
	static FString FormatCurrencyEC(int64 Cents);

	/** Resets runtime queues, waypoints, toasts, and slots back to clean defaults. */
	UFUNCTION(BlueprintCallable, Category="QoL")
	void ResetRuntimeState();

private:
	void RegisterDefaultInputHints();
	void RegisterDefaultPhotoModeFilters();
	void RegisterDefaultSpeakerColors();
	void RegisterDefaultFavorites();
	void SortActiveToasts();
	void PromotePendingToasts();
	void RecordToastHistory(const FCountyToastMessage& Toast);

	bool bInitialized = false;

	// GPS
	TArray<FCountyWaypoint> Waypoints;
	FName ActiveWaypointId;
	TArray<FCountyFavoriteLocation> FavoriteLocations;
	int32 NextWaypointOrder = 1;

	// Toasts
	TArray<FCountyToastMessage> ActiveToasts;
	TArray<FCountyToastMessage> PendingToasts;
	TArray<FCountyToastMessage> ToastHistory;
	TSet<ECountyToastCategory> MutedCategories;
	int64 NextToastId = 1;
	double ToastClockSeconds = 0.0;
	float DedupeWindowSeconds = DefaultDedupeWindowSec;

	// Input hints
	ECountyInputContext ActiveInputContext = ECountyInputContext::OnFoot;
	ECountyInputDevice ActiveInputDevice = ECountyInputDevice::KeyboardMouse;
	TArray<FCountyInputHintDescriptor> InputHints;

	// Accessibility
	FCountyQoLAccessibilitySettings Accessibility;
	TMap<FName, FLinearColor> SpeakerColors;

	// Photo Mode
	FCountyPhotoModeState PhotoMode;
	TMap<ECountyPhotoModeFilter, FCountyPhotoModeFilterParams> PhotoFilters;

	// Save slots
	TMap<FString, FCountyQoLSaveSlotMetadata> SaveSlots;
};
