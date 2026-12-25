// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyVehicleCustomizationAndTuning.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/Char.h"

namespace CountyVehModData
{
	struct FPaintPaletteRaw
	{
		const TCHAR* Code;
		const TCHAR* Name;
		const TCHAR* Hex;
		ECountyVehModPaintFinish Finish;
		int64 UpchargeCents;
		bool bPremium;
	};

	// Curated 34-color factory palette spanning classic, heritage, utility, luxury, and sport shades.
	static const FPaintPaletteRaw FactoryPalette[] =
	{
		{ TEXT("EC-001"), TEXT("Glacier White"),         TEXT("#F1F4F7"), ECountyVehModPaintFinish::Solid,       0,      false },
		{ TEXT("EC-002"), TEXT("Pearl Summit White"),    TEXT("#EAECEF"), ECountyVehModPaintFinish::Pearlescent, 65000,  false },
		{ TEXT("EC-003"), TEXT("Obsidian Black"),        TEXT("#121417"), ECountyVehModPaintFinish::Solid,       0,      false },
		{ TEXT("EC-004"), TEXT("Jet Metallic Black"),    TEXT("#1A1D23"), ECountyVehModPaintFinish::Metallic,    45000,  false },
		{ TEXT("EC-005"), TEXT("Stealth Matte Black"),   TEXT("#1E2024"), ECountyVehModPaintFinish::Matte,       185000, true  },
		{ TEXT("EC-006"), TEXT("Silverstone Metallic"),  TEXT("#A8B0B8"), ECountyVehModPaintFinish::Metallic,    40000,  false },
		{ TEXT("EC-007"), TEXT("Titanium Quartz"),       TEXT("#6D747C"), ECountyVehModPaintFinish::Metallic,    45000,  false },
		{ TEXT("EC-008"), TEXT("Graphite Slate"),        TEXT("#3E434A"), ECountyVehModPaintFinish::Satin,       95000,  false },
		{ TEXT("EC-009"), TEXT("Nardo Primer Gray"),     TEXT("#7B8084"), ECountyVehModPaintFinish::Solid,       55000,  false },
		{ TEXT("EC-010"), TEXT("Mirror Chrome"),         TEXT("#D8DFE6"), ECountyVehModPaintFinish::Chrome,      395000, true  },
		{ TEXT("EC-011"), TEXT("Enterprise Red"),        TEXT("#B81D24"), ECountyVehModPaintFinish::Solid,       25000,  false },
		{ TEXT("EC-012"), TEXT("Crimson Ember"),         TEXT("#8B1722"), ECountyVehModPaintFinish::Metallic,    65000,  false },
		{ TEXT("EC-013"), TEXT("Ruby Flare Pearl"),      TEXT("#A1122E"), ECountyVehModPaintFinish::Pearlescent, 115000, true  },
		{ TEXT("EC-014"), TEXT("Track Corsa Red"),       TEXT("#D4262A"), ECountyVehModPaintFinish::Solid,       75000,  false },
		{ TEXT("EC-015"), TEXT("Sunset Copper"),         TEXT("#B3572A"), ECountyVehModPaintFinish::Metallic,    70000,  false },
		{ TEXT("EC-016"), TEXT("Papaya Apex Orange"),    TEXT("#E56B1F"), ECountyVehModPaintFinish::Pearlescent, 145000, true  },
		{ TEXT("EC-017"), TEXT("Amber Gold"),            TEXT("#C89B2B"), ECountyVehModPaintFinish::Metallic,    65000,  false },
		{ TEXT("EC-018"), TEXT("Solar Rally Yellow"),    TEXT("#E8C423"), ECountyVehModPaintFinish::Solid,       55000,  false },
		{ TEXT("EC-019"), TEXT("Sandstone Dune"),        TEXT("#C4B08D"), ECountyVehModPaintFinish::Solid,       30000,  false },
		{ TEXT("EC-020"), TEXT("Moab Bronze"),           TEXT("#6F5943"), ECountyVehModPaintFinish::Metallic,    50000,  false },
		{ TEXT("EC-021"), TEXT("Espresso Mocha"),        TEXT("#3E2F29"), ECountyVehModPaintFinish::Metallic,    55000,  false },
		{ TEXT("EC-022"), TEXT("Forest Pine Green"),     TEXT("#264334"), ECountyVehModPaintFinish::Metallic,    55000,  false },
		{ TEXT("EC-023"), TEXT("British Racing Green"),  TEXT("#123929"), ECountyVehModPaintFinish::Pearlescent, 125000, true  },
		{ TEXT("EC-024"), TEXT("Sage Field Green"),      TEXT("#6B7D65"), ECountyVehModPaintFinish::Matte,       95000,  false },
		{ TEXT("EC-025"), TEXT("Signal Viper Green"),    TEXT("#3A9B43"), ECountyVehModPaintFinish::Solid,       85000,  false },
		{ TEXT("EC-026"), TEXT("Deep Ocean Teal"),       TEXT("#1D5E69"), ECountyVehModPaintFinish::Metallic,    65000,  false },
		{ TEXT("EC-027"), TEXT("County Fleet Blue"),     TEXT("#224C84"), ECountyVehModPaintFinish::Solid,       0,      false },
		{ TEXT("EC-028"), TEXT("Midnight Sapphire"),     TEXT("#142240"), ECountyVehModPaintFinish::Metallic,    65000,  false },
		{ TEXT("EC-029"), TEXT("Laguna Electric Blue"),  TEXT("#1E76C8"), ECountyVehModPaintFinish::Pearlescent, 120000, true  },
		{ TEXT("EC-030"), TEXT("Glacier Ice Blue"),      TEXT("#8DB4CE"), ECountyVehModPaintFinish::Metallic,    45000,  false },
		{ TEXT("EC-031"), TEXT("Cavalry Slate Blue"),    TEXT("#485F75"), ECountyVehModPaintFinish::Satin,       80000,  false },
		{ TEXT("EC-032"), TEXT("Royal Plum Pearl"),      TEXT("#45234A"), ECountyVehModPaintFinish::Pearlescent, 130000, true  },
		{ TEXT("EC-033"), TEXT("Midnight Amethyst"),     TEXT("#2E1D3B"), ECountyVehModPaintFinish::Metallic,    95000,  false },
		{ TEXT("EC-034"), TEXT("Two-Tone Heritage"),     TEXT("#1D344E"), ECountyVehModPaintFinish::TwoTone,     175000, true  }
	};

	static const TCHAR* BlockedPlateWords[] =
	{
		TEXT("FUCK"), TEXT("SHIT"), TEXT("DAMN"), TEXT("CUNT"), TEXT("DICK"),
		TEXT("SLUT"), TEXT("WHOR"), TEXT("NAZI"), TEXT("HATE"), TEXT("KYS"),
		TEXT("PORN"), TEXT("RAPE"), TEXT("ASSH"), TEXT("BICH"), TEXT("BTCH"),
		TEXT("FAG"),  TEXT("NIGG")
	};

	static const TCHAR* ReservedPlatePrefixes[] =
	{
		TEXT("GOV"), TEXT("PD"), TEXT("EMS"), TEXT("FD"), TEXT("ADMIN"), TEXT("POL")
	};

	struct FRimSpec
	{
		const TCHAR* Name;
		float WeightDeltaKg;
		int64 BaseCostCents;
	};

	static FRimSpec GetRimSpec(ECountyVehModRimStyle Style)
	{
		switch (Style)
		{
		case ECountyVehModRimStyle::Steelie:          return { TEXT("Utility Steelie"),      4.5f,  32000  };
		case ECountyVehModRimStyle::FiveSpokeClassic: return { TEXT("5-Spoke Classic"),      0.0f,  95000  };
		case ECountyVehModRimStyle::MultiSpokeMesh:   return { TEXT("Multi-Spoke Mesh"),    -1.2f,  145000 };
		case ECountyVehModRimStyle::SplitTenSpoke:    return { TEXT("Split 10-Spoke"),      -1.8f,  165000 };
		case ECountyVehModRimStyle::DeepDishRetro:    return { TEXT("Deep-Dish Retro"),      1.6f,  155000 };
		case ECountyVehModRimStyle::ForgedTrack:      return { TEXT("Forged Track"),        -6.8f,  340000 };
		case ECountyVehModRimStyle::AeroTurbine:      return { TEXT("Aero Turbine"),        -2.4f,  185000 };
		case ECountyVehModRimStyle::OffroadBeadlock:  return { TEXT("Offroad Beadlock"),     7.5f,  210000 };
		case ECountyVehModRimStyle::ChromeLuxury:     return { TEXT("Chrome Luxury"),        5.8f,  275000 };
		case ECountyVehModRimStyle::RallyBronze:      return { TEXT("Rally Bronze"),        -4.2f,  195000 };
		case ECountyVehModRimStyle::CarbonBlade:      return { TEXT("Carbon Aero Blade"),   -11.5f, 680000 };
		case ECountyVehModRimStyle::HeavyDutyDually:  return { TEXT("Heavy-Duty Dually"),   14.0f,  240000 };
		default:                                      return { TEXT("5-Spoke Classic"),      0.0f,  95000  };
		}
	}

	struct FAeroSpec
	{
		float Downforce100N;
		float DragDelta;
		float WeightKg;
		int64 PartsCents;
		int64 LaborCents;
	};

	static FAeroSpec GetAeroSpec(ECountyVehModAeroStyle Style)
	{
		switch (Style)
		{
		case ECountyVehModAeroStyle::None:       return { 0.0f,   0.000f, 0.0f,  0,      0     };
		case ECountyVehModAeroStyle::LipSpoiler: return { 18.0f,  0.004f, 1.8f,  24000,  9500  };
		case ECountyVehModAeroStyle::Ducktail:   return { 34.0f,  0.009f, 3.2f,  48000,  16000 };
		case ECountyVehModAeroStyle::StreetWing: return { 72.0f,  0.022f, 5.5f,  92000,  22000 };
		case ECountyVehModAeroStyle::GTWing:     return { 165.0f, 0.048f, 8.0f,  185000, 38000 };
		case ECountyVehModAeroStyle::ActiveAero: return { 125.0f, 0.012f, 14.0f, 360000, 65000 };
		case ECountyVehModAeroStyle::RoofRack:   return { -10.0f, 0.055f, 18.5f, 68000,  18000 };
		default:                                 return { 0.0f,   0.000f, 0.0f,  0,      0     };
		}
	}

	struct FExhaustSpec
	{
		float HpMultDelta;
		float PitchMult;
		float GainDb;
		float NoiseDb;
		float WeightDeltaKg;
		int64 PartsCents;
		int64 LaborCents;
	};

	static FExhaustSpec GetExhaustSpec(ECountyVehModExhaustStyle Style)
	{
		switch (Style)
		{
		case ECountyVehModExhaustStyle::Stock:           return { 0.000f, 1.00f, 0.0f,  72.0f,  0.0f,  0,      0     };
		case ECountyVehModExhaustStyle::AxleBack:        return { 0.018f, 1.04f, 3.0f,  81.0f, -2.5f,  68000,  21000 };
		case ECountyVehModExhaustStyle::CatBack:         return { 0.042f, 1.07f, 5.5f,  87.0f, -4.8f,  145000, 38000 };
		case ECountyVehModExhaustStyle::DualPerformance: return { 0.055f, 0.96f, 6.5f,  91.0f, -3.5f,  185000, 48000 };
		case ECountyVehModExhaustStyle::TitaniumTrack:   return { 0.072f, 1.15f, 8.5f,  98.0f, -11.5f, 380000, 52000 };
		case ECountyVehModExhaustStyle::StraightPipe:    return { 0.080f, 1.12f, 12.0f, 108.0f, -14.0f, 95000,  34000 };
		case ECountyVehModExhaustStyle::EVSilent:        return { 0.000f, 0.85f, -6.0f, 58.0f,  0.0f,  0,      0     };
		default:                                         return { 0.000f, 1.00f, 0.0f,  72.0f,  0.0f,  0,      0     };
		}
	}

	struct FTuneSpec
	{
		float HpMult;
		float TorqueMult;
		float BoostPsi;
		float FuelMult;
		float ReliabilityMult;
		float WeightDeltaKg;
		bool bEmissionsLegal;
		int64 PartsCents;
		int64 LaborCents;
	};

	static FTuneSpec GetTuneSpec(ECountyVehModEngineTune Tune)
	{
		switch (Tune)
		{
		case ECountyVehModEngineTune::Stock:        return { 1.00f, 1.00f, 0.0f,  1.00f, 1.00f, 0.0f,  true,  0,      0      };
		case ECountyVehModEngineTune::Eco:          return { 0.92f, 0.96f, 0.0f,  0.86f, 1.08f, 0.0f,  true,  39000,  14000  };
		case ECountyVehModEngineTune::Street:       return { 1.10f, 1.12f, 0.0f,  1.04f, 0.96f, 0.0f,  true,  85000,  22000  };
		case ECountyVehModEngineTune::Sport:        return { 1.22f, 1.20f, 4.0f,  1.14f, 0.88f, 4.0f,  true,  175000, 46000  };
		case ECountyVehModEngineTune::Track:        return { 1.38f, 1.30f, 8.0f,  1.28f, 0.74f, 6.0f,  false, 340000, 88000  };
		case ECountyVehModEngineTune::Turbo:        return { 1.52f, 1.56f, 14.5f, 1.32f, 0.72f, 28.0f, false, 580000, 165000 };
		case ECountyVehModEngineTune::Supercharger: return { 1.62f, 1.65f, 12.0f, 1.40f, 0.70f, 42.0f, false, 720000, 195000 };
		default:                                    return { 1.00f, 1.00f, 0.0f,  1.00f, 1.00f, 0.0f,  true,  0,      0      };
		}
	}

	struct FBrakeSpec
	{
		float StopDistanceMult;
		float FadeBonusC;
		float WeightDeltaKg;
		int64 PartsCents;
		int64 LaborCents;
	};

	static FBrakeSpec GetBrakeSpec(ECountyVehModBrakeKit Kit)
	{
		switch (Kit)
		{
		case ECountyVehModBrakeKit::Stock:         return { 1.00f, 0.0f,   0.0f,  0,      0     };
		case ECountyVehModBrakeKit::CeramicStreet: return { 0.94f, 65.0f, -1.5f,  68000,  28000 };
		case ECountyVehModBrakeKit::SlottedSport:  return { 0.89f, 115.0f, -0.5f,  135000, 38000 };
		case ECountyVehModBrakeKit::BigBrakeKit:   return { 0.82f, 185.0f,  4.0f,  295000, 72000 };
		case ECountyVehModBrakeKit::CarbonCeramic: return { 0.76f, 340.0f, -14.0f, 920000, 110000 };
		default:                                   return { 1.00f, 0.0f,   0.0f,  0,      0     };
		}
	}

	struct FTireSpec
	{
		float Dry;
		float Wet;
		float Snow;
		float Offroad;
		float MpgMult;
		float NoiseDbDelta;
		bool bStreetLegal;
		int64 SetCostCents;
		int64 InstallCents;
	};

	static FTireSpec GetTireSpec(ECountyVehModTireCompound Compound)
	{
		switch (Compound)
		{
		case ECountyVehModTireCompound::AllSeason: return { 1.00f, 0.96f, 0.72f, 0.78f, 1.00f, 0.0f, true,  68000,  14000 };
		case ECountyVehModTireCompound::Summer:    return { 1.16f, 1.02f, 0.28f, 0.62f, 0.96f, 1.5f, true,  112000, 16000 };
		case ECountyVehModTireCompound::Winter:    return { 0.88f, 1.04f, 1.38f, 0.86f, 0.93f, 2.5f, true,  96000,  15000 };
		case ECountyVehModTireCompound::OffRoad:   return { 0.84f, 0.80f, 1.08f, 1.42f, 0.87f, 6.5f, true,  134000, 18000 };
		case ECountyVehModTireCompound::Slick:     return { 1.44f, 0.34f, 0.12f, 0.30f, 0.92f, 4.0f, false, 185000, 22000 };
		default:                                   return { 1.00f, 0.96f, 0.72f, 0.78f, 1.00f, 0.0f, true,  68000,  14000 };
		}
	}

	static int64 GetPaintFinishCostCents(ECountyVehModPaintFinish Finish)
	{
		switch (Finish)
		{
		case ECountyVehModPaintFinish::Solid:       return 0;
		case ECountyVehModPaintFinish::Metallic:    return 55000;
		case ECountyVehModPaintFinish::Pearlescent: return 125000;
		case ECountyVehModPaintFinish::Matte:       return 165000;
		case ECountyVehModPaintFinish::Satin:       return 115000;
		case ECountyVehModPaintFinish::Chrome:      return 395000;
		case ECountyVehModPaintFinish::TwoTone:     return 175000;
		default:                                    return 0;
		}
	}

	static int64 GetSuspensionCostCents(ECountyVehModSuspensionPreset Preset, int64& OutLaborCents)
	{
		switch (Preset)
		{
		case ECountyVehModSuspensionPreset::Comfort:         OutLaborCents = 42000; return 95000;
		case ECountyVehModSuspensionPreset::Stock:           OutLaborCents = 0;     return 0;
		case ECountyVehModSuspensionPreset::LoweringSprings: OutLaborCents = 46000; return 54000;
		case ECountyVehModSuspensionPreset::CoiloverTrack:   OutLaborCents = 68000; return 235000;
		case ECountyVehModSuspensionPreset::OffroadLift:     OutLaborCents = 92000; return 285000;
		default:                                             OutLaborCents = 0;     return 0;
		}
	}

	static int64 GetHornCostCents(ECountyVehModHornStyle Horn, bool& bOutStreetLegal)
	{
		bOutStreetLegal = (Horn != ECountyVehModHornStyle::TrainHorn);
		switch (Horn)
		{
		case ECountyVehModHornStyle::Standard:      return 0;
		case ECountyVehModHornStyle::CompactBeep:   return 9500;
		case ECountyVehModHornStyle::DualToneEuro:  return 16500;
		case ECountyVehModHornStyle::MuscleClassic: return 22000;
		case ECountyVehModHornStyle::AirHorn:       return 38000;
		case ECountyVehModHornStyle::TrainHorn:     return 74000;
		case ECountyVehModHornStyle::MusicalChime:  return 45000;
		default:                                    return 0;
		}
	}

	static int32 HexNibble(TCHAR Ch)
	{
		if (Ch >= TEXT('0') && Ch <= TEXT('9')) return Ch - TEXT('0');
		if (Ch >= TEXT('a') && Ch <= TEXT('f')) return 10 + (Ch - TEXT('a'));
		if (Ch >= TEXT('A') && Ch <= TEXT('F')) return 10 + (Ch - TEXT('A'));
		return -1;
	}
} // namespace CountyVehModData

FLinearColor UCountyVehicleCustomizationLibrary::HexToLinearColor(const FString& HexCode)
{
	FString Clean = HexCode;
	Clean.TrimStartAndEndInline();
	if (Clean.StartsWith(TEXT("#")))
	{
		Clean.RightChopInline(1, EAllowShrinking::No);
	}
	if (Clean.Len() != 6)
	{
		return FLinearColor::White;
	}

	const int32 R = (CountyVehModData::HexNibble(Clean[0]) << 4) | FMath::Max(0, CountyVehModData::HexNibble(Clean[1]));
	const int32 G = (CountyVehModData::HexNibble(Clean[2]) << 4) | FMath::Max(0, CountyVehModData::HexNibble(Clean[3]));
	const int32 B = (CountyVehModData::HexNibble(Clean[4]) << 4) | FMath::Max(0, CountyVehModData::HexNibble(Clean[5]));
	return FLinearColor(FColor(static_cast<uint8>(FMath::Clamp(R, 0, 255)), static_cast<uint8>(FMath::Clamp(G, 0, 255)), static_cast<uint8>(FMath::Clamp(B, 0, 255)), 255));
}

TArray<FCountyVehModPaintSwatch> UCountyVehicleCustomizationLibrary::GetFactoryPaintPalette()
{
	const int32 Count = UE_ARRAY_COUNT(CountyVehModData::FactoryPalette);
	TArray<FCountyVehModPaintSwatch> Result;
	Result.Reserve(Count);

	for (int32 Idx = 0; Idx < Count; ++Idx)
	{
		const CountyVehModData::FPaintPaletteRaw& Raw = CountyVehModData::FactoryPalette[Idx];
		FCountyVehModPaintSwatch Swatch;
		Swatch.Code = Raw.Code;
		Swatch.DisplayName = Raw.Name;
		Swatch.HexCode = Raw.Hex;
		Swatch.LinearColor = HexToLinearColor(Raw.Hex);
		Swatch.DefaultFinish = Raw.Finish;
		Swatch.UpchargeCents = Raw.UpchargeCents;
		Swatch.bPremiumEdition = Raw.bPremium;
		Result.Add(Swatch);
	}
	return Result;
}

bool UCountyVehicleCustomizationLibrary::FindPaintSwatchByCode(const FString& Code, FCountyVehModPaintSwatch& OutSwatch)
{
	const TArray<FCountyVehModPaintSwatch> Palette = GetFactoryPaintPalette();
	for (const FCountyVehModPaintSwatch& Swatch : Palette)
	{
		if (Swatch.Code.Equals(Code, ESearchCase::IgnoreCase))
		{
			OutSwatch = Swatch;
			return true;
		}
	}
	return false;
}

FCountyVehModPaintShaderParams UCountyVehicleCustomizationLibrary::ComputePaintShaderParams(
	ECountyVehModPaintFinish Finish,
	const FLinearColor& PrimaryColor,
	const FLinearColor& SecondaryColor,
	float ClearCoatIntensity)
{
	FCountyVehModPaintShaderParams Params;
	const float Coat = FMath::Clamp(ClearCoatIntensity, 0.0f, 1.0f);
	Params.PrimaryColor = PrimaryColor;
	Params.SecondaryColor = SecondaryColor;

	switch (Finish)
	{
	case ECountyVehModPaintFinish::Solid:
		Params.Metallic = 0.05f;
		Params.Roughness = 0.24f;
		Params.ClearCoat = 0.78f * Coat;
		Params.ClearCoatRoughness = 0.09f;
		break;
	case ECountyVehModPaintFinish::Metallic:
		Params.Metallic = 0.72f;
		Params.Roughness = 0.22f;
		Params.ClearCoat = 0.92f * Coat;
		Params.ClearCoatRoughness = 0.07f;
		break;
	case ECountyVehModPaintFinish::Pearlescent:
		Params.Metallic = 0.58f;
		Params.Roughness = 0.18f;
		Params.ClearCoat = 1.00f * Coat;
		Params.ClearCoatRoughness = 0.05f;
		Params.PearlescentShift = 0.65f;
		break;
	case ECountyVehModPaintFinish::Matte:
		Params.Metallic = 0.12f;
		Params.Roughness = 0.78f;
		Params.ClearCoat = 0.05f * Coat;
		Params.ClearCoatRoughness = 0.65f;
		break;
	case ECountyVehModPaintFinish::Satin:
		Params.Metallic = 0.35f;
		Params.Roughness = 0.46f;
		Params.ClearCoat = 0.25f * Coat;
		Params.ClearCoatRoughness = 0.32f;
		break;
	case ECountyVehModPaintFinish::Chrome:
		Params.Metallic = 1.00f;
		Params.Roughness = 0.04f;
		Params.ClearCoat = 1.00f;
		Params.ClearCoatRoughness = 0.02f;
		break;
	case ECountyVehModPaintFinish::TwoTone:
		Params.Metallic = 0.62f;
		Params.Roughness = 0.22f;
		Params.ClearCoat = 0.90f * Coat;
		Params.ClearCoatRoughness = 0.07f;
		Params.bTwoToneActive = true;
		break;
	}
	return Params;
}

FString UCountyVehicleCustomizationLibrary::GetRimStyleDisplayName(ECountyVehModRimStyle Style)
{
	return CountyVehModData::GetRimSpec(Style).Name;
}

FCountyVehModPlateValidation UCountyVehicleCustomizationLibrary::ValidateLicensePlate(const FString& RawPlate)
{
	FCountyVehModPlateValidation Out;
	FString Normalized = RawPlate;
	Normalized.TrimStartAndEndInline();
	Normalized = Normalized.ToUpper();

	if (Normalized.Len() < 2 || Normalized.Len() > 8)
	{
		Out.RejectionReason = TEXT("License plate must be between 2 and 8 characters long.");
		return Out;
	}

	int32 AlphaNumCount = 0;
	for (int32 Idx = 0; Idx < Normalized.Len(); ++Idx)
	{
		const TCHAR Ch = Normalized[Idx];
		const bool bAlphaNum = (Ch >= TEXT('A') && Ch <= TEXT('Z')) || (Ch >= TEXT('0') && Ch <= TEXT('9'));
		const bool bSeparator = (Ch == TEXT(' ') || Ch == TEXT('-'));
		if (!bAlphaNum && !bSeparator)
		{
			Out.RejectionReason = TEXT("License plate may only contain letters A-Z, digits 0-9, spaces, or hyphens.");
			return Out;
		}
		if (bAlphaNum)
		{
			++AlphaNumCount;
		}
	}

	if (AlphaNumCount < 2)
	{
		Out.RejectionReason = TEXT("License plate must contain at least 2 letters or digits.");
		return Out;
	}

	// Build stripped string to catch obfuscated spacing like "F U C K"
	FString Compact;
	for (int32 Idx = 0; Idx < Normalized.Len(); ++Idx)
	{
		const TCHAR Ch = Normalized[Idx];
		if (Ch != TEXT(' ') && Ch != TEXT('-'))
		{
			Compact.AppendChar(Ch);
		}
	}

	// Basic leetspeak normalization for profanity filtering
	FString Unleet = Compact;
	Unleet.ReplaceInline(TEXT("0"), TEXT("O"));
	Unleet.ReplaceInline(TEXT("1"), TEXT("I"));
	Unleet.ReplaceInline(TEXT("3"), TEXT("E"));
	Unleet.ReplaceInline(TEXT("4"), TEXT("A"));
	Unleet.ReplaceInline(TEXT("5"), TEXT("S"));
	Unleet.ReplaceInline(TEXT("7"), TEXT("T"));

	for (const TCHAR* Word : CountyVehModData::BlockedPlateWords)
	{
		if (Compact.Contains(Word) || Unleet.Contains(Word))
		{
			Out.RejectionReason = TEXT("License plate violates county decency guidelines.");
			return Out;
		}
	}

	for (const TCHAR* Prefix : CountyVehModData::ReservedPlatePrefixes)
	{
		if (Compact.StartsWith(Prefix))
		{
			Out.RejectionReason = FString::Printf(TEXT("Prefix '%s' is reserved for official county vehicles."), Prefix);
			return Out;
		}
	}

	Out.bIsValid = true;
	Out.NormalizedPlate = Normalized;
	Out.FeeCents = 7500; // $75 vanity plate registration fee
	return Out;
}

FCountyVehModPerformanceReport UCountyVehicleCustomizationLibrary::ComputePerformanceReport(
	const FCountyVehModBaseSpecs& BaseSpecs,
	const FCountyVehModLoadout& Loadout,
	float LegalMaxTintPercent,
	float LegalMaxExhaustDb)
{
	FCountyVehModPerformanceReport Report;

	const CountyVehModData::FRimSpec Rim = CountyVehModData::GetRimSpec(Loadout.RimStyle);
	const CountyVehModData::FAeroSpec Aero = CountyVehModData::GetAeroSpec(Loadout.AeroStyle);
	const CountyVehModData::FExhaustSpec Exhaust = CountyVehModData::GetExhaustSpec(Loadout.ExhaustStyle);
	const CountyVehModData::FTuneSpec Tune = CountyVehModData::GetTuneSpec(Loadout.EngineTune);
	const CountyVehModData::FBrakeSpec Brake = CountyVehModData::GetBrakeSpec(Loadout.BrakeKit);
	const CountyVehModData::FTireSpec Tire = CountyVehModData::GetTireSpec(Loadout.TireCompound);

	// Rim size penalty/bonus relative to 17" x 8.0" baseline
	const float RimSizeDeltaKg = (static_cast<float>(Loadout.RimDiameterInches - 17) * 1.4f + (Loadout.RimWidthInches - 8.0f) * 1.1f) * 4.0f;
	const float EffWeightKg = FMath::Max(700.0f,
		BaseSpecs.BaseCurbWeightKg
		+ Rim.WeightDeltaKg
		+ RimSizeDeltaKg
		+ Aero.WeightKg
		+ (BaseSpecs.bIsElectric ? 0.0f : Exhaust.WeightDeltaKg)
		+ (BaseSpecs.bIsElectric ? 0.0f : Tune.WeightDeltaKg)
		+ Brake.WeightDeltaKg);

	const float ExhaustHpMult = BaseSpecs.bIsElectric ? 1.0f : (1.0f + Exhaust.HpMultDelta);
	const float TuneHpMult = BaseSpecs.bIsElectric ? FMath::Lerp(1.0f, Tune.HpMult, 0.35f) : Tune.HpMult;
	const float TuneTqMult = BaseSpecs.bIsElectric ? FMath::Lerp(1.0f, Tune.TorqueMult, 0.35f) : Tune.TorqueMult;

	Report.EffectiveHorsepower = FMath::RoundToInt(static_cast<float>(BaseSpecs.BaseHorsepower) * TuneHpMult * ExhaustHpMult);
	Report.EffectiveTorqueNm = FMath::RoundToInt(static_cast<float>(BaseSpecs.BaseTorqueNm) * TuneTqMult * (1.0f + (ExhaustHpMult - 1.0f) * 0.7f));
	Report.EffectiveCurbWeightKg = EffWeightKg;
	Report.PeakBoostPsi = BaseSpecs.bIsElectric ? 0.0f : Tune.BoostPsi;

	// Aero drag & downforce
	const float RideHeightDragDelta = Loadout.RideHeightDeltaCm * 0.0025f;
	Report.EffectiveDragCoefficient = FMath::Clamp(BaseSpecs.BaseDragCoefficient + Aero.DragDelta + RideHeightDragDelta, 0.19f, 0.65f);
	Report.DownforceAt100KmhN = Aero.Downforce100N;

	// Power-to-weight 0-60 mph & quarter mile approximations with traction & tire grip
	const float BasePtw = FMath::Max(static_cast<float>(BaseSpecs.BaseHorsepower), 50.0f) / FMath::Max(BaseSpecs.BaseCurbWeightKg, 600.0f);
	const float EffPtw = FMath::Max(static_cast<float>(Report.EffectiveHorsepower), 50.0f) / EffWeightKg;
	const float TractionScale = FMath::Clamp(BaseSpecs.DrivetrainTractionBonus * FMath::Lerp(1.0f, Tire.Dry, 0.35f), 0.75f, 1.35f);
	const float RawBase060 = 1.02f / FMath::Pow(BasePtw, 0.72f);
	Report.ZeroTo60MphSec = FMath::Clamp(RawBase060 * FMath::Pow(BasePtw / EffPtw, 0.68f) / FMath::Pow(TractionScale, 0.45f), 1.9f, 18.0f);
	Report.ZeroTo100KmhSec = Report.ZeroTo60MphSec * 1.045f;
	Report.QuarterMileSec = FMath::Clamp(8.2f + Report.ZeroTo60MphSec * 1.02f, 8.8f, 23.0f);

	// Top speed scales cube-root of (power / drag)
	const float SpeedRatio = FMath::Pow((static_cast<float>(Report.EffectiveHorsepower) / FMath::Max(static_cast<float>(BaseSpecs.BaseHorsepower), 50.0f))
		* (BaseSpecs.BaseDragCoefficient / Report.EffectiveDragCoefficient), 1.0f / 3.0f);
	Report.EstimatedTopSpeedKmh = FMath::Clamp(BaseSpecs.BaseTopSpeedKmh * SpeedRatio, 110.0f, 440.0f);

	// Fuel economy impacted by tune, weight, drag, and tires
	const float WeightFuelFactor = FMath::Pow(BaseSpecs.BaseCurbWeightKg / EffWeightKg, 0.45f);
	const float DragFuelFactor = FMath::Pow(BaseSpecs.BaseDragCoefficient / Report.EffectiveDragCoefficient, 0.30f);
	const float EffMpg = BaseSpecs.BaseMpgCombined * WeightFuelFactor * DragFuelFactor * Tire.MpgMult / Tune.FuelMult;
	Report.EstimatedMpgCombined = FMath::Clamp(EffMpg, 6.0f, 140.0f);
	Report.EstimatedLitersPer100Km = 235.214583f / Report.EstimatedMpgCombined;

	// Braking & cornering
	Report.Braking100To0M = FMath::Clamp(BaseSpecs.BaseBraking100To0M * Brake.StopDistanceMult * (EffWeightKg / BaseSpecs.BaseCurbWeightKg) / FMath::Lerp(1.0f, Tire.Dry, 0.45f), 22.0f, 65.0f);
	const float SuspGripBonus = 1.0f + FMath::Clamp((Loadout.SpringRateMultiplier - 1.0f) * 0.08f, -0.05f, 0.08f)
		- FMath::Clamp(Loadout.RideHeightDeltaCm * 0.012f, -0.04f, 0.14f);
	const float AeroGripBonus = 1.0f + FMath::Clamp(Report.DownforceAt100KmhN / 1200.0f, 0.0f, 0.14f);
	Report.LateralG = FMath::Clamp(BaseSpecs.BaseLateralG * FMath::Lerp(1.0f, Tire.Dry, 0.6f) * SuspGripBonus * AeroGripBonus, 0.55f, 1.55f);

	Report.BrakeFadeThresholdBonusC = Brake.FadeBonusC;
	Report.TireGripDry = Tire.Dry;
	Report.TireGripWet = Tire.Wet;
	Report.TireGripSnow = Tire.Snow;
	Report.TireGripOffroad = Tire.Offroad;
	Report.ReliabilityMultiplier = FMath::Clamp(Tune.ReliabilityMult * (Loadout.SpringRateMultiplier > 1.6f ? 0.94f : 1.0f), 0.5f, 1.15f);

	// Audio
	Report.ExhaustPitchMultiplier = BaseSpecs.bIsElectric ? 0.85f : Exhaust.PitchMult;
	Report.ExhaustGainDb = BaseSpecs.bIsElectric ? -6.0f : Exhaust.GainDb;
	Report.EstimatedNoiseDb = (BaseSpecs.bIsElectric ? 58.0f : Exhaust.NoiseDb) + Tire.NoiseDbDelta * 0.45f;

	// Legality compliance checks
	Report.bWindowTintLegal = (Loadout.WindowTintPercent <= LegalMaxTintPercent);
	Report.bExhaustNoiseLegal = BaseSpecs.bIsElectric || (Exhaust.NoiseDb <= LegalMaxExhaustDb);
	Report.bTiresStreetLegal = Tire.bStreetLegal;
	Report.bSuspensionHeightLegal = (Loadout.RideHeightDeltaCm >= -4.5f && Loadout.RideHeightDeltaCm <= 8.5f);
	Report.bEmissionsLegal = BaseSpecs.bIsElectric || Tune.bEmissionsLegal;

	bool bHornLegal = true;
	const int64 HornCostCents = CountyVehModData::GetHornCostCents(Loadout.HornStyle, bHornLegal);
	Report.bHornStreetLegal = bHornLegal;

	if (!Report.bWindowTintLegal)       Report.LegalViolations.Add(FString::Printf(TEXT("Window tint %.0f%% exceeds legal limit (%.0f%%)."), Loadout.WindowTintPercent, LegalMaxTintPercent));
	if (!Report.bExhaustNoiseLegal)     Report.LegalViolations.Add(FString::Printf(TEXT("Exhaust noise %.0f dB exceeds %.0f dB ordinance."), Exhaust.NoiseDb, LegalMaxExhaustDb));
	if (!Report.bTiresStreetLegal)      Report.LegalViolations.Add(TEXT("Track slick tires are not DOT street-legal."));
	if (!Report.bSuspensionHeightLegal) Report.LegalViolations.Add(TEXT("Ride height modification violates bumper-height code."));
	if (!Report.bEmissionsLegal)        Report.LegalViolations.Add(TEXT("Engine tune lacks street emissions certification."));
	if (!Report.bHornStreetLegal)       Report.LegalViolations.Add(TEXT("Locomotive train horn is prohibited on public roads."));
	Report.bStreetLegal = (Report.LegalViolations.Num() == 0);

	// Cost tally & resale retention
	const int64 PaintCostCents = CountyVehModData::GetPaintFinishCostCents(Loadout.PaintFinish);
	const int64 RimCostCents = Rim.BaseCostCents + FMath::Max(0, Loadout.RimDiameterInches - 17) * 18000;
	const int64 TintCostCents = (Loadout.WindowTintPercent > 1.0f) ? FMath::RoundToInt64(22000.0 + Loadout.WindowTintPercent * 400.0) : 0;
	int64 SuspLaborCents = 0;
	const int64 SuspPartsCents = CountyVehModData::GetSuspensionCostCents(Loadout.SuspensionPreset, SuspLaborCents);

	const int64 TireParts = (Loadout.TireCompound == ECountyVehModTireCompound::AllSeason) ? 0 : Tire.SetCostCents;
	const int64 TireLabor = (Loadout.TireCompound == ECountyVehModTireCompound::AllSeason) ? 0 : Tire.InstallCents;

	Report.TotalPartsCostCents = PaintCostCents + RimCostCents + TintCostCents + Aero.PartsCents
		+ (BaseSpecs.bIsElectric ? 0 : Exhaust.PartsCents) + SuspPartsCents
		+ (BaseSpecs.bIsElectric ? 0 : Tune.PartsCents) + Brake.PartsCents + TireParts + HornCostCents;
	Report.TotalInstallLaborCents = Aero.LaborCents + (BaseSpecs.bIsElectric ? 0 : Exhaust.LaborCents)
		+ SuspLaborCents + (BaseSpecs.bIsElectric ? 0 : Tune.LaborCents) + Brake.LaborCents + TireLabor
		+ ((Rim.BaseCostCents > 0) ? 16000 : 0) + ((PaintCostCents > 0) ? 45000 : 0);
	Report.TotalModValueCents = Report.TotalPartsCostCents + Report.TotalInstallLaborCents;

	// Mod resale retention: OEM+ functional upgrades hold ~40%, heavy/illegal builds hold ~12%
	const float RetentionRate = Report.bStreetLegal ? 0.36f : 0.14f;
	Report.RetainedResaleModValueCents = FMath::RoundToInt64(static_cast<double>(Report.TotalModValueCents) * RetentionRate);
	return Report;
}

int64 UCountyVehicleCustomizationLibrary::ComputeResaleDepreciationCents(
	int64 BaseMsrpCents,
	float AgeYears,
	float OdometerKm,
	int32 ConditionBps,
	int64 ModCostCents,
	bool bHasIllegalMods)
{
	if (BaseMsrpCents <= 0)
	{
		return 0;
	}

	const float ClampedAge = FMath::Clamp(AgeYears, 0.0f, 35.0f);
	// Year 1 steepest drop (18%), subsequent years compound at ~12.5% down to 14% residual floor
	float AgeMult = 1.0f;
	if (ClampedAge <= 1.0f)
	{
		AgeMult = 1.0f - 0.18f * ClampedAge;
	}
	else
	{
		AgeMult = 0.82f * FMath::Pow(0.875f, ClampedAge - 1.0f);
	}
	AgeMult = FMath::Max(AgeMult, 0.14f);

	// Expected annual mileage ~19,300 km (~12,000 mi/yr)
	const float ExpectedKm = FMath::Max(8000.0f, ClampedAge * 19300.0f);
	const float MileageDeltaRatio = (FMath::Max(0.0f, OdometerKm) - ExpectedKm) / 100000.0f;
	const float MileageMult = FMath::Clamp(1.0f - MileageDeltaRatio * 0.16f, 0.45f, 1.14f);

	const float CondMult = FMath::Clamp(static_cast<float>(ConditionBps) / 10000.0f, 0.18f, 1.05f);
	const double DepreciatedBase = static_cast<double>(BaseMsrpCents) * AgeMult * MileageMult * CondMult;

	const float ModRetention = bHasIllegalMods ? 0.12f : 0.34f;
	const double ModContribution = static_cast<double>(FMath::Max<int64>(0, ModCostCents)) * ModRetention;
	const double IllegalPenalty = bHasIllegalMods ? 0.90 : 1.00;

	return FMath::Max<int64>(50000, FMath::RoundToInt64((DepreciatedBase + ModContribution) * IllegalPenalty));
}

FCountyVehFinanceAppraisalResult UCountyVehicleCustomizationLibrary::AppraiseVehicle(const FCountyVehFinanceAppraisalInput& Input)
{
	FCountyVehFinanceAppraisalResult Out;
	const int64 DepreciatedBase = ComputeResaleDepreciationCents(
		Input.OriginalMsrpCents,
		Input.AgeYears,
		Input.OdometerKm,
		Input.ConditionBps,
		0,
		false);

	double TitleMult = 1.0;
	switch (Input.TitleStatus)
	{
	case ECountyVehFinanceTitleStatus::Clean:      TitleMult = 1.00; break;
	case ECountyVehFinanceTitleStatus::LienActive: TitleMult = 1.00; break;
	case ECountyVehFinanceTitleStatus::Rebuilt:    TitleMult = 0.72; break;
	case ECountyVehFinanceTitleStatus::Salvage:    TitleMult = 0.45; break;
	}

	const double AccidentMult = FMath::Clamp(1.0 - Input.ReportedAccidentCount * 0.085, 0.55, 1.0);
	const double ServiceMult = Input.bCompleteServiceHistory ? 1.04 : 0.96;
	const double DemandMult = FMath::Clamp(static_cast<double>(Input.MarketDemandMultiplier), 0.65, 1.45);
	const double IllegalPenalty = Input.bHasIllegalMods ? 0.91 : 1.0;

	Out.ModValueAddedCents = FMath::RoundToInt64(static_cast<double>(FMath::Max<int64>(0, Input.InstalledModCostCents)) * (Input.bHasIllegalMods ? 0.12 : 0.35));

	const double RetailDouble = (static_cast<double>(DepreciatedBase) * TitleMult * AccidentMult * ServiceMult * DemandMult * IllegalPenalty)
		+ static_cast<double>(Out.ModValueAddedCents);
	Out.RetailMarketValueCents = FMath::Max<int64>(100000, FMath::RoundToInt64(RetailDouble));
	Out.PrivatePartyValueCents = FMath::RoundToInt64(static_cast<double>(Out.RetailMarketValueCents) * 0.89);

	// Reconditioning cost rises when condition dips below showroom 9200 bps
	const int32 MissingCondBps = FMath::Max(0, 9200 - Input.ConditionBps);
	Out.ReconditioningDeductionCents = FMath::RoundToInt64(35000.0 + static_cast<double>(MissingCondBps) * 42.0);

	Out.TradeInOfferCents = FMath::Max<int64>(
		50000,
		FMath::RoundToInt64(static_cast<double>(Out.RetailMarketValueCents) * 0.79) - Out.ReconditioningDeductionCents);
	Out.WholesaleFloorCents = FMath::Max<int64>(
		40000,
		FMath::RoundToInt64(static_cast<double>(Out.TradeInOfferCents) * 0.86));
	Out.NetTradeInEquityCents = Out.TradeInOfferCents - FMath::Max<int64>(0, Input.OutstandingLoanPayoffCents);
	Out.EstimatedTaxCreditSavingsCents = (Out.TradeInOfferCents * static_cast<int64>(FMath::Max(0, Input.SalesTaxRateBps)) + 5000) / 10000;
	return Out;
}

ECountyVehFinanceCreditTier UCountyVehicleCustomizationLibrary::GetCreditTierForScore(int32 CreditScore)
{
	if (CreditScore >= 780) return ECountyVehFinanceCreditTier::SuperPrime;
	if (CreditScore >= 720) return ECountyVehFinanceCreditTier::Prime;
	if (CreditScore >= 660) return ECountyVehFinanceCreditTier::NearPrime;
	if (CreditScore >= 580) return ECountyVehFinanceCreditTier::Subprime;
	return ECountyVehFinanceCreditTier::DeepSubprime;
}

int32 UCountyVehicleCustomizationLibrary::GetBaselineAprBps(int32 CreditScore, bool bIsUsedVehicle)
{
	const int32 UsedBumpBps = bIsUsedVehicle ? 115 : 0;
	switch (GetCreditTierForScore(CreditScore))
	{
	case ECountyVehFinanceCreditTier::SuperPrime:   return 449 + UsedBumpBps;
	case ECountyVehFinanceCreditTier::Prime:        return 589 + UsedBumpBps;
	case ECountyVehFinanceCreditTier::NearPrime:    return 825 + UsedBumpBps;
	case ECountyVehFinanceCreditTier::Subprime:     return 1249 + UsedBumpBps;
	case ECountyVehFinanceCreditTier::DeepSubprime: return 1799 + UsedBumpBps;
	default:                                        return 825 + UsedBumpBps;
	}
}

FCountyVehFinanceLoanQuote UCountyVehicleCustomizationLibrary::CalculateLoanQuote(const FCountyVehFinanceLoanRequest& Request)
{
	FCountyVehFinanceLoanQuote Quote;
	Quote.CreditTier = GetCreditTierForScore(Request.CreditScore);
	Quote.TermMonths = Request.TermMonths;
	Quote.AprBps = (Request.OverrideAprBps > 0) ? Request.OverrideAprBps : GetBaselineAprBps(Request.CreditScore, Request.bIsUsedVehicle);

	if (Request.VehiclePriceCents <= 0)
	{
		Quote.StatusReason = TEXT("Vehicle price must be greater than zero.");
		return Quote;
	}

	if (Request.TermMonths < 12 || Request.TermMonths > 84)
	{
		Quote.StatusReason = TEXT("Loan term must be between 12 and 84 months.");
		return Quote;
	}

	const int64 TaxableAmount = FMath::Max<int64>(0, Request.VehiclePriceCents - FMath::Max<int64>(0, Request.TradeInTaxCreditCents));
	Quote.SalesTaxCents = (TaxableAmount * static_cast<int64>(FMath::Max(0, Request.SalesTaxRateBps)) + 5000) / 10000;
	Quote.TotalOutTheDoorCents = Request.VehiclePriceCents + Quote.SalesTaxCents + FMath::Max<int64>(0, Request.DocFeeCents);

	const int64 TotalCredits = FMath::Max<int64>(0, Request.DownPaymentCents) + Request.TradeInNetEquityCents;
	Quote.AmountFinancedCents = FMath::Max<int64>(0, Quote.TotalOutTheDoorCents - TotalCredits);
	Quote.LoanToValueRatio = static_cast<float>(Quote.AmountFinancedCents) / static_cast<float>(Request.VehiclePriceCents);

	if (Quote.AmountFinancedCents == 0)
	{
		Quote.bApproved = true;
		Quote.StatusReason = TEXT("Paid in full (no financing required).");
		return Quote;
	}

	// Lender max LTV caps scale by credit tier
	float MaxLtv = 1.25f;
	switch (Quote.CreditTier)
	{
	case ECountyVehFinanceCreditTier::SuperPrime:   MaxLtv = 1.30f; break;
	case ECountyVehFinanceCreditTier::Prime:        MaxLtv = 1.22f; break;
	case ECountyVehFinanceCreditTier::NearPrime:    MaxLtv = 1.15f; break;
	case ECountyVehFinanceCreditTier::Subprime:     MaxLtv = 1.05f; break;
	case ECountyVehFinanceCreditTier::DeepSubprime: MaxLtv = 0.92f; break;
	}

	if (Quote.LoanToValueRatio > MaxLtv)
	{
		Quote.StatusReason = FString::Printf(
			TEXT("Declined: LTV %.0f%% exceeds %.0f%% limit for credit tier. Increase down payment."),
			Quote.LoanToValueRatio * 100.0f, MaxLtv * 100.0f);
		return Quote;
	}

	const double MonthlyRate = (static_cast<double>(Quote.AprBps) / 10000.0) / 12.0;
	int64 BaseMonthlyCents = 0;
	if (MonthlyRate <= 0.0)
	{
		BaseMonthlyCents = (Quote.AmountFinancedCents + Request.TermMonths / 2) / Request.TermMonths;
	}
	else
	{
		const double Factor = FMath::Pow(1.0 + MonthlyRate, static_cast<double>(Request.TermMonths));
		const double Pmt = static_cast<double>(Quote.AmountFinancedCents) * (MonthlyRate * Factor) / (Factor - 1.0);
		BaseMonthlyCents = FMath::RoundToInt64(Pmt);
	}

	Quote.MonthlyPaymentCents = BaseMonthlyCents;
	Quote.AmortizationSchedule.Reserve(Request.TermMonths);

	int64 Balance = Quote.AmountFinancedCents;
	int64 SumInterest = 0;
	int64 SumPayments = 0;

	for (int32 Month = 1; Month <= Request.TermMonths; ++Month)
	{
		FCountyVehFinancePaymentRow Row;
		Row.MonthIndex = Month;
		Row.StartingBalanceCents = Balance;
		Row.InterestCents = FMath::RoundToInt64(static_cast<double>(Balance) * MonthlyRate);

		if (Month == Request.TermMonths)
		{
			// Exact reconciliation so principal sums strictly to AmountFinancedCents with 0 cents drift.
			Row.PrincipalCents = Balance;
			Row.PaymentCents = Row.PrincipalCents + Row.InterestCents;
		}
		else
		{
			Row.PrincipalCents = FMath::Clamp(BaseMonthlyCents - Row.InterestCents, static_cast<int64>(0), Balance);
			Row.PaymentCents = Row.PrincipalCents + Row.InterestCents;
		}

		Balance -= Row.PrincipalCents;
		Row.EndingBalanceCents = Balance;

		SumInterest += Row.InterestCents;
		SumPayments += Row.PaymentCents;
		Quote.AmortizationSchedule.Add(Row);
	}

	Quote.TotalInterestCents = SumInterest;
	Quote.TotalOfPaymentsCents = SumPayments;
	Quote.bApproved = true;
	Quote.StatusReason = TEXT("Approved");
	return Quote;
}

FCountyVehFinancePayoffQuote UCountyVehicleCustomizationLibrary::CalculateEarlyPayoff(
	const FCountyVehFinanceLoanQuote& Quote,
	int32 PaymentsCompleted,
	int32 DaysSinceLastPayment,
	int32 PrepaymentPenaltyBps)
{
	FCountyVehFinancePayoffQuote Out;
	const int32 TotalRows = Quote.AmortizationSchedule.Num();
	const int32 ClampedPaid = FMath::Clamp(PaymentsCompleted, 0, TotalRows);
	Out.PaymentsCompleted = ClampedPaid;

	if (TotalRows == 0 || ClampedPaid >= TotalRows)
	{
		return Out;
	}

	Out.RemainingPrincipalCents = (ClampedPaid == 0)
		? Quote.AmountFinancedCents
		: Quote.AmortizationSchedule[ClampedPaid - 1].EndingBalanceCents;

	const double DailyRate = (static_cast<double>(Quote.AprBps) / 10000.0) / 365.0;
	Out.AccruedInterestCents = FMath::RoundToInt64(static_cast<double>(Out.RemainingPrincipalCents) * DailyRate * FMath::Max(0, DaysSinceLastPayment));
	Out.PrepaymentFeeCents = (Out.RemainingPrincipalCents * static_cast<int64>(FMath::Clamp(PrepaymentPenaltyBps, 0, 500)) + 5000) / 10000;
	Out.TotalPayoffCents = Out.RemainingPrincipalCents + Out.AccruedInterestCents + Out.PrepaymentFeeCents;

	int64 RemainingScheduledInterest = 0;
	for (int32 Idx = ClampedPaid; Idx < TotalRows; ++Idx)
	{
		RemainingScheduledInterest += Quote.AmortizationSchedule[Idx].InterestCents;
	}
	Out.InterestSavedCents = FMath::Max<int64>(0, RemainingScheduledInterest - Out.AccruedInterestCents - Out.PrepaymentFeeCents);
	return Out;
}

int64 UCountyVehicleCustomizationLibrary::ComputeAuctionBuyerFeeCents(int64 HammerPriceCents)
{
	if (HammerPriceCents <= 0) return 0;
	if (HammerPriceCents < 500000)  return 27500;
	if (HammerPriceCents < 1000000) return 42500;
	if (HammerPriceCents < 2000000) return 57500;
	if (HammerPriceCents < 4000000) return 75000;
	return FMath::RoundToInt64(static_cast<double>(HammerPriceCents) * 0.025);
}

int64 UCountyVehicleCustomizationLibrary::ComputeAuctionSellerFeeCents(int64 HammerPriceCents)
{
	if (HammerPriceCents <= 0) return 0;
	if (HammerPriceCents < 1000000) return 22500;
	if (HammerPriceCents < 2500000) return 35000;
	return FMath::RoundToInt64(static_cast<double>(HammerPriceCents) * 0.0175);
}

void UCountyVehicleCustomizationLibrary::StartAuctionLot(FCountyVehFinanceAuctionLot& Lot)
{
	if (Lot.Status != ECountyVehFinanceAuctionStatus::Pending)
	{
		return;
	}
	Lot.Status = ECountyVehFinanceAuctionStatus::Active;
	Lot.CurrentBidCents = 0;
	Lot.HighBidderId.Empty();
	Lot.HighBidderProxyMaxCents = 0;
	Lot.ElapsedSeconds = 0.0f;
}

bool UCountyVehicleCustomizationLibrary::PlaceAuctionBid(
	FCountyVehFinanceAuctionLot& Lot,
	const FString& BidderId,
	int64 BidAmountCents,
	int64 MaxProxyBidCents,
	FString& OutReason)
{
	if (Lot.Status != ECountyVehFinanceAuctionStatus::Active)
	{
		OutReason = TEXT("Auction lot is not currently active.");
		return false;
	}
	if (BidderId.IsEmpty())
	{
		OutReason = TEXT("Bidder ID is required.");
		return false;
	}

	const int64 MinRequired = (Lot.CurrentBidCents == 0)
		? Lot.StartingBidCents
		: (Lot.CurrentBidCents + FMath::Max<int64>(100, Lot.MinIncrementCents));

	const int64 EffectiveMax = FMath::Max(BidAmountCents, MaxProxyBidCents);
	if (EffectiveMax < MinRequired)
	{
		OutReason = FString::Printf(TEXT("Bid must be at least $%.2f."), static_cast<double>(MinRequired) / 100.0);
		return false;
	}

	// Same high bidder raising their own proxy max
	if (Lot.HighBidderId == BidderId && Lot.CurrentBidCents > 0)
	{
		Lot.HighBidderProxyMaxCents = FMath::Max(Lot.HighBidderProxyMaxCents, EffectiveMax);
		OutReason = TEXT("Proxy maximum updated.");
		return true;
	}

	if (Lot.CurrentBidCents == 0)
	{
		Lot.CurrentBidCents = FMath::Max(BidAmountCents, Lot.StartingBidCents);
		Lot.HighBidderId = BidderId;
		Lot.HighBidderProxyMaxCents = EffectiveMax;
	}
	else if (EffectiveMax > Lot.HighBidderProxyMaxCents)
	{
		// Challenger beats existing proxy max by one increment (capped at challenger's max)
		const int64 AutoPrice = FMath::Min(EffectiveMax, FMath::Max(BidAmountCents, Lot.HighBidderProxyMaxCents + Lot.MinIncrementCents));
		Lot.CurrentBidCents = FMath::Max(MinRequired, AutoPrice);
		Lot.HighBidderId = BidderId;
		Lot.HighBidderProxyMaxCents = EffectiveMax;
	}
	else
	{
		// Existing proxy auto-defends lead
		const int64 DefendedPrice = FMath::Min(Lot.HighBidderProxyMaxCents, EffectiveMax + Lot.MinIncrementCents);
		Lot.CurrentBidCents = FMath::Max(EffectiveMax, DefendedPrice);
		FCountyVehFinanceAuctionBid LostBid;
		LostBid.BidderId = BidderId;
		LostBid.BidAmountCents = EffectiveMax;
		LostBid.MaxProxyBidCents = EffectiveMax;
		LostBid.TimestampSeconds = Lot.ElapsedSeconds;
		Lot.BidHistory.Add(LostBid);
		OutReason = TEXT("Outbid immediately by existing proxy bid.");
		return false;
	}

	FCountyVehFinanceAuctionBid AcceptedBid;
	AcceptedBid.BidderId = Lot.HighBidderId;
	AcceptedBid.BidAmountCents = Lot.CurrentBidCents;
	AcceptedBid.MaxProxyBidCents = Lot.HighBidderProxyMaxCents;
	AcceptedBid.TimestampSeconds = Lot.ElapsedSeconds;
	Lot.BidHistory.Add(AcceptedBid);

	// Anti-sniping soft-close extension
	if (Lot.RemainingSeconds <= Lot.SoftCloseThresholdSeconds)
	{
		Lot.RemainingSeconds = Lot.SoftCloseExtensionSeconds;
	}

	OutReason = TEXT("Bid accepted.");
	return true;
}

bool UCountyVehicleCustomizationLibrary::ExecuteAuctionBuyNow(
	FCountyVehFinanceAuctionLot& Lot,
	const FString& BidderId,
	FString& OutReason)
{
	if (Lot.Status != ECountyVehFinanceAuctionStatus::Active)
	{
		OutReason = TEXT("Auction lot is not active.");
		return false;
	}
	if (Lot.BuyNowPriceCents <= 0)
	{
		OutReason = TEXT("Buy-Now is not enabled on this lot.");
		return false;
	}
	if (BidderId.IsEmpty())
	{
		OutReason = TEXT("Bidder ID is required.");
		return false;
	}

	Lot.CurrentBidCents = Lot.BuyNowPriceCents;
	Lot.HighBidderId = BidderId;
	Lot.HighBidderProxyMaxCents = Lot.BuyNowPriceCents;
	Lot.RemainingSeconds = 0.0f;

	FCountyVehFinanceAuctionBid BuyBid;
	BuyBid.BidderId = BidderId;
	BuyBid.BidAmountCents = Lot.BuyNowPriceCents;
	BuyBid.MaxProxyBidCents = Lot.BuyNowPriceCents;
	BuyBid.TimestampSeconds = Lot.ElapsedSeconds;
	BuyBid.bIsBuyNow = true;
	Lot.BidHistory.Add(BuyBid);

	Lot.BuyerFeeCents = ComputeAuctionBuyerFeeCents(Lot.CurrentBidCents);
	Lot.SellerFeeCents = ComputeAuctionSellerFeeCents(Lot.CurrentBidCents);
	Lot.SellerNetProceedsCents = Lot.CurrentBidCents - Lot.SellerFeeCents;
	Lot.Status = ECountyVehFinanceAuctionStatus::Sold;
	OutReason = TEXT("Buy-Now completed.");
	return true;
}

void UCountyVehicleCustomizationLibrary::TickAuctionLot(FCountyVehFinanceAuctionLot& Lot, float DeltaSeconds)
{
	if (Lot.Status != ECountyVehFinanceAuctionStatus::Active || DeltaSeconds <= 0.0f)
	{
		return;
	}
	Lot.ElapsedSeconds += DeltaSeconds;
	Lot.RemainingSeconds = FMath::Max(0.0f, Lot.RemainingSeconds - DeltaSeconds);
	if (Lot.RemainingSeconds <= 0.0f)
	{
		ResolveAuctionLot(Lot);
	}
}

void UCountyVehicleCustomizationLibrary::ResolveAuctionLot(FCountyVehFinanceAuctionLot& Lot)
{
	if (Lot.Status != ECountyVehFinanceAuctionStatus::Active)
	{
		return;
	}

	if (Lot.CurrentBidCents > 0 && Lot.CurrentBidCents >= Lot.ReservePriceCents && !Lot.HighBidderId.IsEmpty())
	{
		Lot.BuyerFeeCents = ComputeAuctionBuyerFeeCents(Lot.CurrentBidCents);
		Lot.SellerFeeCents = ComputeAuctionSellerFeeCents(Lot.CurrentBidCents);
		Lot.SellerNetProceedsCents = Lot.CurrentBidCents - Lot.SellerFeeCents;
		Lot.Status = ECountyVehFinanceAuctionStatus::Sold;
	}
	else
	{
		Lot.BuyerFeeCents = 0;
		Lot.SellerFeeCents = 0;
		Lot.SellerNetProceedsCents = 0;
		Lot.Status = ECountyVehFinanceAuctionStatus::PassedNoReserve;
	}
}

UCountyVehicleCustomizationComponent::UCountyVehicleCustomizationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	RebuildPerformanceReport();
}

void UCountyVehicleCustomizationComponent::SetLoadout(const FCountyVehModLoadout& NewLoadout)
{
	Loadout = NewLoadout;
	RebuildPerformanceReport();
}

void UCountyVehicleCustomizationComponent::SetBaseSpecs(const FCountyVehModBaseSpecs& NewSpecs)
{
	BaseSpecs = NewSpecs;
	RebuildPerformanceReport();
}

FCountyVehModPerformanceReport UCountyVehicleCustomizationComponent::RebuildPerformanceReport()
{
	CachedReport = UCountyVehicleCustomizationLibrary::ComputePerformanceReport(
		BaseSpecs,
		Loadout,
		LegalMaxTintPercent,
		LegalMaxExhaustDb);
	return CachedReport;
}

bool UCountyVehicleCustomizationComponent::ApplyPaintByPaletteCode(const FString& Code)
{
	FCountyVehModPaintSwatch Swatch;
	if (!UCountyVehicleCustomizationLibrary::FindPaintSwatchByCode(Code, Swatch))
	{
		return false;
	}
	Loadout.PaintPaletteCode = Swatch.Code;
	Loadout.PrimaryPaintColor = Swatch.LinearColor;
	Loadout.PaintFinish = Swatch.DefaultFinish;
	RebuildPerformanceReport();
	return true;
}

FCountyVehModPlateValidation UCountyVehicleCustomizationComponent::TrySetLicensePlate(const FString& RawPlate)
{
	const FCountyVehModPlateValidation Validation = UCountyVehicleCustomizationLibrary::ValidateLicensePlate(RawPlate);
	if (Validation.bIsValid)
	{
		Loadout.LicensePlateText = Validation.NormalizedPlate;
	}
	return Validation;
}

FCountyVehModPaintShaderParams UCountyVehicleCustomizationComponent::GetActivePaintShaderParams() const
{
	return UCountyVehicleCustomizationLibrary::ComputePaintShaderParams(
		Loadout.PaintFinish,
		Loadout.PrimaryPaintColor,
		Loadout.SecondaryPaintColor,
		Loadout.ClearCoatIntensity);
}
