// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyQoLDirectorSubsystem.h"

#include "Math/UnrealMathUtility.h"
#include "Misc/DateTime.h"

namespace
{
	FCountyInputHintDescriptor MakeHint(
		const TCHAR* Id,
		ECountyInputContext Context,
		const TCHAR* Label,
		const TCHAR* KbKey,
		const TCHAR* KbGlyph,
		const TCHAR* GpBtn,
		const TCHAR* GpGlyph,
		int32 Priority,
		bool bHold = false,
		float HoldSec = 0.0f,
		bool bToggleAcc = false)
	{
		FCountyInputHintDescriptor H;
		H.HintId = FName(Id);
		H.Context = Context;
		H.ActionLabel = FText::FromString(Label);
		H.KeyboardKey = FName(KbKey);
		H.KeyboardGlyphTag = FName(KbGlyph);
		H.GamepadButton = FName(GpBtn);
		H.GamepadGlyphTag = FName(GpGlyph);
		H.Priority = Priority;
		H.bHoldAction = bHold;
		H.HoldDurationSeconds = HoldSec;
		H.bSupportsToggleAccessibility = bToggleAcc;
		return H;
	}

	float ComputeRelativeLuminance(const FLinearColor& C)
	{
		const float R = FMath::Clamp(C.R, 0.0f, 1.0f);
		const float G = FMath::Clamp(C.G, 0.0f, 1.0f);
		const float B = FMath::Clamp(C.B, 0.0f, 1.0f);
		return 0.2126f * R + 0.7152f * G + 0.0722f * B;
	}

	FCountyPhotoModeFilterParams MakeFilter(
		ECountyPhotoModeFilter Filter,
		const TCHAR* Name,
		float Saturation,
		float Contrast,
		float TempOffset,
		const FLinearColor& Tint)
	{
		FCountyPhotoModeFilterParams P;
		P.Filter = Filter;
		P.DisplayName = FText::FromString(Name);
		P.Saturation = Saturation;
		P.Contrast = Contrast;
		P.TemperatureKelvinOffset = TempOffset;
		P.Tint = Tint;
		return P;
	}
}

// =============================================================================
// Settings clamping & camera math helpers
// =============================================================================

void FCountyQoLAccessibilitySettings::ClampAll()
{
	ColorblindSeverity = FMath::Clamp(ColorblindSeverity, 0.0f, 1.0f);
	SubtitleScale = FMath::Clamp(SubtitleScale, 0.75f, 2.0f);
	SubtitleBackgroundOpacity = FMath::Clamp(SubtitleBackgroundOpacity, 0.0f, 1.0f);
	UiScale = FMath::Clamp(UiScale, 0.80f, 1.50f); // UX-03 bounds
	CameraShakeScale = FMath::Clamp(CameraShakeScale, 0.0f, 1.0f);
	HeadBobScale = FMath::Clamp(HeadBobScale, 0.0f, 1.0f);
	OnFootFovDegrees = FMath::Clamp(OnFootFovDegrees, 65.0f, 115.0f);
	VehicleFovDegrees = FMath::Clamp(VehicleFovDegrees, 60.0f, 105.0f);
	AutoAimAssistScalar = FMath::Clamp(AutoAimAssistScalar, 0.0f, 1.0f);
}

void FCountyPhotoModeState::ClampAll()
{
	FocalLengthMm = FMath::Clamp(FocalLengthMm, 16.0f, 200.0f);
	ApertureFStop = FMath::Clamp(ApertureFStop, 1.4f, 22.0f);
	FocusDistanceMeters = FMath::Clamp(FocusDistanceMeters, 0.5f, 500.0f);
	ExposureEv = FMath::Clamp(ExposureEv, -4.0f, 4.0f);
	RollDegrees = FMath::Clamp(RollDegrees, -45.0f, 45.0f);
	FilterIntensity = FMath::Clamp(FilterIntensity, 0.0f, 1.0f);
	VignetteIntensity = FMath::Clamp(VignetteIntensity, 0.0f, 1.0f);
	FilmGrainIntensity = FMath::Clamp(FilmGrainIntensity, 0.0f, 1.0f);

	const float Dist = CameraOffsetCm.Size();
	if (Dist > UCountyQoLDirectorSubsystem::MaxPhotoOrbitRadiusCm)
	{
		CameraOffsetCm = CameraOffsetCm.GetSafeNormal() * UCountyQoLDirectorSubsystem::MaxPhotoOrbitRadiusCm;
	}
}

float FCountyPhotoModeState::GetHorizontalFovDegrees() const
{
	// Full-frame 36mm sensor horizontal FOV formula: 2 * atan(sensorWidth / (2 * focalLength)).
	constexpr float SensorWidthMm = 36.0f;
	const float ClampedFocal = FMath::Clamp(FocalLengthMm, 16.0f, 200.0f);
	const float Radians = 2.0f * FMath::Atan(SensorWidthMm / (2.0f * ClampedFocal));
	return FMath::RadiansToDegrees(Radians);
}

float FCountyPhotoModeState::GetDofBlurScalar() const
{
	// Wide aperture (f/1.4) = strong bokeh (~1.0); stopped down (f/22) = sharp (~0.0).
	const float Normalized = (FMath::Clamp(ApertureFStop, 1.4f, 22.0f) - 1.4f) / (22.0f - 1.4f);
	return FMath::Clamp(1.0f - FMath::Sqrt(Normalized), 0.0f, 1.0f);
}

// =============================================================================
// Subsystem lifecycle
// =============================================================================

void UCountyQoLDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureInitialized();
}

void UCountyQoLDirectorSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UCountyQoLDirectorSubsystem::EnsureInitialized()
{
	if (bInitialized)
	{
		return;
	}

	bInitialized = true;
	RegisterDefaultInputHints();
	RegisterDefaultPhotoModeFilters();
	RegisterDefaultSpeakerColors();
	RegisterDefaultFavorites();
	ResetRuntimeState();
}

void UCountyQoLDirectorSubsystem::ResetRuntimeState()
{
	Waypoints.Reset();
	ActiveWaypointId = NAME_None;
	NextWaypointOrder = 1;

	ActiveToasts.Reset();
	PendingToasts.Reset();
	ToastHistory.Reset();
	MutedCategories.Reset();
	NextToastId = 1;
	ToastClockSeconds = 0.0;
	DedupeWindowSeconds = DefaultDedupeWindowSec;

	ActiveInputContext = ECountyInputContext::OnFoot;
	ActiveInputDevice = ECountyInputDevice::KeyboardMouse;

	Accessibility = FCountyQoLAccessibilitySettings();
	PhotoMode = FCountyPhotoModeState();
	SaveSlots.Reset();
}

// =============================================================================
// Static Catalogs
// =============================================================================

void UCountyQoLDirectorSubsystem::RegisterDefaultInputHints()
{
	InputHints.Reset();

	// OnFoot (aligned with UI_UX_DESIGN.md UX-03 & LIFE-02)
	InputHints.Add(MakeHint(TEXT("foot.interact"),  ECountyInputContext::OnFoot, TEXT("Interact"),         TEXT("E"),     TEXT("kb.e"),     TEXT("FaceBottom"), TEXT("gp.a"),     100, false, 0.0f, true));
	InputHints.Add(MakeHint(TEXT("foot.phone"),     ECountyInputContext::OnFoot, TEXT("Smartphone"),       TEXT("Tab"),   TEXT("kb.tab"),   TEXT("DPadUp"),     TEXT("gp.up"),    90));
	InputHints.Add(MakeHint(TEXT("foot.inventory"), ECountyInputContext::OnFoot, TEXT("Inventory"),        TEXT("I"),     TEXT("kb.i"),     TEXT("DPadRight"),  TEXT("gp.right"), 85));
	InputHints.Add(MakeHint(TEXT("foot.camera"),    ECountyInputContext::OnFoot, TEXT("Switch 1P/3P"),     TEXT("V"),     TEXT("kb.v"),     TEXT("ThumbRight"), TEXT("gp.rs"),    80));
	InputHints.Add(MakeHint(TEXT("foot.build"),     ECountyInputContext::OnFoot, TEXT("Build Mode"),       TEXT("B"),     TEXT("kb.b"),     TEXT("DPadLeft"),   TEXT("gp.left"),  75));
	InputHints.Add(MakeHint(TEXT("foot.sprint"),    ECountyInputContext::OnFoot, TEXT("Sprint"),           TEXT("Shift"), TEXT("kb.shift"), TEXT("ThumbLeft"),  TEXT("gp.ls"),    60, true, 0.0f, true));
	InputHints.Add(MakeHint(TEXT("foot.crouch"),    ECountyInputContext::OnFoot, TEXT("Crouch"),           TEXT("Ctrl"),  TEXT("kb.ctrl"),  TEXT("FaceRight"),  TEXT("gp.b"),     50, true, 0.0f, true));

	// Driving
	InputHints.Add(MakeHint(TEXT("drv.throttle"),   ECountyInputContext::Driving, TEXT("Throttle / Brake"), TEXT("W/S"),  TEXT("kb.ws"),    TEXT("RT/LT"),      TEXT("gp.trigs"), 100));
	InputHints.Add(MakeHint(TEXT("drv.exit"),       ECountyInputContext::Driving, TEXT("Exit Vehicle"),     TEXT("F"),    TEXT("kb.f"),     TEXT("FaceLeft"),   TEXT("gp.x"),     95, true, 0.4f));
	InputHints.Add(MakeHint(TEXT("drv.camera"),     ECountyInputContext::Driving, TEXT("Cycle View"),       TEXT("C"),    TEXT("kb.c"),     TEXT("ThumbRight"), TEXT("gp.rs"),    85));
	InputHints.Add(MakeHint(TEXT("drv.handbrake"),  ECountyInputContext::Driving, TEXT("Handbrake"),        TEXT("Space"),TEXT("kb.space"), TEXT("FaceRight"),  TEXT("gp.b"),     80));
	InputHints.Add(MakeHint(TEXT("drv.horn"),       ECountyInputContext::Driving, TEXT("Horn"),             TEXT("H"),    TEXT("kb.h"),     TEXT("ThumbLeft"),  TEXT("gp.ls"),    50));

	// BuildMode
	InputHints.Add(MakeHint(TEXT("bld.place"),      ECountyInputContext::BuildMode, TEXT("Place Piece"),    TEXT("LMB"),  TEXT("kb.lmb"),   TEXT("FaceBottom"), TEXT("gp.a"),     100));
	InputHints.Add(MakeHint(TEXT("bld.rotate"),     ECountyInputContext::BuildMode, TEXT("Rotate"),         TEXT("R"),    TEXT("kb.r"),     TEXT("RB"),         TEXT("gp.rb"),    95));
	InputHints.Add(MakeHint(TEXT("bld.delete"),     ECountyInputContext::BuildMode, TEXT("Remove"),         TEXT("RMB"),  TEXT("kb.rmb"),   TEXT("FaceLeft"),   TEXT("gp.x"),     85));
	InputHints.Add(MakeHint(TEXT("bld.snap"),       ECountyInputContext::BuildMode, TEXT("Toggle Snap"),    TEXT("G"),    TEXT("kb.g"),     TEXT("ThumbRight"), TEXT("gp.rs"),    70));
	InputHints.Add(MakeHint(TEXT("bld.exit"),       ECountyInputContext::BuildMode, TEXT("Exit Build"),     TEXT("Esc"),  TEXT("kb.esc"),   TEXT("FaceRight"),  TEXT("gp.b"),     60));

	// Dialogue
	InputHints.Add(MakeHint(TEXT("dlg.select"),     ECountyInputContext::Dialogue, TEXT("Choose Response"), TEXT("Enter"),TEXT("kb.enter"), TEXT("FaceBottom"), TEXT("gp.a"),     100));
	InputHints.Add(MakeHint(TEXT("dlg.skip"),       ECountyInputContext::Dialogue, TEXT("Advance Line"),    TEXT("Space"),TEXT("kb.space"), TEXT("FaceLeft"),   TEXT("gp.x"),     85));
	InputHints.Add(MakeHint(TEXT("dlg.leave"),      ECountyInputContext::Dialogue, TEXT("Leave"),           TEXT("Esc"),  TEXT("kb.esc"),   TEXT("FaceRight"),  TEXT("gp.b"),     70));

	// Shop
	InputHints.Add(MakeHint(TEXT("shp.buy"),        ECountyInputContext::Shop, TEXT("Confirm Purchase"),    TEXT("Enter"),TEXT("kb.enter"), TEXT("FaceBottom"), TEXT("gp.a"),     100));
	InputHints.Add(MakeHint(TEXT("shp.qty"),        ECountyInputContext::Shop, TEXT("Adjust Quantity"),     TEXT("A/D"),  TEXT("kb.ad"),    TEXT("DPadLR"),     TEXT("gp.dpad"),  85));
	InputHints.Add(MakeHint(TEXT("shp.close"),      ECountyInputContext::Shop, TEXT("Close Checkout"),      TEXT("Esc"),  TEXT("kb.esc"),   TEXT("FaceRight"),  TEXT("gp.b"),     75));

	// Combat
	InputHints.Add(MakeHint(TEXT("cmb.action"),     ECountyInputContext::Combat, TEXT("Primary Action"),    TEXT("LMB"),  TEXT("kb.lmb"),   TEXT("RT"),         TEXT("gp.rt"),    100));
	InputHints.Add(MakeHint(TEXT("cmb.aim"),        ECountyInputContext::Combat, TEXT("Focus Aim"),         TEXT("RMB"),  TEXT("kb.rmb"),   TEXT("LT"),         TEXT("gp.lt"),    95, true, 0.0f, true));
	InputHints.Add(MakeHint(TEXT("cmb.reload"),     ECountyInputContext::Combat, TEXT("Reload"),            TEXT("R"),    TEXT("kb.r"),     TEXT("FaceLeft"),   TEXT("gp.x"),     85));
	InputHints.Add(MakeHint(TEXT("cmb.dodge"),      ECountyInputContext::Combat, TEXT("Evade"),             TEXT("Space"),TEXT("kb.space"), TEXT("FaceRight"),  TEXT("gp.b"),     80));

	// Court
	InputHints.Add(MakeHint(TEXT("crt.present"),    ECountyInputContext::Court, TEXT("Present Evidence"),   TEXT("E"),    TEXT("kb.e"),     TEXT("FaceBottom"), TEXT("gp.a"),     100));
	InputHints.Add(MakeHint(TEXT("crt.object"),     ECountyInputContext::Court, TEXT("Object / Motion"),    TEXT("Q"),    TEXT("kb.q"),     TEXT("FaceTop"),    TEXT("gp.y"),     90));
	InputHints.Add(MakeHint(TEXT("crt.docket"),     ECountyInputContext::Court, TEXT("Review Docket"),      TEXT("Tab"),  TEXT("kb.tab"),   TEXT("DPadUp"),     TEXT("gp.up"),    75));

	// Kitchen
	InputHints.Add(MakeHint(TEXT("kit.prep"),       ECountyInputContext::Kitchen, TEXT("Start Recipe"),     TEXT("E"),    TEXT("kb.e"),     TEXT("FaceBottom"), TEXT("gp.a"),     100));
	InputHints.Add(MakeHint(TEXT("kit.batch"),      ECountyInputContext::Kitchen, TEXT("Queue Batch"),      TEXT("F"),    TEXT("kb.f"),     TEXT("FaceTop"),    TEXT("gp.y"),     90));
	InputHints.Add(MakeHint(TEXT("kit.fridge"),     ECountyInputContext::Kitchen, TEXT("Open Fridge"),      TEXT("I"),    TEXT("kb.i"),     TEXT("DPadRight"),  TEXT("gp.right"), 80));
	InputHints.Add(MakeHint(TEXT("kit.cancel"),     ECountyInputContext::Kitchen, TEXT("Cancel Job"),       TEXT("X"),    TEXT("kb.x"),     TEXT("FaceLeft"),   TEXT("gp.x"),     70, true, 0.5f));
}

void UCountyQoLDirectorSubsystem::RegisterDefaultPhotoModeFilters()
{
	PhotoFilters.Reset();
	PhotoFilters.Add(ECountyPhotoModeFilter::Natural,      MakeFilter(ECountyPhotoModeFilter::Natural,      TEXT("Natural"),       1.00f, 1.00f,    0.0f, FLinearColor(1.00f, 1.00f, 1.00f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::GoldenHour,   MakeFilter(ECountyPhotoModeFilter::GoldenHour,   TEXT("Golden Hour"),   1.12f, 1.08f,  900.0f, FLinearColor(1.00f, 0.90f, 0.72f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::Noir,         MakeFilter(ECountyPhotoModeFilter::Noir,         TEXT("Noir"),          0.00f, 1.38f, -200.0f, FLinearColor(0.95f, 0.95f, 0.98f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::VintageFilm,  MakeFilter(ECountyPhotoModeFilter::VintageFilm,  TEXT("Vintage Film"),  0.82f, 0.94f,  450.0f, FLinearColor(0.98f, 0.93f, 0.82f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::CrispCinema,  MakeFilter(ECountyPhotoModeFilter::CrispCinema,  TEXT("Crisp Cinema"),  0.96f, 1.18f, -350.0f, FLinearColor(0.90f, 0.96f, 1.00f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::WarmAutumn,   MakeFilter(ECountyPhotoModeFilter::WarmAutumn,   TEXT("Warm Autumn"),   1.18f, 1.06f,  750.0f, FLinearColor(1.00f, 0.86f, 0.70f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::CoolTwilight, MakeFilter(ECountyPhotoModeFilter::CoolTwilight, TEXT("Cool Twilight"), 0.92f, 1.12f, -950.0f, FLinearColor(0.76f, 0.86f, 1.00f, 1.0f)));
	PhotoFilters.Add(ECountyPhotoModeFilter::HighContrast, MakeFilter(ECountyPhotoModeFilter::HighContrast, TEXT("High Contrast"), 1.05f, 1.45f,    0.0f, FLinearColor(1.00f, 1.00f, 1.00f, 1.0f)));
}

void UCountyQoLDirectorSubsystem::RegisterDefaultSpeakerColors()
{
	SpeakerColors.Reset();
	SpeakerColors.Add(TEXT("Player"),      FLinearColor(0.45f, 0.82f, 1.00f, 1.0f));
	SpeakerColors.Add(TEXT("Narrator"),    FLinearColor(0.92f, 0.92f, 0.92f, 1.0f));
	SpeakerColors.Add(TEXT("Guide"),       FLinearColor(0.48f, 0.92f, 0.62f, 1.0f));
	SpeakerColors.Add(TEXT("Police"),      FLinearColor(0.45f, 0.65f, 1.00f, 1.0f));
	SpeakerColors.Add(TEXT("Judge"),       FLinearColor(0.98f, 0.78f, 0.35f, 1.0f));
	SpeakerColors.Add(TEXT("Merchant"),    FLinearColor(0.95f, 0.62f, 0.35f, 1.0f));
}

void UCountyQoLDirectorSubsystem::RegisterDefaultFavorites()
{
	FavoriteLocations.Reset();
	auto AddFav = [this](const TCHAR* Id, const TCHAR* Name, const FVector& Loc, const TCHAR* Cat, const TCHAR* District)
	{
		FCountyFavoriteLocation F;
		F.LocationId = FName(Id);
		F.DisplayName = FText::FromString(Name);
		F.WorldLocation = Loc;
		F.CategoryTag = FName(Cat);
		F.DistrictTag = FName(District);
		FavoriteLocations.Add(F);
	};

	AddFav(TEXT("fav.town_hall"),      TEXT("Town Hall"),              FVector(0.0, 0.0, 0.0),          TEXT("Civic"),      TEXT("Downtown"));
	AddFav(TEXT("fav.dealership"),     TEXT("Enterprise Motors"),      FVector(8500.0, 4200.0, 0.0),    TEXT("Business"),   TEXT("AutoRow"));
	AddFav(TEXT("fav.diner"),          TEXT("Enterprise Diner"),       FVector(-4200.0, 3100.0, 0.0),   TEXT("Food"),       TEXT("MainStreet"));
	AddFav(TEXT("fav.sunset_motel"),   TEXT("Sunset Motel"),           FVector(12000.0, -7600.0, 0.0),  TEXT("Lodging"),    TEXT("Highway9"));
	AddFav(TEXT("fav.clinic"),         TEXT("County Health Clinic"),   FVector(-6500.0, -2400.0, 0.0),  TEXT("Medical"),    TEXT("CivicCore"));
	AddFav(TEXT("fav.greenvalley"),    TEXT("Greenvalley Farm"),       FVector(-28000.0, 19500.0, 0.0), TEXT("Agriculture"),TEXT("Greenvalley"));
}

// =============================================================================
// GPS Waypoint & Route Queue
// =============================================================================

bool UCountyQoLDirectorSubsystem::AddOrUpdateWaypoint(const FCountyWaypoint& Waypoint, bool bSetAsActive)
{
	EnsureInitialized();
	if (Waypoint.WaypointId.IsNone())
	{
		return false;
	}

	for (FCountyWaypoint& Existing : Waypoints)
	{
		if (Existing.WaypointId == Waypoint.WaypointId)
		{
			const int32 PreservedOrder = Existing.QueueOrder;
			Existing = Waypoint;
			Existing.QueueOrder = (Waypoint.QueueOrder > 0) ? Waypoint.QueueOrder : PreservedOrder;
			if (bSetAsActive)
			{
				ActiveWaypointId = Waypoint.WaypointId;
				OnWaypointChanged.Broadcast(ActiveWaypointId);
			}
			return true;
		}
	}

	if (Waypoints.Num() >= MaxWaypoints)
	{
		// Evict oldest Temporary marker first; otherwise reject to protect pinned markers.
		int32 EvictIdx = INDEX_NONE;
		for (int32 i = 0; i < Waypoints.Num(); ++i)
		{
			if (Waypoints[i].Type == ECountyWaypointType::Temporary)
			{
				EvictIdx = i;
				break;
			}
		}
		if (EvictIdx == INDEX_NONE)
		{
			return false;
		}
		Waypoints.RemoveAt(EvictIdx);
	}

	FCountyWaypoint Added = Waypoint;
	Added.ArrivalRadiusMeters = FMath::Max(1.0f, Added.ArrivalRadiusMeters);
	Added.QueueOrder = NextWaypointOrder++;
	Waypoints.Add(Added);

	if (bSetAsActive || ActiveWaypointId.IsNone())
	{
		ActiveWaypointId = Added.WaypointId;
		OnWaypointChanged.Broadcast(ActiveWaypointId);
	}
	return true;
}

bool UCountyQoLDirectorSubsystem::RemoveWaypoint(FName WaypointId)
{
	for (int32 i = 0; i < Waypoints.Num(); ++i)
	{
		if (Waypoints[i].WaypointId == WaypointId)
		{
			Waypoints.RemoveAt(i);
			if (ActiveWaypointId == WaypointId)
			{
				ActiveWaypointId = (Waypoints.Num() > 0) ? Waypoints[0].WaypointId : NAME_None;
				OnWaypointChanged.Broadcast(ActiveWaypointId);
			}
			return true;
		}
	}
	return false;
}

bool UCountyQoLDirectorSubsystem::SetActiveWaypoint(FName WaypointId)
{
	for (const FCountyWaypoint& W : Waypoints)
	{
		if (W.WaypointId == WaypointId)
		{
			if (ActiveWaypointId != WaypointId)
			{
				ActiveWaypointId = WaypointId;
				OnWaypointChanged.Broadcast(ActiveWaypointId);
			}
			return true;
		}
	}
	return false;
}

FName UCountyQoLDirectorSubsystem::CycleNextWaypoint()
{
	if (Waypoints.Num() == 0)
	{
		ActiveWaypointId = NAME_None;
		return NAME_None;
	}
	int32 CurrentIdx = INDEX_NONE;
	for (int32 i = 0; i < Waypoints.Num(); ++i)
	{
		if (Waypoints[i].WaypointId == ActiveWaypointId)
		{
			CurrentIdx = i;
			break;
		}
	}
	const int32 NextIdx = (CurrentIdx + 1) % Waypoints.Num();
	ActiveWaypointId = Waypoints[NextIdx].WaypointId;
	OnWaypointChanged.Broadcast(ActiveWaypointId);
	return ActiveWaypointId;
}

void UCountyQoLDirectorSubsystem::ClearTemporaryWaypoints()
{
	for (int32 i = Waypoints.Num() - 1; i >= 0; --i)
	{
		if (Waypoints[i].Type == ECountyWaypointType::Temporary)
		{
			Waypoints.RemoveAt(i);
		}
	}
	bool bActiveStillPresent = false;
	for (const FCountyWaypoint& W : Waypoints)
	{
		if (W.WaypointId == ActiveWaypointId)
		{
			bActiveStillPresent = true;
			break;
		}
	}
	if (!bActiveStillPresent)
	{
		ActiveWaypointId = (Waypoints.Num() > 0) ? Waypoints[0].WaypointId : NAME_None;
		OnWaypointChanged.Broadcast(ActiveWaypointId);
	}
}

void UCountyQoLDirectorSubsystem::ClearAllWaypoints()
{
	Waypoints.Reset();
	if (!ActiveWaypointId.IsNone())
	{
		ActiveWaypointId = NAME_None;
		OnWaypointChanged.Broadcast(ActiveWaypointId);
	}
}

TArray<FCountyWaypoint> UCountyQoLDirectorSubsystem::GetWaypointQueue() const
{
	TArray<FCountyWaypoint> Sorted = Waypoints;
	Sorted.Sort([](const FCountyWaypoint& A, const FCountyWaypoint& B)
	{
		return A.QueueOrder < B.QueueOrder;
	});
	return Sorted;
}

FString UCountyQoLDirectorSubsystem::BearingToCardinal(float BearingDeg)
{
	const float Norm = FMath::Fmod(FMath::Fmod(BearingDeg, 360.0f) + 360.0f, 360.0f);
	static const TCHAR* Directions[8] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	const int32 Index = FMath::FloorToInt((Norm + 22.5f) / 45.0f) % 8;
	return FString(Directions[Index]);
}

FCountyWaypointNavReadout UCountyQoLDirectorSubsystem::ComputeActiveNavReadout(const FVector& ViewerLocation, float ViewerYawDeg, float TravelSpeedMetersPerSec) const
{
	FCountyWaypointNavReadout Readout;
	const FCountyWaypoint* Active = nullptr;
	for (const FCountyWaypoint& W : Waypoints)
	{
		if (W.WaypointId == ActiveWaypointId)
		{
			Active = &W;
			break;
		}
	}
	if (!Active)
	{
		return Readout;
	}

	const FVector DeltaCm = Active->WorldLocation - ViewerLocation;
	const float DistanceMeters = static_cast<float>(DeltaCm.Size2D() / 100.0);

	// Compass convention: +Y is North (0 deg), +X is East (90 deg).
	float BearingDeg = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(DeltaCm.X), static_cast<float>(DeltaCm.Y)));
	if (BearingDeg < 0.0f)
	{
		BearingDeg += 360.0f;
	}

	// Convert Unreal yaw (0=+X, +90=+Y) to compass bearing (0=+Y, 90=+X).
	float ViewerCompassDeg = 90.0f - ViewerYawDeg;
	ViewerCompassDeg = FMath::Fmod(FMath::Fmod(ViewerCompassDeg, 360.0f) + 360.0f, 360.0f);

	float RelDeg = BearingDeg - ViewerCompassDeg;
	while (RelDeg > 180.0f) RelDeg -= 360.0f;
	while (RelDeg < -180.0f) RelDeg += 360.0f;

	const float SafeSpeed = FMath::Max(0.5f, TravelSpeedMetersPerSec);

	Readout.bHasActiveWaypoint = true;
	Readout.WaypointId = Active->WaypointId;
	Readout.Label = Active->Label;
	Readout.DistanceMeters = DistanceMeters;
	Readout.CompassBearingDeg = BearingDeg;
	Readout.RelativeBearingDeg = RelDeg;
	Readout.CardinalDirection = BearingToCardinal(BearingDeg);
	Readout.EtaSeconds = DistanceMeters / SafeSpeed;
	Readout.bInsideArrivalRadius = (DistanceMeters <= Active->ArrivalRadiusMeters);
	return Readout;
}

TArray<FName> UCountyQoLDirectorSubsystem::UpdateViewerPositionForArrival(const FVector& ViewerLocation)
{
	TArray<FName> ArrivedIds;
	for (int32 i = Waypoints.Num() - 1; i >= 0; --i)
	{
		const FCountyWaypoint& W = Waypoints[i];
		const float DistMeters = static_cast<float>(FVector::Dist2D(ViewerLocation, W.WorldLocation) / 100.0);
		if (DistMeters <= W.ArrivalRadiusMeters)
		{
			ArrivedIds.Add(W.WaypointId);
			OnWaypointArrived.Broadcast(W.WaypointId);
			if (W.bAutoClearOnArrival)
			{
				const FName RemovedId = W.WaypointId;
				Waypoints.RemoveAt(i);
				if (ActiveWaypointId == RemovedId)
				{
					ActiveWaypointId = (Waypoints.Num() > 0) ? Waypoints[0].WaypointId : NAME_None;
					OnWaypointChanged.Broadcast(ActiveWaypointId);
				}
			}
		}
	}
	return ArrivedIds;
}

bool UCountyQoLDirectorSubsystem::AddOrUpdateFavorite(const FCountyFavoriteLocation& Favorite)
{
	EnsureInitialized();
	if (Favorite.LocationId.IsNone())
	{
		return false;
	}
	for (FCountyFavoriteLocation& Existing : FavoriteLocations)
	{
		if (Existing.LocationId == Favorite.LocationId)
		{
			Existing = Favorite;
			return true;
		}
	}
	FavoriteLocations.Add(Favorite);
	return true;
}

bool UCountyQoLDirectorSubsystem::RemoveFavorite(FName LocationId)
{
	for (int32 i = 0; i < FavoriteLocations.Num(); ++i)
	{
		if (FavoriteLocations[i].LocationId == LocationId)
		{
			FavoriteLocations.RemoveAt(i);
			return true;
		}
	}
	return false;
}

bool UCountyQoLDirectorSubsystem::PinFavoriteAsWaypoint(FName LocationId, bool bSetAsActive)
{
	for (const FCountyFavoriteLocation& Fav : FavoriteLocations)
	{
		if (Fav.LocationId == LocationId)
		{
			FCountyWaypoint W;
			W.WaypointId = FName(*FString::Printf(TEXT("wp.%s"), *Fav.LocationId.ToString()));
			W.Label = Fav.DisplayName;
			W.Type = ECountyWaypointType::Pinned;
			W.WorldLocation = Fav.WorldLocation;
			W.DistrictTag = Fav.DistrictTag;
			W.ArrivalRadiusMeters = 10.0f;
			W.bAutoClearOnArrival = true;
			return AddOrUpdateWaypoint(W, bSetAsActive);
		}
	}
	return false;
}

// =============================================================================
// Toast Notification & Alert Bus
// =============================================================================

void UCountyQoLDirectorSubsystem::SortActiveToasts()
{
	ActiveToasts.Sort([](const FCountyToastMessage& A, const FCountyToastMessage& B)
	{
		if (A.Priority != B.Priority)
		{
			return static_cast<uint8>(A.Priority) > static_cast<uint8>(B.Priority);
		}
		return A.CreatedTimestampSec > B.CreatedTimestampSec;
	});
}

void UCountyQoLDirectorSubsystem::PromotePendingToasts()
{
	if (PendingToasts.Num() == 0 || ActiveToasts.Num() >= MaxActiveToasts)
	{
		return;
	}
	PendingToasts.Sort([](const FCountyToastMessage& A, const FCountyToastMessage& B)
	{
		if (A.Priority != B.Priority)
		{
			return static_cast<uint8>(A.Priority) > static_cast<uint8>(B.Priority);
		}
		return A.CreatedTimestampSec < B.CreatedTimestampSec;
	});

	while (ActiveToasts.Num() < MaxActiveToasts && PendingToasts.Num() > 0)
	{
		FCountyToastMessage Next = PendingToasts[0];
		PendingToasts.RemoveAt(0);
		ActiveToasts.Add(Next);
	}
	SortActiveToasts();
}

void UCountyQoLDirectorSubsystem::RecordToastHistory(const FCountyToastMessage& Toast)
{
	ToastHistory.Insert(Toast, 0);
	if (ToastHistory.Num() > MaxToastHistory)
	{
		ToastHistory.SetNum(MaxToastHistory);
	}
}

int64 UCountyQoLDirectorSubsystem::PushToast(
	ECountyToastCategory Category,
	ECountyToastPriority Priority,
	const FText& Title,
	const FText& Body,
	FName DedupeKey,
	float DurationSeconds,
	bool bSticky)
{
	EnsureInitialized();

	// Per-category mute filter (Critical alerts always bypass mute).
	if (MutedCategories.Contains(Category) && Priority != ECountyToastPriority::Critical)
	{
		return 0;
	}

	const float ClampedDuration = FMath::Clamp(DurationSeconds, 1.5f, 30.0f);

	// Check deduplication window against active and pending toasts.
	if (!DedupeKey.IsNone())
	{
		auto TryMerge = [this, DedupeKey, ClampedDuration, &Body](TArray<FCountyToastMessage>& List) -> int64
		{
			for (FCountyToastMessage& Existing : List)
			{
				if (Existing.DedupeKey == DedupeKey && (ToastClockSeconds - Existing.CreatedTimestampSec) <= DedupeWindowSeconds)
				{
					Existing.RepeatCount += 1;
					Existing.RemainingSeconds = FMath::Max(Existing.RemainingSeconds, ClampedDuration);
					Existing.CreatedTimestampSec = ToastClockSeconds;
					if (!Body.IsEmpty())
					{
						Existing.Body = Body;
					}
					return Existing.ToastId;
				}
			}
			return 0;
		};

		if (const int64 MergedActive = TryMerge(ActiveToasts))
		{
			SortActiveToasts();
			return MergedActive;
		}
		if (const int64 MergedPending = TryMerge(PendingToasts))
		{
			return MergedPending;
		}
	}

	FCountyToastMessage Msg;
	Msg.ToastId = NextToastId++;
	Msg.Category = Category;
	Msg.Priority = Priority;
	Msg.Title = Title;
	Msg.Body = Body;
	Msg.DedupeKey = DedupeKey;
	Msg.DurationSeconds = ClampedDuration;
	Msg.RemainingSeconds = ClampedDuration;
	Msg.RepeatCount = 1;
	Msg.bSticky = bSticky || (Priority == ECountyToastPriority::Critical && DurationSeconds >= 10.0f);
	Msg.CreatedTimestampSec = ToastClockSeconds;
	Msg.UtcIso = FDateTime::UtcNow().ToIso8601();

	RecordToastHistory(Msg);

	if (ActiveToasts.Num() < MaxActiveToasts)
	{
		ActiveToasts.Add(Msg);
		SortActiveToasts();
	}
	else if (Priority == ECountyToastPriority::Critical && ActiveToasts.Last().Priority != ECountyToastPriority::Critical)
	{
		// Preempt the lowest-priority active toast back to the pending queue.
		PendingToasts.Insert(ActiveToasts.Last(), 0);
		ActiveToasts.RemoveAt(ActiveToasts.Num() - 1);
		ActiveToasts.Add(Msg);
		SortActiveToasts();
	}
	else
	{
		PendingToasts.Add(Msg);
	}

	OnToastPosted.Broadcast(Msg);
	return Msg.ToastId;
}

void UCountyQoLDirectorSubsystem::TickToasts(float DeltaRealSeconds)
{
	EnsureInitialized();
	if (DeltaRealSeconds <= 0.0f)
	{
		return;
	}
	ToastClockSeconds += static_cast<double>(DeltaRealSeconds);

	for (int32 i = ActiveToasts.Num() - 1; i >= 0; --i)
	{
		FCountyToastMessage& T = ActiveToasts[i];
		if (T.bSticky)
		{
			continue;
		}
		T.RemainingSeconds -= DeltaRealSeconds;
		if (T.RemainingSeconds <= 0.0f)
		{
			ActiveToasts.RemoveAt(i);
		}
	}

	PromotePendingToasts();
}

bool UCountyQoLDirectorSubsystem::DismissToast(int64 ToastId)
{
	for (int32 i = 0; i < ActiveToasts.Num(); ++i)
	{
		if (ActiveToasts[i].ToastId == ToastId)
		{
			ActiveToasts.RemoveAt(i);
			PromotePendingToasts();
			return true;
		}
	}
	for (int32 i = 0; i < PendingToasts.Num(); ++i)
	{
		if (PendingToasts[i].ToastId == ToastId)
		{
			PendingToasts.RemoveAt(i);
			return true;
		}
	}
	return false;
}

void UCountyQoLDirectorSubsystem::ClearToastsByCategory(ECountyToastCategory Category)
{
	ActiveToasts.RemoveAll([Category](const FCountyToastMessage& T) { return T.Category == Category; });
	PendingToasts.RemoveAll([Category](const FCountyToastMessage& T) { return T.Category == Category; });
	PromotePendingToasts();
}

void UCountyQoLDirectorSubsystem::ClearAllActiveToasts()
{
	ActiveToasts.Reset();
	PendingToasts.Reset();
}

void UCountyQoLDirectorSubsystem::SetCategoryMuted(ECountyToastCategory Category, bool bMuted)
{
	EnsureInitialized();
	if (bMuted)
	{
		MutedCategories.Add(Category);
	}
	else
	{
		MutedCategories.Remove(Category);
	}
}

bool UCountyQoLDirectorSubsystem::IsCategoryMuted(ECountyToastCategory Category) const
{
	return MutedCategories.Contains(Category);
}

void UCountyQoLDirectorSubsystem::SetDedupeWindowSeconds(float WindowSec)
{
	DedupeWindowSeconds = FMath::Clamp(WindowSec, 0.0f, 30.0f);
}

// =============================================================================
// Contextual Input Hint Registry
// =============================================================================

void UCountyQoLDirectorSubsystem::SetInputContext(ECountyInputContext NewContext)
{
	EnsureInitialized();
	ActiveInputContext = NewContext;
}

void UCountyQoLDirectorSubsystem::SetActiveInputDevice(ECountyInputDevice Device)
{
	EnsureInitialized();
	ActiveInputDevice = Device;
}

void UCountyQoLDirectorSubsystem::RegisterInputHint(const FCountyInputHintDescriptor& Hint)
{
	EnsureInitialized();
	if (Hint.HintId.IsNone())
	{
		return;
	}
	for (FCountyInputHintDescriptor& Existing : InputHints)
	{
		if (Existing.HintId == Hint.HintId)
		{
			Existing = Hint;
			return;
		}
	}
	InputHints.Add(Hint);
}

TArray<FCountyInputHintDescriptor> UCountyQoLDirectorSubsystem::GetHintsForContext(ECountyInputContext Context) const
{
	TArray<FCountyInputHintDescriptor> Result;
	for (const FCountyInputHintDescriptor& H : InputHints)
	{
		if (H.Context == Context)
		{
			Result.Add(H);
		}
	}
	Result.Sort([](const FCountyInputHintDescriptor& A, const FCountyInputHintDescriptor& B)
	{
		if (A.Priority != B.Priority)
		{
			return A.Priority > B.Priority;
		}
		return A.HintId.LexicalLess(B.HintId);
	});
	return Result;
}

TArray<FCountyInputHintDescriptor> UCountyQoLDirectorSubsystem::GetActiveHints() const
{
	return GetHintsForContext(ActiveInputContext);
}

FString UCountyQoLDirectorSubsystem::FormatHintPrompt(const FCountyInputHintDescriptor& Hint) const
{
	const FString KeyLabel = (ActiveInputDevice == ECountyInputDevice::Gamepad)
		? Hint.GamepadButton.ToString()
		: Hint.KeyboardKey.ToString();

	bool bEffectiveHold = Hint.bHoldAction;
	if (bEffectiveHold && Hint.bSupportsToggleAccessibility)
	{
		if (Hint.HintId == TEXT("foot.sprint") && Accessibility.bToggleSprint)     bEffectiveHold = false;
		if (Hint.HintId == TEXT("foot.crouch") && Accessibility.bToggleCrouch)     bEffectiveHold = false;
		if (Hint.HintId == TEXT("foot.interact") && Accessibility.bToggleInteract) bEffectiveHold = false;
		if (Hint.HintId == TEXT("cmb.aim") && Accessibility.bToggleAim)            bEffectiveHold = false;
	}

	if (bEffectiveHold)
	{
		return FString::Printf(TEXT("[Hold %s] %s"), *KeyLabel, *Hint.ActionLabel.ToString());
	}
	return FString::Printf(TEXT("[%s] %s"), *KeyLabel, *Hint.ActionLabel.ToString());
}

// =============================================================================
// Accessibility & Comfort Presets
// =============================================================================

void UCountyQoLDirectorSubsystem::SetAccessibilitySettings(const FCountyQoLAccessibilitySettings& NewSettings)
{
	EnsureInitialized();
	Accessibility = NewSettings;
	Accessibility.ClampAll();
	OnAccessibilityChanged.Broadcast(Accessibility);
}

void UCountyQoLDirectorSubsystem::ApplyAccessibilityPreset(ECountyQoLAccessibilityPreset Preset)
{
	EnsureInitialized();
	FCountyQoLAccessibilitySettings S = Accessibility;
	S.ActivePreset = Preset;

	switch (Preset)
	{
	case ECountyQoLAccessibilityPreset::Standard:
		S = FCountyQoLAccessibilitySettings();
		S.ActivePreset = Preset;
		break;
	case ECountyQoLAccessibilityPreset::HighVisibility:
		S.UiScale = 1.25f;
		S.SubtitleScale = 1.35f;
		S.SubtitleBackgroundOpacity = 0.90f;
		S.bHighContrastMode = true;
		S.bShowSpeakerLabels = true;
		S.bShowSpeakerColors = true;
		break;
	case ECountyQoLAccessibilityPreset::MotionSensitive:
		S.bReduceMotion = true;
		S.bReduceFlashes = true;
		S.bDisableMotionBlur = true;
		S.CameraShakeScale = 0.0f;
		S.HeadBobScale = 0.0f;
		S.OnFootFovDegrees = 95.0f;
		S.VehicleFovDegrees = 88.0f;
		break;
	case ECountyQoLAccessibilityPreset::OneHandedFriendly:
		S.bToggleSprint = true;
		S.bToggleCrouch = true;
		S.bToggleInteract = true;
		S.bToggleAim = true;
		S.AutoAimAssistScalar = 0.80f;
		S.UiScale = 1.15f;
		break;
	case ECountyQoLAccessibilityPreset::Custom:
	default:
		break;
	}

	S.ClampAll();
	Accessibility = S;
	OnAccessibilityChanged.Broadcast(Accessibility);
}

FLinearColor UCountyQoLDirectorSubsystem::SimulateColorblindColor(const FLinearColor& InputColor, ECountyQoLColorblindMode Mode, float Severity)
{
	const float Alpha = FMath::Clamp(Severity, 0.0f, 1.0f);
	if (Mode == ECountyQoLColorblindMode::None || Alpha <= 0.001f)
	{
		return InputColor;
	}

	const float R = FMath::Clamp(InputColor.R, 0.0f, 1.0f);
	const float G = FMath::Clamp(InputColor.G, 0.0f, 1.0f);
	const float B = FMath::Clamp(InputColor.B, 0.0f, 1.0f);

	float TR = R, TG = G, TB = B;
	switch (Mode)
	{
	case ECountyQoLColorblindMode::Protanopia:
		// Approximate LMS projection matrix for L-cone deficiency.
		TR = 0.567f * R + 0.433f * G + 0.000f * B;
		TG = 0.558f * R + 0.442f * G + 0.000f * B;
		TB = 0.000f * R + 0.242f * G + 0.758f * B;
		break;
	case ECountyQoLColorblindMode::Deuteranopia:
		// Approximate LMS projection matrix for M-cone deficiency.
		TR = 0.625f * R + 0.375f * G + 0.000f * B;
		TG = 0.700f * R + 0.300f * G + 0.000f * B;
		TB = 0.000f * R + 0.300f * G + 0.700f * B;
		break;
	case ECountyQoLColorblindMode::Tritanopia:
		// Approximate LMS projection matrix for S-cone deficiency.
		TR = 0.950f * R + 0.050f * G + 0.000f * B;
		TG = 0.000f * R + 0.433f * G + 0.567f * B;
		TB = 0.000f * R + 0.475f * G + 0.525f * B;
		break;
	default:
		break;
	}

	return FLinearColor(
		FMath::Lerp(R, FMath::Clamp(TR, 0.0f, 1.0f), Alpha),
		FMath::Lerp(G, FMath::Clamp(TG, 0.0f, 1.0f), Alpha),
		FMath::Lerp(B, FMath::Clamp(TB, 0.0f, 1.0f), Alpha),
		InputColor.A);
}

FLinearColor UCountyQoLDirectorSubsystem::ApplyColorblindTransform(const FLinearColor& InputColor) const
{
	return SimulateColorblindColor(InputColor, Accessibility.ColorblindMode, Accessibility.ColorblindSeverity);
}

FLinearColor UCountyQoLDirectorSubsystem::GetSpeakerSubtitleColor(FName SpeakerId) const
{
	if (const FLinearColor* Found = SpeakerColors.Find(SpeakerId))
	{
		return Accessibility.bShowSpeakerColors ? ApplyColorblindTransform(*Found) : FLinearColor::White;
	}
	return FLinearColor::White;
}

void UCountyQoLDirectorSubsystem::SetSpeakerSubtitleColor(FName SpeakerId, const FLinearColor& Color)
{
	EnsureInitialized();
	if (!SpeakerId.IsNone())
	{
		SpeakerColors.Add(SpeakerId, Color);
	}
}

float UCountyQoLDirectorSubsystem::ComputeContrastRatio(const FLinearColor& ColorA, const FLinearColor& ColorB)
{
	const float LA = ComputeRelativeLuminance(ColorA);
	const float LB = ComputeRelativeLuminance(ColorB);
	const float Bright = FMath::Max(LA, LB);
	const float Dark = FMath::Min(LA, LB);
	return (Bright + 0.05f) / (Dark + 0.05f);
}

// =============================================================================
// Photo Mode Camera State
// =============================================================================

void UCountyQoLDirectorSubsystem::SetPhotoModeActive(bool bActive)
{
	EnsureInitialized();
	if (PhotoMode.bActive != bActive)
	{
		PhotoMode.bActive = bActive;
		OnPhotoModeToggled.Broadcast(bActive);
	}
}

void UCountyQoLDirectorSubsystem::UpdatePhotoModeState(const FCountyPhotoModeState& NewState)
{
	EnsureInitialized();
	const bool bWasActive = PhotoMode.bActive;
	PhotoMode = NewState;
	PhotoMode.ClampAll();
	if (bWasActive != PhotoMode.bActive)
	{
		OnPhotoModeToggled.Broadcast(PhotoMode.bActive);
	}
}

void UCountyQoLDirectorSubsystem::ResetPhotoModeDefaults()
{
	const bool bKeepActive = PhotoMode.bActive;
	PhotoMode = FCountyPhotoModeState();
	PhotoMode.bActive = bKeepActive;
}

void UCountyQoLDirectorSubsystem::SetPhotoModeFilter(ECountyPhotoModeFilter Filter, float Intensity)
{
	EnsureInitialized();
	PhotoMode.ColorFilter = Filter;
	PhotoMode.FilterIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
}

FCountyPhotoModeFilterParams UCountyQoLDirectorSubsystem::GetPhotoModeFilterParams(ECountyPhotoModeFilter Filter) const
{
	if (const FCountyPhotoModeFilterParams* Found = PhotoFilters.Find(Filter))
	{
		return *Found;
	}
	return FCountyPhotoModeFilterParams();
}

TArray<FCountyPhotoModeFilterParams> UCountyQoLDirectorSubsystem::GetAllPhotoModeFilters() const
{
	TArray<FCountyPhotoModeFilterParams> Result;
	PhotoFilters.GenerateValueArray(Result);
	Result.Sort([](const FCountyPhotoModeFilterParams& A, const FCountyPhotoModeFilterParams& B)
	{
		return static_cast<uint8>(A.Filter) < static_cast<uint8>(B.Filter);
	});
	return Result;
}

// =============================================================================
// Save Slot Metadata Manager
// =============================================================================

bool UCountyQoLDirectorSubsystem::UpsertSaveSlotMetadata(const FCountyQoLSaveSlotMetadata& Meta)
{
	EnsureInitialized();
	if (Meta.SlotId.IsEmpty())
	{
		return false;
	}
	SaveSlots.Add(Meta.SlotId, Meta);
	return true;
}

bool UCountyQoLDirectorSubsystem::DeleteSaveSlotMetadata(const FString& SlotId)
{
	return SaveSlots.Remove(SlotId) > 0;
}

bool UCountyQoLDirectorSubsystem::GetSaveSlotMetadata(const FString& SlotId, FCountyQoLSaveSlotMetadata& OutMeta) const
{
	if (const FCountyQoLSaveSlotMetadata* Found = SaveSlots.Find(SlotId))
	{
		OutMeta = *Found;
		return true;
	}
	return false;
}

TArray<FCountyQoLSaveSlotMetadata> UCountyQoLDirectorSubsystem::GetSortedSaveSlots() const
{
	TArray<FCountyQoLSaveSlotMetadata> Result;
	SaveSlots.GenerateValueArray(Result);
	Result.Sort([](const FCountyQoLSaveSlotMetadata& A, const FCountyQoLSaveSlotMetadata& B)
	{
		if (A.SavedAtUnixSeconds != B.SavedAtUnixSeconds)
		{
			return A.SavedAtUnixSeconds > B.SavedAtUnixSeconds;
		}
		return A.SlotId > B.SlotId;
	});
	return Result;
}

TArray<FString> UCountyQoLDirectorSubsystem::RegisterAutosaveAndRotate(const FCountyQoLSaveSlotMetadata& NewAutosave, int32 MaxAutosaves)
{
	EnsureInitialized();
	TArray<FString> PrunedIds;
	if (NewAutosave.SlotId.IsEmpty())
	{
		return PrunedIds;
	}

	FCountyQoLSaveSlotMetadata Clean = NewAutosave;
	Clean.bIsAutosave = true;
	SaveSlots.Add(Clean.SlotId, Clean);

	const int32 KeepLimit = FMath::Max(1, MaxAutosaves);
	TArray<FCountyQoLSaveSlotMetadata> Autosaves;
	for (const TPair<FString, FCountyQoLSaveSlotMetadata>& Pair : SaveSlots)
	{
		if (Pair.Value.bIsAutosave)
		{
			Autosaves.Add(Pair.Value);
		}
	}

	Autosaves.Sort([](const FCountyQoLSaveSlotMetadata& A, const FCountyQoLSaveSlotMetadata& B)
	{
		if (A.SavedAtUnixSeconds != B.SavedAtUnixSeconds)
		{
			return A.SavedAtUnixSeconds > B.SavedAtUnixSeconds;
		}
		return A.SlotId > B.SlotId;
	});

	for (int32 i = KeepLimit; i < Autosaves.Num(); ++i)
	{
		PrunedIds.Add(Autosaves[i].SlotId);
		SaveSlots.Remove(Autosaves[i].SlotId);
	}
	return PrunedIds;
}

FString UCountyQoLDirectorSubsystem::FormatPlaytimeHHMMSS(int64 PlaytimeSeconds)
{
	const int64 Clamped = FMath::Max<int64>(0, PlaytimeSeconds);
	const int64 Hours = Clamped / 3600;
	const int64 Minutes = (Clamped % 3600) / 60;
	const int64 Seconds = Clamped % 60;
	return FString::Printf(TEXT("%02lld:%02lld:%02lld"), Hours, Minutes, Seconds);
}

FString UCountyQoLDirectorSubsystem::FormatCurrencyEC(int64 Cents)
{
	const bool bNegative = (Cents < 0);
	const int64 AbsCents = FMath::Abs(Cents);
	const int64 Dollars = AbsCents / 100;
	const int64 RemCents = AbsCents % 100;
	return bNegative
		? FString::Printf(TEXT("-EC %lld.%02lld"), Dollars, RemCents)
		: FString::Printf(TEXT("EC %lld.%02lld"), Dollars, RemCents);
}
