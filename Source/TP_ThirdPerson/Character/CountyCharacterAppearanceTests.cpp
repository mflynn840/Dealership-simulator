// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Character/CountyCharacterAppearanceComponent.h"

#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
	const TCHAR* CountyHumanBodyAsset = TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/SkeletalMeshes/SK_CountyHuman.SK_CountyHuman");
	const TCHAR* CountyHumanHairAssets[] = {
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanAfro01/SkeletalMeshes/SK_CountyHumanAfro01.SK_CountyHumanAfro01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob01/SkeletalMeshes/SK_CountyHumanBob01.SK_CountyHumanBob01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob02/SkeletalMeshes/SK_CountyHumanBob02.SK_CountyHumanBob02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBraid01/SkeletalMeshes/SK_CountyHumanBraid01.SK_CountyHumanBraid01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanLong01/SkeletalMeshes/SK_CountyHumanLong01.SK_CountyHumanLong01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPonytail01/SkeletalMeshes/SK_CountyHumanPonytail01.SK_CountyHumanPonytail01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort01/SkeletalMeshes/SK_CountyHumanShort01.SK_CountyHumanShort01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort02/SkeletalMeshes/SK_CountyHumanShort02.SK_CountyHumanShort02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort03/SkeletalMeshes/SK_CountyHumanShort03.SK_CountyHumanShort03"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort04/SkeletalMeshes/SK_CountyHumanShort04.SK_CountyHumanShort04")
	};
	const TCHAR* CountyHumanWardrobeAssets[] = {
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanTShirt/SkeletalMeshes/SK_CountyHumanTShirt.SK_CountyHumanTShirt"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShirt/SkeletalMeshes/SK_CountyHumanShirt.SK_CountyHumanShirt"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHoodie/SkeletalMeshes/SK_CountyHumanHoodie.SK_CountyHumanHoodie"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPolo/SkeletalMeshes/SK_CountyHumanPolo.SK_CountyHumanPolo"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShorts/SkeletalMeshes/SK_CountyHumanShorts.SK_CountyHumanShorts"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanCargoPants/SkeletalMeshes/SK_CountyHumanCargoPants.SK_CountyHumanCargoPants"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanWoolPants/SkeletalMeshes/SK_CountyHumanWoolPants.SK_CountyHumanWoolPants"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHaremPants/SkeletalMeshes/SK_CountyHumanHaremPants.SK_CountyHumanHaremPants"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShoes/SkeletalMeshes/SK_CountyHumanShoes.SK_CountyHumanShoes"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBoots/SkeletalMeshes/SK_CountyHumanBoots.SK_CountyHumanBoots"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanTbarShoes/SkeletalMeshes/SK_CountyHumanTbarShoes.SK_CountyHumanTbarShoes"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanAnkleBoots/SkeletalMeshes/SK_CountyHumanAnkleBoots.SK_CountyHumanAnkleBoots"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHeroBoots/SkeletalMeshes/SK_CountyHumanHeroBoots.SK_CountyHumanHeroBoots"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatCloche/SkeletalMeshes/SK_CountyHumanHatCloche.SK_CountyHumanHatCloche"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatUncleJoshi/SkeletalMeshes/SK_CountyHumanHatUncleJoshi.SK_CountyHumanHatUncleJoshi"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatXmas/SkeletalMeshes/SK_CountyHumanHatXmas.SK_CountyHumanHatXmas"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatNewsboy/SkeletalMeshes/SK_CountyHumanHatNewsboy.SK_CountyHumanHatNewsboy"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatCap/SkeletalMeshes/SK_CountyHumanHatCap.SK_CountyHumanHatCap")
	};
	const TCHAR* CountyHumanGarmentFitMorphs[] = {
		TEXT("height_short"), TEXT("height_tall"), TEXT("weight_min"), TEXT("weight_max"), TEXT("muscle_min"), TEXT("muscle_max")
	};
	const TCHAR* CountyOccupationGarmentAssets[] = {
		TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyPoliceUniformShirt/SkeletalMeshes/SK_CountyPoliceUniformShirt.SK_CountyPoliceUniformShirt"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyParamedicUniformPolo/SkeletalMeshes/SK_CountyParamedicUniformPolo.SK_CountyParamedicUniformPolo"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyJudgeCourtRobe/SkeletalMeshes/SK_CountyJudgeCourtRobe.SK_CountyJudgeCourtRobe"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyStreetwearHoodie/SkeletalMeshes/SK_CountyStreetwearHoodie.SK_CountyStreetwearHoodie")
	};

	bool HasRenderGeometry(const USkeletalMesh* Mesh)
	{
		const FSkeletalMeshRenderData* RenderData = Mesh ? Mesh->GetResourceForRendering() : nullptr;
		return RenderData && RenderData->LODRenderData.Num() > 0 && RenderData->LODRenderData[0].GetNumVertices() > 0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountyCharacterAppearanceCatalogTest,
	"EnterpriseCounty.Character.AppearanceCatalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCharacterAppearanceCatalogTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Two body silhouettes are selectable"), UCountyCharacterAppearanceComponent::BodyPresetCount, 2);
	TestEqual(TEXT("Ten face sculpt presets are selectable"), UCountyCharacterAppearanceComponent::FacePresetCount, 10);
	TestEqual(TEXT("Twenty hairstyles plus bald are selectable"), UCountyCharacterAppearanceComponent::HairStyleCount, 21);
	TestEqual(TEXT("Fifteen shirts are selectable"), UCountyCharacterAppearanceComponent::ShirtStyleCount, 15);
	TestEqual(TEXT("Fifteen pairs of pants are selectable"), UCountyCharacterAppearanceComponent::PantsStyleCount, 15);
	TestEqual(TEXT("At least five pairs of shoes are selectable"), UCountyCharacterAppearanceComponent::ShoesStyleCount, 5);
	TestEqual(TEXT("Five hats plus no-hat are selectable"), UCountyCharacterAppearanceComponent::HatStyleCount, 6);
	TSet<FName> WardrobeStyleIds;
	for (int32 Index = 0; Index < UCountyCharacterAppearanceComponent::ShirtStyleCount; ++Index)
	{
		WardrobeStyleIds.Add(UCountyCharacterAppearanceComponent::GetShirtStyleIdForIndex(Index));
	}
	TestEqual(TEXT("Every shirt has a distinct stable ID"), WardrobeStyleIds.Num(), UCountyCharacterAppearanceComponent::ShirtStyleCount);
	WardrobeStyleIds.Reset();
	for (int32 Index = 0; Index < UCountyCharacterAppearanceComponent::PantsStyleCount; ++Index)
	{
		WardrobeStyleIds.Add(UCountyCharacterAppearanceComponent::GetPantsStyleIdForIndex(Index));
	}
	TestEqual(TEXT("Every pants option has a distinct stable ID"), WardrobeStyleIds.Num(), UCountyCharacterAppearanceComponent::PantsStyleCount);
	WardrobeStyleIds.Reset();
	for (int32 Index = 0; Index < UCountyCharacterAppearanceComponent::ShoesStyleCount; ++Index)
	{
		WardrobeStyleIds.Add(UCountyCharacterAppearanceComponent::GetShoesStyleIdForIndex(Index));
	}
	TestEqual(TEXT("Every shoes option has a distinct stable ID"), WardrobeStyleIds.Num(), UCountyCharacterAppearanceComponent::ShoesStyleCount);
	WardrobeStyleIds.Reset();
	for (int32 Index = 0; Index < UCountyCharacterAppearanceComponent::HatStyleCount; ++Index)
	{
		WardrobeStyleIds.Add(UCountyCharacterAppearanceComponent::GetHatStyleIdForIndex(Index));
	}
	TestEqual(TEXT("Every hat-slot option has a distinct stable ID"), WardrobeStyleIds.Num(), UCountyCharacterAppearanceComponent::HatStyleCount);
	TestTrue(TEXT("Male body preset is valid"), UCountyCharacterAppearanceComponent::IsValidBodyPresetIndex(0));
	TestTrue(TEXT("Female body preset is valid"), UCountyCharacterAppearanceComponent::IsValidBodyPresetIndex(1));
	TestFalse(TEXT("Unknown body preset is rejected"), UCountyCharacterAppearanceComponent::IsValidBodyPresetIndex(2));
	TestFalse(TEXT("Negative face preset is rejected"), UCountyCharacterAppearanceComponent::IsValidFacePresetIndex(-1));
	TestFalse(TEXT("Unknown hair preset is rejected"), UCountyCharacterAppearanceComponent::IsValidHairStyleIndex(UCountyCharacterAppearanceComponent::HairStyleCount));
	TestEqual(TEXT("Male body has a stable ID"), UCountyCharacterAppearanceComponent::GetBodyPresetIdForIndex(0), FName(TEXT("county.body.male")));
	TestEqual(TEXT("Female body has a stable ID"), UCountyCharacterAppearanceComponent::GetBodyPresetIdForIndex(1), FName(TEXT("county.body.female")));
	TestEqual(TEXT("Bald option has a stable ID"), UCountyCharacterAppearanceComponent::GetHairStyleIdForIndex(0), FName(TEXT("county.hair.none")));
	TestEqual(TEXT("New buzz cut style has a stable ID"), UCountyCharacterAppearanceComponent::GetHairStyleIdForIndex(7), FName(TEXT("county.hair.short01")));
	TestEqual(TEXT("New short crop style has a stable ID"), UCountyCharacterAppearanceComponent::GetHairStyleIdForIndex(9), FName(TEXT("county.hair.short03")));

	TSet<FName> FaceIds;
	for (int32 Index = 0; Index < UCountyCharacterAppearanceComponent::FacePresetCount; ++Index)
	{
		FaceIds.Add(UCountyCharacterAppearanceComponent::GetFacePresetIdForIndex(Index));
	}
	TestEqual(TEXT("Every face preset has a distinct stable ID"), FaceIds.Num(), UCountyCharacterAppearanceComponent::FacePresetCount);

	USkeletalMesh* BodyMesh = LoadObject<USkeletalMesh>(nullptr, CountyHumanBodyAsset);
	TestNotNull(TEXT("The CC0 human body and face skeletal mesh is present"), BodyMesh);
	if (BodyMesh)
	{
		TestTrue(TEXT("Male morphology target is present"), BodyMesh->FindMorphTarget(TEXT("gender_male")) != nullptr);
		TestTrue(TEXT("Female morphology target is present"), BodyMesh->FindMorphTarget(TEXT("gender_female")) != nullptr);
		TestTrue(TEXT("The facial morph catalog is imported"), BodyMesh->FindMorphTarget(TEXT("face_nose_width_incr")) != nullptr);
		TestTrue(TEXT("Corrective body morph catalog is imported"), BodyMesh->FindMorphTarget(TEXT("corr_gender_female__muscle_min")) != nullptr);
		TestTrue(TEXT("The combined head and body mesh has at least 90 authored targets"), BodyMesh->GetMorphTargets().Num() >= 90);
		TestTrue(TEXT("The combined body and face mesh has renderable geometry"), HasRenderGeometry(BodyMesh));
		TestNotNull(TEXT("The custom human skeleton is present"), BodyMesh->GetSkeleton());
	}

	if (BodyMesh && BodyMesh->GetSkeleton())
	{
		for (const TCHAR* ClothingAssetPath : CountyOccupationGarmentAssets)
		{
			USkeletalMesh* ClothingMesh = LoadObject<USkeletalMesh>(nullptr, ClothingAssetPath);
			const FString AssetLabel = FPaths::GetBaseFilename(ClothingAssetPath);
			TestNotNull(*FString::Printf(TEXT("Occupation garment %s is present"), *AssetLabel), ClothingMesh);
			if (ClothingMesh)
			{
				TestTrue(*FString::Printf(TEXT("%s uses the shared character skeleton"), *AssetLabel), ClothingMesh->GetSkeleton() == BodyMesh->GetSkeleton());
				TestTrue(*FString::Printf(TEXT("%s has renderable garment geometry"), *AssetLabel), HasRenderGeometry(ClothingMesh));
				for (const TCHAR* MorphName : {TEXT("gender_male"), TEXT("gender_female"), TEXT("height_short"),
					TEXT("height_tall"), TEXT("weight_min"), TEXT("weight_max"), TEXT("muscle_min"), TEXT("muscle_max")})
				{
					TestNotNull(*FString::Printf(TEXT("%s supports body-fit morph %s"), *AssetLabel, MorphName),
						ClothingMesh->FindMorphTarget(MorphName));
				}
				TestTrue(*FString::Printf(TEXT("%s keeps its authored role-detail material section"), *AssetLabel), ClothingMesh->GetMaterials().Num() >= 2);
			}
		}

		for (const TCHAR* HairAssetPath : CountyHumanHairAssets)
		{
			USkeletalMesh* HairMesh = LoadObject<USkeletalMesh>(nullptr, HairAssetPath);
			const FString AssetLabel = FPaths::GetBaseFilename(HairAssetPath);
			TestNotNull(*FString::Printf(TEXT("Hairstyle asset %s is present"), *AssetLabel), HairMesh);
			if (HairMesh)
			{
				TestTrue(*FString::Printf(TEXT("%s uses the body's shared skeleton"), *AssetLabel), HairMesh->GetSkeleton() == BodyMesh->GetSkeleton());
				TestTrue(*FString::Printf(TEXT("%s contains real renderable geometry"), *AssetLabel), HasRenderGeometry(HairMesh));
				TestTrue(*FString::Printf(TEXT("%s contains the sex-compatible fit morph"), *AssetLabel), HairMesh->FindMorphTarget(TEXT("gender_female")) != nullptr);
			}
		}

		TSet<FString> UniqueWardrobePaths;
		for (int32 WardrobeIndex = 0; WardrobeIndex < UE_ARRAY_COUNT(CountyHumanWardrobeAssets); ++WardrobeIndex)
		{
			const TCHAR* ClothingAssetPath = CountyHumanWardrobeAssets[WardrobeIndex];
			USkeletalMesh* ClothingMesh = LoadObject<USkeletalMesh>(nullptr, ClothingAssetPath);
			const FString AssetLabel = FPaths::GetBaseFilename(ClothingAssetPath);
			TestNotNull(*FString::Printf(TEXT("Wardrobe asset %s is present"), *AssetLabel), ClothingMesh);
			UniqueWardrobePaths.Add(ClothingAssetPath);
			if (ClothingMesh)
			{
				TestTrue(*FString::Printf(TEXT("%s uses the body's shared skeleton"), *AssetLabel), ClothingMesh->GetSkeleton() == BodyMesh->GetSkeleton());
				TestTrue(*FString::Printf(TEXT("%s contains real renderable geometry"), *AssetLabel), HasRenderGeometry(ClothingMesh));
				TestTrue(*FString::Printf(TEXT("%s follows the male/female body morphs"), *AssetLabel),
					ClothingMesh->FindMorphTarget(TEXT("gender_male")) != nullptr
						&& ClothingMesh->FindMorphTarget(TEXT("gender_female")) != nullptr);
				TestTrue(*FString::Printf(TEXT("%s imports its meaningful morph geometry"), *AssetLabel), ClothingMesh->GetMorphTargets().Num() >= 20);
				if (WardrobeIndex < 10) // Shirts and pants cover the body regions affected by these fit targets.
				{
					for (const TCHAR* MorphName : CountyHumanGarmentFitMorphs)
					{
						TestTrue(*FString::Printf(TEXT("%s supports garment fit morph %s"), *AssetLabel, MorphName),
							ClothingMesh->FindMorphTarget(MorphName) != nullptr);
					}
				}
			}
		}
		TestEqual(TEXT("Wardrobe catalogs use distinct assets"), UniqueWardrobePaths.Num(), static_cast<int32>(UE_ARRAY_COUNT(CountyHumanWardrobeAssets)));
	}

	UCountyCharacterAppearanceSaveGame* DefaultSave = NewObject<UCountyCharacterAppearanceSaveGame>();
	TestEqual(TEXT("Appearance saves use the current schema"), DefaultSave->Appearance.Version, FCountyCharacterAppearance::CurrentVersion);
	TestEqual(TEXT("The default body is a real female-shape preset"), static_cast<uint8>(DefaultSave->Appearance.BodyPreset), static_cast<uint8>(ECountyCharacterBodyPreset::Female));
	TestEqual(TEXT("The default face preset is stable"), DefaultSave->Appearance.FacePresetId, FName(TEXT("county.face.classic")));
	TestEqual(TEXT("The default hairstyle is stable"), DefaultSave->Appearance.HairStyleId, FName(TEXT("county.hair.short02")));
	TestEqual(TEXT("The default shirt is stable"), DefaultSave->Appearance.ShirtStyleId, FName(TEXT("county.shirt.tshirt")));
	TestEqual(TEXT("The default pants are stable"), DefaultSave->Appearance.PantsStyleId, FName(TEXT("county.pants.jeans")));
	TestEqual(TEXT("The default shoes are stable"), DefaultSave->Appearance.ShoesStyleId, FName(TEXT("county.shoes.shoes")));
	TestEqual(TEXT("The default hat slot is stable"), DefaultSave->Appearance.HatStyleId, FName(TEXT("county.hat.none")));
	DefaultSave->Appearance.ShirtStyleId = UCountyCharacterAppearanceComponent::GetShirtStyleIdForIndex(4);
	DefaultSave->Appearance.PantsStyleId = UCountyCharacterAppearanceComponent::GetPantsStyleIdForIndex(3);
	DefaultSave->Appearance.ShoesStyleId = UCountyCharacterAppearanceComponent::GetShoesStyleIdForIndex(2);
	DefaultSave->Appearance.HatStyleId = UCountyCharacterAppearanceComponent::GetHatStyleIdForIndex(5);
	TArray<uint8> SerializedProfile;
	TestTrue(TEXT("The appearance profile serializes in memory"), UGameplayStatics::SaveGameToMemory(DefaultSave, SerializedProfile));
	USaveGame* RehydratedSave = UGameplayStatics::LoadGameFromMemory(SerializedProfile);
	TestNotNull(TEXT("The serialized appearance profile deserializes"), RehydratedSave);
	if (const UCountyCharacterAppearanceSaveGame* RehydratedAppearance = Cast<UCountyCharacterAppearanceSaveGame>(RehydratedSave))
	{
		TestEqual(TEXT("Saved shirt selection survives serialization"), RehydratedAppearance->Appearance.ShirtStyleId, UCountyCharacterAppearanceComponent::GetShirtStyleIdForIndex(4));
		TestEqual(TEXT("Saved pants selection survives serialization"), RehydratedAppearance->Appearance.PantsStyleId, UCountyCharacterAppearanceComponent::GetPantsStyleIdForIndex(3));
		TestEqual(TEXT("Saved shoes selection survives serialization"), RehydratedAppearance->Appearance.ShoesStyleId, UCountyCharacterAppearanceComponent::GetShoesStyleIdForIndex(2));
		TestEqual(TEXT("Saved hat selection survives serialization"), RehydratedAppearance->Appearance.HatStyleId, UCountyCharacterAppearanceComponent::GetHatStyleIdForIndex(5));
	}
	return true;
}

#endif

