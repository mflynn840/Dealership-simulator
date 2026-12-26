// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#include "Character/CountyCharacterAppearanceComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimTypes.h"
#include "Camera/CameraComponent.h"
#include "Character/CountyCharacterRetargetAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Retargeter/IKRetargeter.h"
#include "TP_ThirdPersonCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/SoftObjectPath.h"

namespace CountyCharacterAppearance
{
	constexpr TCHAR BodyMeshPath[] = TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/SkeletalMeshes/SK_CountyHuman.SK_CountyHuman");
	constexpr TCHAR RetargeterPath[] = TEXT("/Game/County/Characters/MakeHuman/Runtime/RTG_CountyHumanFromQuinn.RTG_CountyHumanFromQuinn");
	constexpr TCHAR ClosedFrontShirtMeshPath[] = TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShirt/SkeletalMeshes/SK_CountyHumanShirt.SK_CountyHumanShirt");
	constexpr TCHAR HighPolyPantsMeshPath[] = TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans");

	constexpr TCHAR HairMeshPaths[20][200] = {
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanAfro01/SkeletalMeshes/SK_CountyHumanAfro01.SK_CountyHumanAfro01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob01/SkeletalMeshes/SK_CountyHumanBob01.SK_CountyHumanBob01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob02/SkeletalMeshes/SK_CountyHumanBob02.SK_CountyHumanBob02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBraid01/SkeletalMeshes/SK_CountyHumanBraid01.SK_CountyHumanBraid01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanLong01/SkeletalMeshes/SK_CountyHumanLong01.SK_CountyHumanLong01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPonytail01/SkeletalMeshes/SK_CountyHumanPonytail01.SK_CountyHumanPonytail01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort01/SkeletalMeshes/SK_CountyHumanShort01.SK_CountyHumanShort01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort02/SkeletalMeshes/SK_CountyHumanShort02.SK_CountyHumanShort02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort03/SkeletalMeshes/SK_CountyHumanShort03.SK_CountyHumanShort03"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort04/SkeletalMeshes/SK_CountyHumanShort04.SK_CountyHumanShort04"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanLong01/SkeletalMeshes/SK_CountyHumanLong01.SK_CountyHumanLong01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob01/SkeletalMeshes/SK_CountyHumanBob01.SK_CountyHumanBob01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPonytail01/SkeletalMeshes/SK_CountyHumanPonytail01.SK_CountyHumanPonytail01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBob02/SkeletalMeshes/SK_CountyHumanBob02.SK_CountyHumanBob02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBraid01/SkeletalMeshes/SK_CountyHumanBraid01.SK_CountyHumanBraid01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort02/SkeletalMeshes/SK_CountyHumanShort02.SK_CountyHumanShort02"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort03/SkeletalMeshes/SK_CountyHumanShort03.SK_CountyHumanShort03"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanAfro01/SkeletalMeshes/SK_CountyHumanAfro01.SK_CountyHumanAfro01"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort04/SkeletalMeshes/SK_CountyHumanShort04.SK_CountyHumanShort04"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShort01/SkeletalMeshes/SK_CountyHumanShort01.SK_CountyHumanShort01")
	};

	struct FStyleOption
	{
		const TCHAR* Id;
		const TCHAR* Label;
		const TCHAR* AssetPath;
	};

	constexpr FStyleOption ShirtOptions[] = {
		{TEXT("county.shirt.tshirt"), TEXT("T-shirt"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanTShirt/SkeletalMeshes/SK_CountyHumanTShirt.SK_CountyHumanTShirt")},
		{TEXT("county.shirt.button_up"), TEXT("Button-up"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.hoodie"), TEXT("Hoodie"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHoodie/SkeletalMeshes/SK_CountyHumanHoodie.SK_CountyHumanHoodie")},
		{TEXT("county.shirt.jacket"), TEXT("Jacket"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket")},
		{TEXT("county.shirt.polo"), TEXT("Polo"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPolo/SkeletalMeshes/SK_CountyHumanPolo.SK_CountyHumanPolo")},
		{TEXT("county.shirt.flannel"), TEXT("Flannel Button-Up"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.denim_jacket"), TEXT("Denim Jacket"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket")},
		{TEXT("county.shirt.leather_jacket"), TEXT("Leather Biker Jacket"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket")},
		{TEXT("county.shirt.varsity_jacket"), TEXT("Varsity Jacket"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket")},
		{TEXT("county.shirt.crewneck"), TEXT("Crewneck Sweatshirt"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHoodie/SkeletalMeshes/SK_CountyHumanHoodie.SK_CountyHumanHoodie")},
		{TEXT("county.shirt.graphic_tee"), TEXT("Vintage Graphic Tee"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanTShirt/SkeletalMeshes/SK_CountyHumanTShirt.SK_CountyHumanTShirt")},
		{TEXT("county.shirt.turtleneck"), TEXT("Ribbed Turtleneck"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHoodie/SkeletalMeshes/SK_CountyHumanHoodie.SK_CountyHumanHoodie")},
		{TEXT("county.shirt.blazer"), TEXT("Tailored Navy Blazer"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJacket/SkeletalMeshes/SK_CountyHumanJacket.SK_CountyHumanJacket")},
		{TEXT("county.shirt.utility"), TEXT("Olive Utility Shirt"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.striped_polo"), TEXT("Striped Rugby Polo"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanPolo/SkeletalMeshes/SK_CountyHumanPolo.SK_CountyHumanPolo")},
		// Tailored AAA reference-sheet tops (indices 15..20): all use closed-front SK_CountyHumanShirt (zero belly gap)
		{TEXT("county.shirt.aaa_marcus"), TEXT("Marcus Utility Jacket"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.aaa_liam"), TEXT("Liam Foreman Jacket"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.aaa_kenji"), TEXT("Kenji Planner Blazer"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.aaa_maya"), TEXT("Maya Field Vest"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.aaa_hannah"), TEXT("Hannah Shop Jacket"), ClosedFrontShirtMeshPath},
		{TEXT("county.shirt.aaa_lin"), TEXT("Lin Transit Blazer"), ClosedFrontShirtMeshPath}
	};

	constexpr FStyleOption PantsOptions[] = {
		{TEXT("county.pants.jeans"), TEXT("Jeans"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans")},
		{TEXT("county.pants.shorts"), TEXT("Shorts"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShorts/SkeletalMeshes/SK_CountyHumanShorts.SK_CountyHumanShorts")},
		{TEXT("county.pants.cargo"), TEXT("Cargo pants"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanCargoPants/SkeletalMeshes/SK_CountyHumanCargoPants.SK_CountyHumanCargoPants")},
		{TEXT("county.pants.wool"), TEXT("Wool trousers"), HighPolyPantsMeshPath},
		{TEXT("county.pants.harem"), TEXT("Harem pants"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHaremPants/SkeletalMeshes/SK_CountyHumanHaremPants.SK_CountyHumanHaremPants")},
		{TEXT("county.pants.dark_indigo"), TEXT("Dark Indigo Jeans"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans")},
		{TEXT("county.pants.light_wash"), TEXT("Stonewash Jeans"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans")},
		{TEXT("county.pants.khaki_chinos"), TEXT("Khaki Chinos"), HighPolyPantsMeshPath},
		{TEXT("county.pants.olive_cargo"), TEXT("Olive Cargo Pants"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanCargoPants/SkeletalMeshes/SK_CountyHumanCargoPants.SK_CountyHumanCargoPants")},
		{TEXT("county.pants.black_trousers"), TEXT("Black Slim Trousers"), HighPolyPantsMeshPath},
		{TEXT("county.pants.charcoal_slacks"), TEXT("Charcoal Slacks"), HighPolyPantsMeshPath},
		{TEXT("county.pants.camo"), TEXT("Woodland Camo Pants"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanCargoPants/SkeletalMeshes/SK_CountyHumanCargoPants.SK_CountyHumanCargoPants")},
		{TEXT("county.pants.joggers"), TEXT("Athletic Joggers"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHaremPants/SkeletalMeshes/SK_CountyHumanHaremPants.SK_CountyHumanHaremPants")},
		{TEXT("county.pants.corduroy"), TEXT("Rust Corduroy Pants"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanJeans/SkeletalMeshes/SK_CountyHumanJeans.SK_CountyHumanJeans")},
		{TEXT("county.pants.cream_linen"), TEXT("Cream Linen Trousers"), HighPolyPantsMeshPath},
		// Tailored AAA reference-sheet pants (indices 15..20): all use high-poly 1,540-vert SK_CountyHumanWoolPants
		{TEXT("county.pants.aaa_marcus"), TEXT("Marcus Cargo Pants"), HighPolyPantsMeshPath},
		{TEXT("county.pants.aaa_liam"), TEXT("Liam Cargo Pants"), HighPolyPantsMeshPath},
		{TEXT("county.pants.aaa_kenji"), TEXT("Kenji Pleated Trousers"), HighPolyPantsMeshPath},
		{TEXT("county.pants.aaa_maya"), TEXT("Maya Field Cargo"), HighPolyPantsMeshPath},
		{TEXT("county.pants.aaa_hannah"), TEXT("Hannah Work Cargo"), HighPolyPantsMeshPath},
		{TEXT("county.pants.aaa_lin"), TEXT("Lin Transit Trousers"), HighPolyPantsMeshPath}
	};

	constexpr FStyleOption ShoesOptions[] = {
		{TEXT("county.shoes.shoes"), TEXT("Shoes"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanShoes/SkeletalMeshes/SK_CountyHumanShoes.SK_CountyHumanShoes")},
		{TEXT("county.shoes.boots"), TEXT("Boots"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBoots/SkeletalMeshes/SK_CountyHumanBoots.SK_CountyHumanBoots")},
		{TEXT("county.shoes.tbar"), TEXT("T-bar shoes"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanTbarShoes/SkeletalMeshes/SK_CountyHumanTbarShoes.SK_CountyHumanTbarShoes")},
		{TEXT("county.shoes.ankle_boots"), TEXT("Ankle boots"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanAnkleBoots/SkeletalMeshes/SK_CountyHumanAnkleBoots.SK_CountyHumanAnkleBoots")},
		{TEXT("county.shoes.hero_boots"), TEXT("Hero boots"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHeroBoots/SkeletalMeshes/SK_CountyHumanHeroBoots.SK_CountyHumanHeroBoots")}
	};

	constexpr FStyleOption HatOptions[] = {
		{TEXT("county.hat.none"), TEXT("None"), nullptr},
		{TEXT("county.hat.cloche"), TEXT("Cloche hat"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatCloche/SkeletalMeshes/SK_CountyHumanHatCloche.SK_CountyHumanHatCloche")},
		{TEXT("county.hat.joshi"), TEXT("Wide-brim hat"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatUncleJoshi/SkeletalMeshes/SK_CountyHumanHatUncleJoshi.SK_CountyHumanHatUncleJoshi")},
		{TEXT("county.hat.knit_cap"), TEXT("Knit cap"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatXmas/SkeletalMeshes/SK_CountyHumanHatXmas.SK_CountyHumanHatXmas")},
		{TEXT("county.hat.newsboy"), TEXT("Newsboy cap"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatNewsboy/SkeletalMeshes/SK_CountyHumanHatNewsboy.SK_CountyHumanHatNewsboy")},
		{TEXT("county.hat.baseball"), TEXT("Baseball cap"), TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanHatCap/SkeletalMeshes/SK_CountyHumanHatCap.SK_CountyHumanHatCap")}
	};

	constexpr const TCHAR* ClothingComponentNames[] = {TEXT("CountyAppearanceShirt"), TEXT("CountyAppearancePants"), TEXT("CountyAppearanceShoes"), TEXT("CountyAppearanceHat")};
	const TCHAR* BodyIds[] = {TEXT("county.body.male"), TEXT("county.body.female")};
	const TCHAR* FaceIds[] = {
		TEXT("county.face.classic"), TEXT("county.face.broad"), TEXT("county.face.soft"),
		TEXT("county.face.angular"), TEXT("county.face.round"), TEXT("county.face.sharp"),
		TEXT("county.face.wide_eyes"), TEXT("county.face.narrow"),
		TEXT("county.face.high_cheekbones"), TEXT("county.face.button_nose")
	};
	const TCHAR* HairIds[] = {
		TEXT("county.hair.none"), TEXT("county.hair.afro01"), TEXT("county.hair.bob01"),
		TEXT("county.hair.bob02"), TEXT("county.hair.braid01"), TEXT("county.hair.long01"),
		TEXT("county.hair.ponytail01"), TEXT("county.hair.short01"), TEXT("county.hair.short02"),
		TEXT("county.hair.short03"), TEXT("county.hair.short04"),
		TEXT("county.hair.wavy_auburn"), TEXT("county.hair.platinum_bob"),
		TEXT("county.hair.espresso_ponytail"), TEXT("county.hair.golden_bob"),
		TEXT("county.hair.midnight_braids"), TEXT("county.hair.silver_crop"),
		TEXT("county.hair.chestnut_short"), TEXT("county.hair.copper_afro"),
		TEXT("county.hair.sandy_part"), TEXT("county.hair.jet_undercut")
	};
	const TCHAR* HairLabels[] = {
		TEXT("Bald / no hair"), TEXT("Afro"), TEXT("Bob 1"), TEXT("Bob 2"), TEXT("Braids"),
		TEXT("Long"), TEXT("Ponytail"), TEXT("Short 1"), TEXT("Short 2 / Buzz"), TEXT("Short 3 / Crop"), TEXT("Short 4"),
		TEXT("Wavy Auburn Long"), TEXT("Platinum Sleek Bob"), TEXT("Espresso Ponytail"), TEXT("Golden Bob"),
		TEXT("Midnight Braids"), TEXT("Silver Short Crop"), TEXT("Chestnut Textured"), TEXT("Copper Afro"),
		TEXT("Sandy Side Part"), TEXT("Jet Black Undercut")
	};

	const TCHAR* SkinToneLabels[] = {
		TEXT("Marcus (Deep)"), TEXT("Liam (Fair Warm)"), TEXT("Kenji (Light Tan)"),
		TEXT("Maya (Warm Brown)"), TEXT("Hannah (Fair Cool)"), TEXT("Lin (Light Olive)")
	};
	const TCHAR* SkinTexPaths[] = {
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_0_Marcus.T_Skin_0_Marcus"),
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_1_Liam.T_Skin_1_Liam"),
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_2_Kenji.T_Skin_2_Kenji"),
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_3_Maya.T_Skin_3_Maya"),
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_4_Hannah.T_Skin_4_Hannah"),
		TEXT("/Game/County/Characters/AAA/Skins/T_Skin_5_Lin.T_Skin_5_Lin")
	};
	const FLinearColor SkinFallbackColors[] = {
		FLinearColor(0.36f, 0.23f, 0.16f), // 0 Marcus
		FLinearColor(0.95f, 0.80f, 0.70f), // 1 Liam
		FLinearColor(0.88f, 0.74f, 0.58f), // 2 Kenji
		FLinearColor(0.56f, 0.38f, 0.26f), // 3 Maya
		FLinearColor(0.98f, 0.86f, 0.80f), // 4 Hannah
		FLinearColor(0.92f, 0.81f, 0.68f)  // 5 Lin
	};

	const TCHAR* EyeColorLabels[] = {
		TEXT("Dark Brown"), TEXT("Hazel"), TEXT("Amber"), TEXT("Blue"), TEXT("Blue-Grey"), TEXT("Green"), TEXT("Light Grey")
	};
	const FLinearColor EyeColors[] = {
		FLinearColor(0.22f, 0.12f, 0.06f), // 0 Dark Brown
		FLinearColor(0.46f, 0.34f, 0.18f), // 1 Hazel
		FLinearColor(0.58f, 0.36f, 0.12f), // 2 Amber
		FLinearColor(0.22f, 0.48f, 0.78f), // 3 Blue
		FLinearColor(0.36f, 0.48f, 0.58f), // 4 Blue-Grey
		FLinearColor(0.24f, 0.48f, 0.28f), // 5 Green
		FLinearColor(0.54f, 0.58f, 0.62f)  // 6 Light Grey
	};

	const TCHAR* FacialHairLabels[] = {
		TEXT("None"), TEXT("Stubble"), TEXT("Trimmed"), TEXT("Full"), TEXT("Goatee")
	};
	const TCHAR* FacialHairTexPaths[] = {
		TEXT("/Game/County/Characters/AAA/FacialHair/T_FacialHair_0_None.T_FacialHair_0_None"),
		TEXT("/Game/County/Characters/AAA/FacialHair/T_FacialHair_1_Stubble.T_FacialHair_1_Stubble"),
		TEXT("/Game/County/Characters/AAA/FacialHair/T_FacialHair_2_Trimmed.T_FacialHair_2_Trimmed"),
		TEXT("/Game/County/Characters/AAA/FacialHair/T_FacialHair_3_Full.T_FacialHair_3_Full"),
		TEXT("/Game/County/Characters/AAA/FacialHair/T_FacialHair_4_Goatee.T_FacialHair_4_Goatee")
	};

	const TCHAR* MakeupLabels[] = {
		TEXT("None"), TEXT("Natural"), TEXT("Soft Rose"), TEXT("Winged Liner"),
		TEXT("Smokey Eye"), TEXT("Bold Red"), TEXT("Glamour")
	};
	const TCHAR* MakeupTexPaths[] = {
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_0_None.T_Makeup_0_None"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_1_Natural.T_Makeup_1_Natural"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_2_SoftRose.T_Makeup_2_SoftRose"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_3_WingedLiner.T_Makeup_3_WingedLiner"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_4_SmokeyEye.T_Makeup_4_SmokeyEye"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_5_BoldRed.T_Makeup_5_BoldRed"),
		TEXT("/Game/County/Characters/AAA/Makeup/T_Makeup_6_Glamour.T_Makeup_6_Glamour")
	};

	const TCHAR* PiercingLabels[] = {
		TEXT("None"), TEXT("Stud Earrings"), TEXT("Hoop Earrings"), TEXT("Nose Stud"),
		TEXT("Nose Ring"), TEXT("Septum"), TEXT("Eyebrow Ring"), TEXT("Lip Ring"), TEXT("Full Set")
	};
	const TCHAR* PiercingAssetPaths[] = {
		nullptr,
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_StudEars.SM_Piercing_StudEars"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_HoopEars.SM_Piercing_HoopEars"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_NoseStud.SM_Piercing_NoseStud"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_NoseRing.SM_Piercing_NoseRing"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_Septum.SM_Piercing_Septum"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_Eyebrow.SM_Piercing_Eyebrow"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_LipRing.SM_Piercing_LipRing"),
		TEXT("/Game/County/Characters/AAA/Piercings/SM_Piercing_FullSet.SM_Piercing_FullSet")
	};

	const TCHAR* ShirtTexPaths[] = {
		nullptr, nullptr, nullptr, nullptr, nullptr,
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_Flannel.T_Shirt_Flannel"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_DenimJacket.T_Shirt_DenimJacket"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_LeatherJacket.T_Shirt_LeatherJacket"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_VarsityJacket.T_Shirt_VarsityJacket"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_Crewneck.T_Shirt_Crewneck"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_GraphicTee.T_Shirt_GraphicTee"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_Turtleneck.T_Shirt_Turtleneck"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_Blazer.T_Shirt_Blazer"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_Utility.T_Shirt_Utility"),
		TEXT("/Game/County/Characters/WardrobeTextures/Shirts/T_Shirt_StripedPolo.T_Shirt_StripedPolo"),
		// Tailored AAA reference-sheet tops (indices 15..20)
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P0_MarcusJacket.T_Top_P0_MarcusJacket"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P1_LiamJacket.T_Top_P1_LiamJacket"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P2_KenjiBlazer.T_Top_P2_KenjiBlazer"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P3_MayaVest.T_Top_P3_MayaVest"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P4_HannahJacket.T_Top_P4_HannahJacket"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Top_P5_LinBlazer.T_Top_P5_LinBlazer")
	};

	const TCHAR* PantsTexPaths[] = {
		nullptr, nullptr, nullptr, nullptr, nullptr,
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_DarkIndigo.T_Pants_DarkIndigo"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_LightWash.T_Pants_LightWash"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_KhakiChinos.T_Pants_KhakiChinos"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_OliveCargo.T_Pants_OliveCargo"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_BlackTrousers.T_Pants_BlackTrousers"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_CharcoalSlacks.T_Pants_CharcoalSlacks"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_Camo.T_Pants_Camo"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_Joggers.T_Pants_Joggers"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_Corduroy.T_Pants_Corduroy"),
		TEXT("/Game/County/Characters/WardrobeTextures/Pants/T_Pants_CreamLinen.T_Pants_CreamLinen"),
		// Tailored AAA reference-sheet pants (indices 15..20)
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P0_MarcusCargo.T_Pants_P0_MarcusCargo"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P1_LiamCargo.T_Pants_P1_LiamCargo"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P2_KenjiTrousers.T_Pants_P2_KenjiTrousers"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P3_MayaCargo.T_Pants_P3_MayaCargo"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P4_HannahCargo.T_Pants_P4_HannahCargo"),
		TEXT("/Game/County/Characters/AAA/Garments/T_Pants_P5_LinTrousers.T_Pants_P5_LinTrousers")
	};

	const TCHAR* HairTexPaths[] = {
		nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Auburn.T_Hair_Auburn"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Platinum.T_Hair_Platinum"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Espresso.T_Hair_Espresso"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_HoneyBlonde.T_Hair_HoneyBlonde"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Midnight.T_Hair_Midnight"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Silver.T_Hair_Silver"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Chestnut.T_Hair_Chestnut"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_Copper.T_Hair_Copper"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_SandyBlonde.T_Hair_SandyBlonde"),
		TEXT("/Game/County/Characters/WardrobeTextures/Hair/T_Hair_JetBlack.T_Hair_JetBlack")
	};

	// Values correspond to nose width/length/height, jaw, chin, cheekbones, eye size/spacing/tilt,
	// lips, mouth width, ear size, and forehead. Values are signed and map to paired CC0 morphs.
	struct FFacePreset
	{
		const TCHAR* Label;
		float Values[13];
	};
	constexpr FFacePreset FacePresets[] = {
		{TEXT("Classic"),             { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f}},
		{TEXT("Broad"),               { 0.35f,-0.05f, 0.00f, 0.55f, 0.12f, 0.25f,-0.08f,-0.08f, 0.00f,-0.10f, 0.20f, 0.00f, 0.00f}},
		{TEXT("Soft"),                {-0.05f, 0.05f,-0.03f,-0.30f, 0.20f,-0.15f, 0.10f, 0.06f, 0.04f, 0.20f,-0.05f, 0.00f, 0.06f}},
		{TEXT("Angular"),             { 0.08f, 0.02f, 0.03f, 0.42f,-0.12f, 0.44f,-0.02f, 0.00f,-0.04f,-0.06f, 0.02f, 0.00f,-0.08f}},
		{TEXT("Round"),               {-0.12f,-0.06f,-0.04f,-0.28f, 0.30f,-0.25f, 0.15f, 0.04f, 0.00f, 0.15f, 0.12f, 0.08f, 0.10f}},
		{TEXT("Sharp"),               { 0.10f, 0.15f, 0.08f, 0.26f,-0.30f, 0.22f,-0.12f,-0.04f, 0.08f,-0.16f,-0.08f,-0.06f,-0.10f}},
		{TEXT("Wide eyes"),           { 0.00f, 0.00f, 0.00f,-0.08f, 0.00f, 0.05f, 0.32f, 0.16f, 0.10f, 0.08f, 0.00f, 0.00f, 0.00f}},
		{TEXT("Narrow features"),     { 0.16f, 0.08f, 0.02f,-0.06f,-0.06f, 0.00f,-0.18f,-0.15f,-0.08f,-0.05f,-0.08f,-0.08f, 0.04f}},
		{TEXT("High cheekbones"),     {-0.04f,-0.02f, 0.00f, 0.04f,-0.06f, 0.58f, 0.02f, 0.00f, 0.03f, 0.02f, 0.00f, 0.00f,-0.02f}},
		{TEXT("Button nose"),         {-0.42f,-0.18f,-0.12f,-0.04f, 0.08f, 0.02f, 0.06f, 0.00f, 0.00f, 0.12f,-0.04f, 0.00f, 0.00f}}
	};
	constexpr const TCHAR* FacialMorphBaseNames[] = {
		TEXT("face_nose_width"), TEXT("face_nose_length"), TEXT("face_nose_height"),
		TEXT("face_jaw_width"), TEXT("face_chin"), TEXT("face_cheekbones"),
		TEXT("face_eye_size"), TEXT("face_eye_spacing"), TEXT("face_eye_tilt"),
		TEXT("face_lips"), TEXT("face_mouth_width"), TEXT("face_ear_size"),
		TEXT("face_forehead")
	};

	struct FCharacterPresetDef
	{
		const TCHAR* Name;
		int32 Body;
		int32 Face;
		int32 Hair;
		int32 Shirt;
		int32 Pants;
		int32 Shoes;
		int32 Hat;
		int32 SkinTone;
		int32 EyeColor;
		int32 FacialHair;
		int32 Makeup;
		int32 Piercing;
		float Height;
		float BodyFat;
		float Muscularity;
		float BodyProportions;
		float ChestSilhouette;
		float AgeMature;
	};

	// Exact 6 AAA reference-sheet presets (Docs/artstyle/players/)
	constexpr FCharacterPresetDef CharacterPresets[] = {
		// 0: Marcus · Logistics (Male, Skin 0, Hair Short02/buzz=8, Top P0=15, Pants P0=15, Boots=1, Dark Brown=0, Trimmed=2)
		{TEXT("Marcus \u00B7 Logistics"), 0, 0, 8, 15, 15, 1, 0, 0, 0, 2, 0, 0, 0.72f, 0.48f, 0.72f, 0.45f, 0.50f, 0.10f},
		// 1: Liam · Foreman (Male, Skin 1, Hair Short01=7 [no eye occlusion], Top P1=16, Pants P1=16, Boots=1, Blue=3, Stubble=1)
		{TEXT("Liam \u00B7 Foreman"),     0, 5, 7, 16, 16, 1, 0, 1, 3, 1, 0, 0, 0.66f, 0.44f, 0.58f, 0.48f, 0.50f, 0.12f},
		// 2: Kenji · Planner (Male, Skin 2, Hair Short01=7, Top P2=17, Pants P2=17, Shoes=0, Dark Brown=0, Facial Hair None=0)
		{TEXT("Kenji \u00B7 Planner"),    0, 7, 7, 17, 17, 0, 0, 2, 0, 0, 0, 0, 0.54f, 0.38f, 0.52f, 0.50f, 0.50f, 0.05f},
		// 3: Maya · Energy (Female, Skin 3, Hair Braid01=4, Top P3=18, Pants P3=18, Boots=1, Dark Brown=0, Makeup Natural=1)
		{TEXT("Maya \u00B7 Energy"),      1, 6, 4, 18, 18, 1, 0, 3, 0, 0, 1, 0, 0.46f, 0.42f, 0.46f, 0.50f, 0.52f, 0.02f},
		// 4: Hannah · Mfg (Female, Skin 4, Hair Ponytail01=6, Top P4=19, Pants P4=19, AnkleBoots=3, Blue-Grey=4, Makeup Natural=1)
		{TEXT("Hannah \u00B7 Mfg"),       1, 2, 6, 19, 19, 3, 0, 4, 4, 0, 1, 0, 0.44f, 0.40f, 0.42f, 0.48f, 0.50f, 0.04f},
		// 5: Lin · Transit (Female, Skin 5, Hair Bob02=3, Top P5=20, Pants P5=20, AnkleBoots=3, Dark Brown=0, Makeup SoftRose=2)
		{TEXT("Lin \u00B7 Transit"),      1, 8, 3, 20, 20, 3, 0, 5, 0, 0, 2, 0, 0.40f, 0.36f, 0.40f, 0.46f, 0.48f, 0.02f},
	};

	static_assert(UE_ARRAY_COUNT(FacePresets) == UCountyCharacterAppearanceComponent::FacePresetCount);
	static_assert(UE_ARRAY_COUNT(HairMeshPaths) + 1 == UCountyCharacterAppearanceComponent::HairStyleCount);
	static_assert(UE_ARRAY_COUNT(HairIds) == UCountyCharacterAppearanceComponent::HairStyleCount);
	static_assert(UE_ARRAY_COUNT(HairLabels) == UCountyCharacterAppearanceComponent::HairStyleCount);
	static_assert(UE_ARRAY_COUNT(ShirtOptions) == UCountyCharacterAppearanceComponent::ShirtStyleCount);
	static_assert(UE_ARRAY_COUNT(PantsOptions) == UCountyCharacterAppearanceComponent::PantsStyleCount);
	static_assert(UE_ARRAY_COUNT(ShirtTexPaths) == UCountyCharacterAppearanceComponent::ShirtStyleCount);
	static_assert(UE_ARRAY_COUNT(PantsTexPaths) == UCountyCharacterAppearanceComponent::PantsStyleCount);
	static_assert(UE_ARRAY_COUNT(ShoesOptions) == UCountyCharacterAppearanceComponent::ShoesStyleCount);
	static_assert(UE_ARRAY_COUNT(HatOptions) == UCountyCharacterAppearanceComponent::HatStyleCount);
	static_assert(UE_ARRAY_COUNT(SkinToneLabels) == UCountyCharacterAppearanceComponent::SkinToneCount);
	static_assert(UE_ARRAY_COUNT(SkinTexPaths) == UCountyCharacterAppearanceComponent::SkinToneCount);
	static_assert(UE_ARRAY_COUNT(SkinFallbackColors) == UCountyCharacterAppearanceComponent::SkinToneCount);
	static_assert(UE_ARRAY_COUNT(EyeColorLabels) == UCountyCharacterAppearanceComponent::EyeColorCount);
	static_assert(UE_ARRAY_COUNT(EyeColors) == UCountyCharacterAppearanceComponent::EyeColorCount);
	static_assert(UE_ARRAY_COUNT(FacialHairLabels) == UCountyCharacterAppearanceComponent::FacialHairStyleCount);
	static_assert(UE_ARRAY_COUNT(FacialHairTexPaths) == UCountyCharacterAppearanceComponent::FacialHairStyleCount);
	static_assert(UE_ARRAY_COUNT(MakeupLabels) == UCountyCharacterAppearanceComponent::MakeupStyleCount);
	static_assert(UE_ARRAY_COUNT(MakeupTexPaths) == UCountyCharacterAppearanceComponent::MakeupStyleCount);
	static_assert(UE_ARRAY_COUNT(PiercingLabels) == UCountyCharacterAppearanceComponent::PiercingStyleCount);
	static_assert(UE_ARRAY_COUNT(PiercingAssetPaths) == UCountyCharacterAppearanceComponent::PiercingStyleCount);
	static_assert(UE_ARRAY_COUNT(CharacterPresets) == UCountyCharacterAppearanceComponent::CharacterPresetCount);
	static_assert(UE_ARRAY_COUNT(ClothingComponentNames) == 4);

	struct FOutfitStyles { int32 Shirt; int32 Pants; int32 Shoes; int32 Hat; };
	constexpr FOutfitStyles OutfitStyles[] = {
		{0, 0, 0, 0}, // Everyday
		{1, 2, 1, 5}, // Police officer
		{4, 2, 1, 5}, // Paramedic
		{1, 3, 0, 0}, // Judge
		{2, 0, 1, 3}  // Criminal
	};
	static_assert(UE_ARRAY_COUNT(OutfitStyles) == static_cast<int32>(ECountyCharacterOutfitPreset::Custom));

	template <size_t Count>
	int32 FindStyleIndex(const FStyleOption (&Options)[Count], const FName Id)
	{
		for (int32 Index = 0; Index < static_cast<int32>(Count); ++Index)
		{
			if (Id == FName(Options[Index].Id)) return Index;
		}
		return INDEX_NONE;
	}

	template <size_t Count>
	FName GetStyleId(const FStyleOption (&Options)[Count], const int32 Index)
	{
		return Index >= 0 && Index < static_cast<int32>(Count) ? FName(Options[Index].Id) : NAME_None;
	}

	template <size_t Count>
	FText GetStyleLabel(const FStyleOption (&Options)[Count], const int32 Index)
	{
		return Index >= 0 && Index < static_cast<int32>(Count) ? FText::FromString(Options[Index].Label) : FText::GetEmpty();
	}

	template <size_t Count>
	USkeletalMesh* LoadStyleMesh(const FStyleOption (&Options)[Count], const int32 Index)
	{
		if (Index < 0 || Index >= static_cast<int32>(Count) || !Options[Index].AssetPath) return nullptr;
		return Cast<USkeletalMesh>(FSoftObjectPath(Options[Index].AssetPath).TryLoad());
	}

	UTexture2D* TryLoadTextureSafe(const TCHAR* AssetPath)
	{
		return AssetPath ? Cast<UTexture2D>(FSoftObjectPath(AssetPath).TryLoad()) : nullptr;
	}

	UStaticMesh* TryLoadStaticMeshSafe(const TCHAR* AssetPath)
	{
		return AssetPath ? Cast<UStaticMesh>(FSoftObjectPath(AssetPath).TryLoad()) : nullptr;
	}

	USkeletalMesh* LoadOccupationClothingMesh(const ECountyCharacterOutfitPreset Outfit, const int32 ClothingSlot)
	{
		if (ClothingSlot != 0)
		{
			return nullptr;
		}

		const TCHAR* AssetPath = nullptr;
		switch (Outfit)
		{
		case ECountyCharacterOutfitPreset::PoliceOfficer:
			AssetPath = TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyPoliceUniformShirt/SkeletalMeshes/SK_CountyPoliceUniformShirt.SK_CountyPoliceUniformShirt");
			break;
		case ECountyCharacterOutfitPreset::Paramedic:
			AssetPath = TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyParamedicUniformPolo/SkeletalMeshes/SK_CountyParamedicUniformPolo.SK_CountyParamedicUniformPolo");
			break;
		case ECountyCharacterOutfitPreset::Judge:
			AssetPath = TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyJudgeCourtRobe/SkeletalMeshes/SK_CountyJudgeCourtRobe.SK_CountyJudgeCourtRobe");
			break;
		case ECountyCharacterOutfitPreset::Criminal:
			AssetPath = TEXT("/Game/County/Characters/MakeHuman/Runtime/CountyWardrobe/SK_CountyStreetwearHoodie/SkeletalMeshes/SK_CountyStreetwearHoodie.SK_CountyStreetwearHoodie");
			break;
		default:
			break;
		}
		return AssetPath ? Cast<USkeletalMesh>(FSoftObjectPath(AssetPath).TryLoad()) : nullptr;
	}

	bool GetOccupationClothingColor(const ECountyCharacterOutfitPreset Outfit, const int32 ClothingSlot, FLinearColor& OutColor)
	{
		static const FLinearColor UniformColors[5][4] = {
			{{0.0f, 0.0f, 0.0f, 1.0f}},
			{{0.035f, 0.055f, 0.15f, 1.0f}, {0.045f, 0.055f, 0.075f, 1.0f}, {0.018f, 0.020f, 0.024f, 1.0f}, {0.025f, 0.045f, 0.12f, 1.0f}},
			{{0.76f, 0.10f, 0.015f, 1.0f}, {0.08f, 0.095f, 0.12f, 1.0f}, {0.018f, 0.022f, 0.026f, 1.0f}, {0.70f, 0.09f, 0.012f, 1.0f}},
			{{0.025f, 0.028f, 0.035f, 1.0f}, {0.05f, 0.06f, 0.075f, 1.0f}, {0.016f, 0.018f, 0.022f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f}},
			{{0.025f, 0.027f, 0.035f, 1.0f}, {0.10f, 0.18f, 0.34f, 1.0f}, {0.045f, 0.034f, 0.026f, 1.0f}, {0.025f, 0.030f, 0.042f, 1.0f}}
		};
		const int32 OutfitIndex = static_cast<int32>(Outfit);
		if (OutfitIndex < static_cast<int32>(ECountyCharacterOutfitPreset::PoliceOfficer)
			|| OutfitIndex > static_cast<int32>(ECountyCharacterOutfitPreset::Criminal)
			|| ClothingSlot < 0 || ClothingSlot >= UE_ARRAY_COUNT(UniformColors[0]))
		{
			return false;
		}
		OutColor = UniformColors[OutfitIndex][ClothingSlot];
		return ClothingSlot != 3 || OutColor.GetLuminance() > KINDA_SMALL_NUMBER;
	}

	float ApplyRangeMorph(USkeletalMeshComponent* Mesh, const TCHAR* MinTarget, const TCHAR* MaxTarget, const float Value)
	{
		if (!Mesh)
		{
			return 0.0f;
		}
		const float Clamped = FMath::Clamp(Value, 0.0f, 1.0f);
		const float MinWeight = FMath::Max(0.0f, 1.0f - Clamped * 2.0f);
		const float MaxWeight = FMath::Max(0.0f, Clamped * 2.0f - 1.0f);
		Mesh->SetMorphTarget(FName(MinTarget), MinWeight);
		Mesh->SetMorphTarget(FName(MaxTarget), MaxWeight);
		return Clamped;
	}

	bool IsKnownFacialMorphBase(const FName BaseName)
	{
		for (const TCHAR* Allowed : FacialMorphBaseNames)
		{
			if (BaseName == FName(Allowed))
			{
				return true;
			}
		}
		return false;
	}
}

const FName UCountyCharacterAppearanceComponent::AppearanceSaveSlot(TEXT("EnterpriseCounty.PlayerAppearance"));

UCountyCharacterAppearanceComponent::UCountyCharacterAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	static const TCHAR* MaterialPaths[] = {
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Skin.Skin"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Eyebrow.Eyebrow"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Eyelash.Eyelash"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Eye.Eye"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Iris.Iris"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Cornea.Cornea"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Teeth.Teeth"),
		TEXT("/Game/County/Characters/MakeHuman/Runtime/SK_CountyHumanBase/Materials/Tongue.Tongue")
	};
	BodyMaterials.Reserve(UE_ARRAY_COUNT(MaterialPaths));
	for (const TCHAR* MaterialPath : MaterialPaths)
	{
		const ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(MaterialPath);
		BodyMaterials.Add(MaterialFinder.Succeeded() ? MaterialFinder.Object : nullptr);
	}
}

void UCountyCharacterAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();
	LoadPlayerAppearance();
}

void UCountyCharacterAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndVehiclePosePresentation();
	RestoreSourceMeshState();
	Super::EndPlay(EndPlayReason);
}

bool UCountyCharacterAppearanceComponent::BeginVehiclePosePresentation(USkeletalMeshComponent* InVehiclePoseSource)
{
	if (!IsValid(InVehiclePoseSource))
	{
		return false;
	}
	if ((!IsValid(PresentationMesh) || !IsValid(Retargeter)) && !EnsurePresentationMeshes())
	{
		return false;
	}

	UCountyCharacterRetargetAnimInstance* AnimInstance = Cast<UCountyCharacterRetargetAnimInstance>(PresentationMesh->GetAnimInstance());
	if (!AnimInstance)
	{
		return false;
	}

	if (bVehiclePosePresentationActive && VehiclePoseSource == InVehiclePoseSource)
	{
		return true;
	}
	if (bVehiclePosePresentationActive)
	{
		EndVehiclePosePresentation();
	}

	if (IsValid(SourceMesh))
	{
		PresentationMesh->RemoveTickPrerequisiteComponent(SourceMesh);
	}
	if (IsValid(VehiclePoseSource))
	{
		PresentationMesh->RemoveTickPrerequisiteComponent(VehiclePoseSource);
	}

	VehiclePoseSource = InVehiclePoseSource;
	PresentationMesh->AddTickPrerequisiteComponent(VehiclePoseSource);
	AnimInstance->ConfigureRetargetSource(VehiclePoseSource, Retargeter);
	bVehiclePosePresentationActive = true;
	return true;
}

void UCountyCharacterAppearanceComponent::SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets)
{
	if (USkeletalMeshComponent* RenderedBody = PresentationMesh.Get())
	{
		if (UCountyCharacterRetargetAnimInstance* AnimInstance = Cast<UCountyCharacterRetargetAnimInstance>(RenderedBody->GetAnimInstance()))
		{
			AnimInstance->SetVehicleSeatPoseTargets(Targets);
		}
	}
}

void UCountyCharacterAppearanceComponent::SetFirstPersonCameraPresentation(const bool bFirstPerson)
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const bool bIsAiControlled = OwnerPawn && OwnerPawn->GetController() && !OwnerPawn->IsPlayerControlled();
	const bool bShouldHideHead = bFirstPerson && !bCutsceneForceHeadVisible && !bIsAiControlled && (!OwnerPawn || !OwnerPawn->GetName().Contains(TEXT("Citizen")));
	bLastFirstPersonHideHead = bShouldHideHead;

	if (PresentationMesh)
	{
		PresentationMesh->SetVisibility(true, false);
		PresentationMesh->SetHiddenInGame(false, false);
		PresentationMesh->SetOnlyOwnerSee(false);
		PresentationMesh->SetOwnerNoSee(false);
		if (bShouldHideHead)
		{
			if (PresentationMesh->GetBoneIndex(TEXT("head")) != INDEX_NONE)
			{
				PresentationMesh->HideBoneByName(TEXT("head"), PBO_None);
			}
		}
		else
		{
			PresentationMesh->UnHideBoneByName(TEXT("head"));
		}
	}
	if (HairMesh)
	{
		HairMesh->SetOwnerNoSee(bShouldHideHead);
	}
	if (PiercingMesh)
	{
		PiercingMesh->SetOwnerNoSee(bShouldHideHead);
	}
	for (int32 Index = 0; Index < ClothingMeshes.Num(); ++Index)
	{
		USkeletalMeshComponent* ClothingMesh = ClothingMeshes[Index];
		if (ClothingMesh)
		{
			ClothingMesh->SetOwnerNoSee(bShouldHideHead && Index == 3);
		}
	}
}

FCountyCharacterVehicleFitMetrics UCountyCharacterAppearanceComponent::GetVehicleFitMetrics() const
{
	const float HeightCm = FMath::Lerp(155.0f, 195.0f, FMath::Clamp(Appearance.Height, 0.0f, 1.0f));
	const bool bMale = Appearance.BodyPreset == ECountyCharacterBodyPreset::Male;
	const float BodyFat = FMath::Clamp(Appearance.BodyFat, 0.0f, 1.0f);
	const float Muscularity = FMath::Clamp(Appearance.Muscularity, 0.0f, 1.0f);

	FCountyCharacterVehicleFitMetrics Metrics;
	Metrics.StandingHeightCm = HeightCm;
	Metrics.SeatedHeadAbovePelvisCm = HeightCm * 0.48f;
	Metrics.ShoulderAbovePelvisCm = HeightCm * 0.29f;
	Metrics.ShoulderWidthCm = (bMale ? 43.0f : 39.0f) + BodyFat * 5.0f + Muscularity * 5.0f;
	Metrics.HipWidthCm = (bMale ? 36.0f : 39.0f) + BodyFat * 7.0f;
	Metrics.UpperArmLengthCm = HeightCm * 0.185f;
	Metrics.ForearmLengthCm = HeightCm * 0.155f;
	Metrics.ThighLengthCm = HeightCm * 0.245f;
	Metrics.LowerLegLengthCm = HeightCm * 0.245f;
	Metrics.FootLengthCm = HeightCm * 0.15f;
	if (SourceMesh)
	{
		const auto BoneDistance = [this](const FName FirstBone, const FName SecondBone) -> TOptional<float>
		{
			if (!SourceMesh->DoesSocketExist(FirstBone) || !SourceMesh->DoesSocketExist(SecondBone))
			{
				return TOptional<float>();
			}
			const FVector First = SourceMesh->GetSocketTransform(FirstBone, RTS_Component).GetLocation();
			const FVector Second = SourceMesh->GetSocketTransform(SecondBone, RTS_Component).GetLocation();
			const float DistanceCm = FVector::Distance(First, Second);
			return DistanceCm > KINDA_SMALL_NUMBER ? TOptional<float>(DistanceCm) : TOptional<float>();
		};
		const auto AveragePair = [](const TOptional<float>& Left, const TOptional<float>& Right, const float Fallback)
		{
			if (Left.IsSet() && Right.IsSet()) { return (Left.GetValue() + Right.GetValue()) * 0.5f; }
			if (Left.IsSet()) { return Left.GetValue(); }
			if (Right.IsSet()) { return Right.GetValue(); }
			return Fallback;
		};
		Metrics.UpperArmLengthCm = AveragePair(BoneDistance(TEXT("upperarm_l"), TEXT("lowerarm_l")),
			BoneDistance(TEXT("upperarm_r"), TEXT("lowerarm_r")), Metrics.UpperArmLengthCm);
		Metrics.ForearmLengthCm = AveragePair(BoneDistance(TEXT("lowerarm_l"), TEXT("hand_l")),
			BoneDistance(TEXT("lowerarm_r"), TEXT("hand_r")), Metrics.ForearmLengthCm);
		Metrics.ThighLengthCm = AveragePair(BoneDistance(TEXT("thigh_l"), TEXT("calf_l")),
			BoneDistance(TEXT("thigh_r"), TEXT("calf_r")), Metrics.ThighLengthCm);
		Metrics.LowerLegLengthCm = AveragePair(BoneDistance(TEXT("calf_l"), TEXT("foot_l")),
			BoneDistance(TEXT("calf_r"), TEXT("foot_r")), Metrics.LowerLegLengthCm);
		Metrics.FootLengthCm = AveragePair(BoneDistance(TEXT("foot_l"), TEXT("ball_l")),
			BoneDistance(TEXT("foot_r"), TEXT("ball_r")), Metrics.FootLengthCm);
	}
	return Metrics;
}

void UCountyCharacterAppearanceComponent::EndVehiclePosePresentation()
{
	SetVehicleSeatPoseTargets(FCountyVehicleSeatPoseTargets());
	if (!bVehiclePosePresentationActive)
	{
		return;
	}

	if (IsValid(VehiclePoseSource) && IsValid(PresentationMesh))
	{
		PresentationMesh->RemoveTickPrerequisiteComponent(VehiclePoseSource);
	}
	VehiclePoseSource = nullptr;
	bVehiclePosePresentationActive = false;

	if (IsValid(PresentationMesh) && IsValid(SourceMesh) && IsValid(Retargeter))
	{
		PresentationMesh->AddTickPrerequisiteComponent(SourceMesh);
		if (UCountyCharacterRetargetAnimInstance* AnimInstance = Cast<UCountyCharacterRetargetAnimInstance>(PresentationMesh->GetAnimInstance()))
		{
			AnimInstance->ConfigureRetargetSource(SourceMesh, Retargeter);
		}
	}
}

void UCountyCharacterAppearanceComponent::RestoreSourceMeshState()
{
	if (SourceMesh)
	{
		SourceMesh->SetVisibility(bSourceWasVisible, true);
		SourceMesh->SetHiddenInGame(bSourceWasHiddenInGame, true);
	}
}

int32 UCountyCharacterAppearanceComponent::GetBodyPresetIndex() const
{
	return Appearance.BodyPreset == ECountyCharacterBodyPreset::Male ? 0 : 1;
}

int32 UCountyCharacterAppearanceComponent::GetFacePresetIndex() const
{
	for (int32 Index = 0; Index < FacePresetCount; ++Index)
	{
		if (Appearance.FacePresetId == GetFacePresetIdForIndex(Index))
		{
			return Index;
		}
	}
	return 0;
}

int32 UCountyCharacterAppearanceComponent::GetHairStyleIndex() const
{
	for (int32 Index = 0; Index < HairStyleCount; ++Index)
	{
		if (Appearance.HairStyleId == GetHairStyleIdForIndex(Index))
		{
			return Index;
		}
	}
	return 0;
}

int32 UCountyCharacterAppearanceComponent::GetShirtStyleIndex() const { return FMath::Max(0, CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::ShirtOptions, Appearance.ShirtStyleId)); }
int32 UCountyCharacterAppearanceComponent::GetPantsStyleIndex() const { return FMath::Max(0, CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::PantsOptions, Appearance.PantsStyleId)); }
int32 UCountyCharacterAppearanceComponent::GetShoesStyleIndex() const { return FMath::Max(0, CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::ShoesOptions, Appearance.ShoesStyleId)); }
int32 UCountyCharacterAppearanceComponent::GetHatStyleIndex() const { return FMath::Max(0, CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::HatOptions, Appearance.HatStyleId)); }

FName UCountyCharacterAppearanceComponent::GetBodyPresetId() const
{
	return GetBodyPresetIdForIndex(GetBodyPresetIndex());
}

bool UCountyCharacterAppearanceComponent::IsValidBodyPresetIndex(const int32 PresetIndex) { return PresetIndex >= 0 && PresetIndex < BodyPresetCount; }
bool UCountyCharacterAppearanceComponent::IsValidFacePresetIndex(const int32 PresetIndex) { return PresetIndex >= 0 && PresetIndex < FacePresetCount; }
bool UCountyCharacterAppearanceComponent::IsValidHairStyleIndex(const int32 StyleIndex) { return StyleIndex >= 0 && StyleIndex < HairStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidShirtStyleIndex(const int32 StyleIndex) { return StyleIndex >= 0 && StyleIndex < ShirtStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidPantsStyleIndex(const int32 StyleIndex) { return StyleIndex >= 0 && StyleIndex < PantsStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidShoesStyleIndex(const int32 StyleIndex) { return StyleIndex >= 0 && StyleIndex < ShoesStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidHatStyleIndex(const int32 StyleIndex) { return StyleIndex >= 0 && StyleIndex < HatStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidSkinToneIndex(const int32 Index) { return Index >= 0 && Index < SkinToneCount; }
bool UCountyCharacterAppearanceComponent::IsValidEyeColorIndex(const int32 Index) { return Index >= 0 && Index < EyeColorCount; }
bool UCountyCharacterAppearanceComponent::IsValidFacialHairIndex(const int32 Index) { return Index >= 0 && Index < FacialHairStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidMakeupIndex(const int32 Index) { return Index >= 0 && Index < MakeupStyleCount; }
bool UCountyCharacterAppearanceComponent::IsValidPiercingIndex(const int32 Index) { return Index >= 0 && Index < PiercingStyleCount; }

FName UCountyCharacterAppearanceComponent::GetBodyPresetIdForIndex(const int32 PresetIndex)
{
	return IsValidBodyPresetIndex(PresetIndex) ? FName(CountyCharacterAppearance::BodyIds[PresetIndex]) : NAME_None;
}

FName UCountyCharacterAppearanceComponent::GetFacePresetIdForIndex(const int32 PresetIndex)
{
	return IsValidFacePresetIndex(PresetIndex) ? FName(CountyCharacterAppearance::FaceIds[PresetIndex]) : NAME_None;
}

FName UCountyCharacterAppearanceComponent::GetHairStyleIdForIndex(const int32 StyleIndex)
{
	return IsValidHairStyleIndex(StyleIndex) ? FName(CountyCharacterAppearance::HairIds[StyleIndex]) : NAME_None;
}

FName UCountyCharacterAppearanceComponent::GetShirtStyleIdForIndex(const int32 StyleIndex) { return IsValidShirtStyleIndex(StyleIndex) ? CountyCharacterAppearance::GetStyleId(CountyCharacterAppearance::ShirtOptions, StyleIndex) : NAME_None; }
FName UCountyCharacterAppearanceComponent::GetPantsStyleIdForIndex(const int32 StyleIndex) { return IsValidPantsStyleIndex(StyleIndex) ? CountyCharacterAppearance::GetStyleId(CountyCharacterAppearance::PantsOptions, StyleIndex) : NAME_None; }
FName UCountyCharacterAppearanceComponent::GetShoesStyleIdForIndex(const int32 StyleIndex) { return IsValidShoesStyleIndex(StyleIndex) ? CountyCharacterAppearance::GetStyleId(CountyCharacterAppearance::ShoesOptions, StyleIndex) : NAME_None; }
FName UCountyCharacterAppearanceComponent::GetHatStyleIdForIndex(const int32 StyleIndex) { return IsValidHatStyleIndex(StyleIndex) ? CountyCharacterAppearance::GetStyleId(CountyCharacterAppearance::HatOptions, StyleIndex) : NAME_None; }

FText UCountyCharacterAppearanceComponent::GetBodyPresetDisplayName(const int32 PresetIndex)
{
	switch (PresetIndex)
	{
	case 0: return NSLOCTEXT("CountyCharacterAppearance", "MaleBodyPreset", "Male body");
	case 1: return NSLOCTEXT("CountyCharacterAppearance", "FemaleBodyPreset", "Female body");
	default: return NSLOCTEXT("CountyCharacterAppearance", "InvalidBodyPreset", "Unavailable body preset");
	}
}

FText UCountyCharacterAppearanceComponent::GetFacePresetDisplayName(const int32 PresetIndex)
{
	return IsValidFacePresetIndex(PresetIndex)
		? FText::FromString(CountyCharacterAppearance::FacePresets[PresetIndex].Label)
		: NSLOCTEXT("CountyCharacterAppearance", "InvalidFacePreset", "Unavailable face preset");
}

FText UCountyCharacterAppearanceComponent::GetHairStyleDisplayName(const int32 StyleIndex)
{
	return IsValidHairStyleIndex(StyleIndex)
		? FText::FromString(CountyCharacterAppearance::HairLabels[StyleIndex])
		: NSLOCTEXT("CountyCharacterAppearance", "InvalidHairStyle", "Unavailable hairstyle");
}

FText UCountyCharacterAppearanceComponent::GetShirtStyleDisplayName(const int32 StyleIndex) { return CountyCharacterAppearance::GetStyleLabel(CountyCharacterAppearance::ShirtOptions, StyleIndex); }
FText UCountyCharacterAppearanceComponent::GetPantsStyleDisplayName(const int32 StyleIndex) { return CountyCharacterAppearance::GetStyleLabel(CountyCharacterAppearance::PantsOptions, StyleIndex); }
FText UCountyCharacterAppearanceComponent::GetShoesStyleDisplayName(const int32 StyleIndex) { return CountyCharacterAppearance::GetStyleLabel(CountyCharacterAppearance::ShoesOptions, StyleIndex); }
FText UCountyCharacterAppearanceComponent::GetHatStyleDisplayName(const int32 StyleIndex) { return CountyCharacterAppearance::GetStyleLabel(CountyCharacterAppearance::HatOptions, StyleIndex); }

FText UCountyCharacterAppearanceComponent::GetSkinToneDisplayName(const int32 Index)
{
	return IsValidSkinToneIndex(Index) ? FText::FromString(CountyCharacterAppearance::SkinToneLabels[Index]) : FText::GetEmpty();
}

FText UCountyCharacterAppearanceComponent::GetEyeColorDisplayName(const int32 Index)
{
	return IsValidEyeColorIndex(Index) ? FText::FromString(CountyCharacterAppearance::EyeColorLabels[Index]) : FText::GetEmpty();
}

FText UCountyCharacterAppearanceComponent::GetFacialHairDisplayName(const int32 Index)
{
	return IsValidFacialHairIndex(Index) ? FText::FromString(CountyCharacterAppearance::FacialHairLabels[Index]) : FText::GetEmpty();
}

FText UCountyCharacterAppearanceComponent::GetMakeupDisplayName(const int32 Index)
{
	return IsValidMakeupIndex(Index) ? FText::FromString(CountyCharacterAppearance::MakeupLabels[Index]) : FText::GetEmpty();
}

FText UCountyCharacterAppearanceComponent::GetPiercingDisplayName(const int32 Index)
{
	return IsValidPiercingIndex(Index) ? FText::FromString(CountyCharacterAppearance::PiercingLabels[Index]) : FText::GetEmpty();
}

FCountyCharacterAppearance UCountyCharacterAppearanceComponent::MakePreset(
	const int32 BodyIndex,
	const int32 FaceIndex,
	const int32 HairIndex)
{
	FCountyCharacterAppearance Result;
	Result.BodyPreset = BodyIndex == 0 ? ECountyCharacterBodyPreset::Male : ECountyCharacterBodyPreset::Female;
	Result.FacePresetId = GetFacePresetIdForIndex(FaceIndex);
	Result.HairStyleId = GetHairStyleIdForIndex(HairIndex);
	if (IsValidFacePresetIndex(FaceIndex))
	{
		for (int32 MorphIndex = 0; MorphIndex < UE_ARRAY_COUNT(CountyCharacterAppearance::FacialMorphBaseNames); ++MorphIndex)
		{
			FCountyCharacterMorphValue& Morph = Result.FacialMorphValues.AddDefaulted_GetRef();
			Morph.TargetName = FName(CountyCharacterAppearance::FacialMorphBaseNames[MorphIndex]);
			Morph.Value = CountyCharacterAppearance::FacePresets[FaceIndex].Values[MorphIndex];
		}
	}
	return Result;
}

bool UCountyCharacterAppearanceComponent::NormalizeAppearance(FCountyCharacterAppearance& InOutAppearance)
{
	InOutAppearance.Version = FCountyCharacterAppearance::CurrentVersion;
	InOutAppearance.BodyPreset = static_cast<uint8>(InOutAppearance.BodyPreset) == 0
		? ECountyCharacterBodyPreset::Male
		: ECountyCharacterBodyPreset::Female;
	if (GetFacePresetIdForIndex(0) == NAME_None)
	{
		return false;
	}
	bool bFaceFound = false;
	for (int32 Index = 0; Index < FacePresetCount; ++Index)
	{
		bFaceFound |= InOutAppearance.FacePresetId == GetFacePresetIdForIndex(Index);
	}
	if (!bFaceFound)
	{
		InOutAppearance.FacePresetId = GetFacePresetIdForIndex(0);
	}
	bool bHairFound = false;
	for (int32 Index = 0; Index < HairStyleCount; ++Index)
	{
		bHairFound |= InOutAppearance.HairStyleId == GetHairStyleIdForIndex(Index);
	}
	if (!bHairFound)
	{
		InOutAppearance.HairStyleId = GetHairStyleIdForIndex(0);
	}
	if (CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::ShirtOptions, InOutAppearance.ShirtStyleId) == INDEX_NONE)
	{
		InOutAppearance.ShirtStyleId = GetShirtStyleIdForIndex(0);
	}
	if (CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::PantsOptions, InOutAppearance.PantsStyleId) == INDEX_NONE)
	{
		InOutAppearance.PantsStyleId = GetPantsStyleIdForIndex(0);
	}
	if (CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::ShoesOptions, InOutAppearance.ShoesStyleId) == INDEX_NONE)
	{
		InOutAppearance.ShoesStyleId = GetShoesStyleIdForIndex(0);
	}
	if (CountyCharacterAppearance::FindStyleIndex(CountyCharacterAppearance::HatOptions, InOutAppearance.HatStyleId) == INDEX_NONE)
	{
		InOutAppearance.HatStyleId = GetHatStyleIdForIndex(0);
	}
	if (static_cast<uint8>(InOutAppearance.OutfitPreset) > static_cast<uint8>(ECountyCharacterOutfitPreset::Custom))
	{
		InOutAppearance.OutfitPreset = ECountyCharacterOutfitPreset::Custom;
	}
	InOutAppearance.Height = FMath::Clamp(InOutAppearance.Height, 0.0f, 1.0f);
	InOutAppearance.BodyFat = FMath::Clamp(InOutAppearance.BodyFat, 0.0f, 1.0f);
	InOutAppearance.Muscularity = FMath::Clamp(InOutAppearance.Muscularity, 0.0f, 1.0f);
	InOutAppearance.BodyProportions = FMath::Clamp(InOutAppearance.BodyProportions, 0.0f, 1.0f);
	InOutAppearance.ChestSilhouette = FMath::Clamp(InOutAppearance.ChestSilhouette, 0.0f, 1.0f);
	InOutAppearance.AgeMature = FMath::Clamp(InOutAppearance.AgeMature, 0.0f, 1.0f);
	InOutAppearance.SkinToneIndex = FMath::Clamp(InOutAppearance.SkinToneIndex, 0, SkinToneCount - 1);
	InOutAppearance.EyeColorIndex = FMath::Clamp(InOutAppearance.EyeColorIndex, 0, EyeColorCount - 1);
	InOutAppearance.FacialHairIndex = FMath::Clamp(InOutAppearance.FacialHairIndex, 0, FacialHairStyleCount - 1);
	InOutAppearance.MakeupIndex = FMath::Clamp(InOutAppearance.MakeupIndex, 0, MakeupStyleCount - 1);
	InOutAppearance.PiercingIndex = FMath::Clamp(InOutAppearance.PiercingIndex, 0, PiercingStyleCount - 1);

	for (FCountyCharacterMorphValue& Morph : InOutAppearance.FacialMorphValues)
	{
		Morph.Value = FMath::Clamp(Morph.Value, -1.0f, 1.0f);
	}
	if (InOutAppearance.FacialMorphValues.IsEmpty())
	{
		const int32 FaceIndex = [&InOutAppearance]()
		{
			for (int32 Index = 0; Index < FacePresetCount; ++Index)
			{
				if (InOutAppearance.FacePresetId == GetFacePresetIdForIndex(Index)) return Index;
			}
			return 0;
		}();
		const FCountyCharacterAppearance Defaults = MakePreset(
			InOutAppearance.BodyPreset == ECountyCharacterBodyPreset::Male ? 0 : 1, FaceIndex, 0);
		InOutAppearance.FacialMorphValues = Defaults.FacialMorphValues;
	}
	return true;
}

USkeletalMesh* UCountyCharacterAppearanceComponent::LoadBodyMesh()
{
	return Cast<USkeletalMesh>(FSoftObjectPath(CountyCharacterAppearance::BodyMeshPath).TryLoad());
}

USkeletalMesh* UCountyCharacterAppearanceComponent::LoadHairMesh(const int32 StyleIndex)
{
	return IsValidHairStyleIndex(StyleIndex) && StyleIndex > 0
		? Cast<USkeletalMesh>(FSoftObjectPath(CountyCharacterAppearance::HairMeshPaths[StyleIndex - 1]).TryLoad())
		: nullptr;
}

bool UCountyCharacterAppearanceComponent::EnsurePresentationMeshes()
{
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	SourceMesh = Character ? Character->GetMesh() : nullptr;
	USkeletalMesh* BodyAsset = LoadBodyMesh();
	UIKRetargeter* LoadedRetargeter = Cast<UIKRetargeter>(FSoftObjectPath(CountyCharacterAppearance::RetargeterPath).TryLoad());
	if (!Character || !SourceMesh || !BodyAsset || !BodyAsset->GetSkeleton() || !LoadedRetargeter)
	{
		UE_LOG(LogTemp, Error, TEXT("Character appearance could not load the body, source mesh, or runtime IK retargeter for %s."), *GetNameSafe(Character));
		return false;
	}
	Retargeter = LoadedRetargeter;

	if (!PresentationMesh)
	{
		PresentationMesh = NewObject<USkeletalMeshComponent>(Character, TEXT("CountyAppearanceMesh"));
		if (!PresentationMesh)
		{
			return false;
		}
		PresentationMesh->SetupAttachment(Character->GetRootComponent());
		PresentationMesh->SetRelativeTransform(SourceMesh->GetRelativeTransform());
		PresentationMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		PresentationMesh->SetCollisionObjectType(ECC_Pawn);
		PresentationMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		PresentationMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		if (UPhysicalMaterial* CharacterSurface = NewObject<UPhysicalMaterial>(Character, TEXT("CountyCharacterSurface")))
		{
			CharacterSurface->SurfaceType = SurfaceType8;
			PresentationMesh->SetPhysMaterialOverride(CharacterSurface);
		}
		PresentationMesh->SetGenerateOverlapEvents(false);
		PresentationMesh->SetCanEverAffectNavigation(false);
		PresentationMesh->SetReceivesDecals(false);
		PresentationMesh->SetCastShadow(true);
		PresentationMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		PresentationMesh->SetSkeletalMesh(BodyAsset);
		ApplyBodyMaterials();
		PresentationMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		PresentationMesh->SetAnimInstanceClass(UCountyCharacterRetargetAnimInstance::StaticClass());
		PresentationMesh->RegisterComponent();
		PresentationMesh->AddTickPrerequisiteComponent(SourceMesh);
		bSourceWasVisible = SourceMesh->IsVisible();
		bSourceWasHiddenInGame = SourceMesh->bHiddenInGame;
		SourceMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
		SourceMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		SourceMesh->SetVisibility(false, true);
		SourceMesh->SetHiddenInGame(true, true);
	}

	if (UCountyCharacterRetargetAnimInstance* AnimInstance = Cast<UCountyCharacterRetargetAnimInstance>(PresentationMesh->GetAnimInstance()))
	{
		AnimInstance->ConfigureRetargetSource(
			bVehiclePosePresentationActive && IsValid(VehiclePoseSource) ? VehiclePoseSource.Get() : SourceMesh.Get(),
			Retargeter);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Character appearance mesh did not create its runtime retarget animation instance on %s."), *GetNameSafe(Character));
		return false;
	}

	if (!HairMesh)
	{
		HairMesh = NewObject<USkeletalMeshComponent>(Character, TEXT("CountyAppearanceHair"));
		if (!HairMesh)
		{
			return false;
		}
		HairMesh->SetupAttachment(PresentationMesh);
		HairMesh->SetRelativeTransform(FTransform::Identity);
		HairMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HairMesh->SetGenerateOverlapEvents(false);
		HairMesh->SetCanEverAffectNavigation(false);
		HairMesh->SetReceivesDecals(false);
		HairMesh->SetCastShadow(true);
		HairMesh->bUseBoundsFromLeaderPoseComponent = true;
		HairMesh->RegisterComponent();
		HairMesh->SetLeaderPoseComponent(PresentationMesh, true);
	}

	if (!PiercingMesh)
	{
		PiercingMesh = NewObject<UStaticMeshComponent>(Character, TEXT("CountyAppearancePiercings"));
		if (PiercingMesh)
		{
			const FName HeadSocket = (PresentationMesh->DoesSocketExist(TEXT("head")) || PresentationMesh->GetBoneIndex(TEXT("head")) != INDEX_NONE)
				? FName(TEXT("head"))
				: NAME_None;
			PiercingMesh->SetupAttachment(PresentationMesh, HeadSocket);
			PiercingMesh->SetRelativeTransform(FTransform::Identity);
			PiercingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PiercingMesh->SetGenerateOverlapEvents(false);
			PiercingMesh->SetCanEverAffectNavigation(false);
			PiercingMesh->SetReceivesDecals(false);
			PiercingMesh->SetCastShadow(false);
			PiercingMesh->SetVisibility(false, false);
			PiercingMesh->RegisterComponent();
		}
	}

	if (ClothingMeshes.IsEmpty())
	{
		ClothingMeshes.Reserve(UE_ARRAY_COUNT(CountyCharacterAppearance::ClothingComponentNames));
		for (const TCHAR* ComponentName : CountyCharacterAppearance::ClothingComponentNames)
		{
			USkeletalMeshComponent* ClothingMesh = NewObject<USkeletalMeshComponent>(Character, FName(ComponentName));
			if (!ClothingMesh)
			{
				return false;
			}
			ClothingMesh->SetupAttachment(PresentationMesh);
			ClothingMesh->SetRelativeTransform(FTransform::Identity);
			ClothingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			ClothingMesh->SetGenerateOverlapEvents(false);
			ClothingMesh->SetCanEverAffectNavigation(false);
			ClothingMesh->SetReceivesDecals(false);
			ClothingMesh->SetCastShadow(true);
			ClothingMesh->bUseBoundsFromLeaderPoseComponent = true;
			ClothingMesh->RegisterComponent();
			ClothingMesh->SetLeaderPoseComponent(PresentationMesh, true);
			ClothingMeshes.Add(ClothingMesh);
		}
	}

	if (ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(Character))
	{
		PlayerCharacter->SetFootCameraMode(PlayerCharacter->IsFirstPersonView(), false);
	}
	return true;
}

void UCountyCharacterAppearanceComponent::ApplyBodyMaterials()
{
	if (!PresentationMesh || !PresentationMesh->GetSkeletalMeshAsset())
	{
		return;
	}

	static const FName MaterialSlotNames[] = {
		TEXT("Skin"), TEXT("Eyebrow"), TEXT("Eyelash"), TEXT("Eye"),
		TEXT("Iris"), TEXT("Cornea"), TEXT("Teeth"), TEXT("Tongue")
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(MaterialSlotNames) && Index < BodyMaterials.Num(); ++Index)
	{
		const int32 SlotIndex = PresentationMesh->GetMaterialIndex(MaterialSlotNames[Index]);
		if (SlotIndex != INDEX_NONE && BodyMaterials[Index])
		{
			PresentationMesh->SetMaterial(SlotIndex, BodyMaterials[Index]);
			if (Index == 0 || Index == 4)
			{
				if (UMaterialInstanceDynamic* MID = PresentationMesh->CreateAndSetMaterialInstanceDynamic(SlotIndex))
				{
					if (Index == 0)
					{
						const int32 SkinIdx = FMath::Clamp(Appearance.SkinToneIndex, 0, SkinToneCount - 1);
						if (UTexture2D* SkinTex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::SkinTexPaths[SkinIdx]))
						{
							MID->SetTextureParameterValue(TEXT("BaseColorTexture"), SkinTex);
							MID->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor::White);
						}
						else
						{
							// Hard fallback safety when AAA skin textures have not been imported yet
							MID->SetVectorParameterValue(TEXT("BaseColorFactor"), CountyCharacterAppearance::SkinFallbackColors[SkinIdx]);
						}
						MID->SetScalarParameterValue(TEXT("RoughnessFactor"), 0.46f);
						MID->SetScalarParameterValue(TEXT("MetallicFactor"), 0.0f);

						const int32 MakeupIdx = FMath::Clamp(Appearance.MakeupIndex, 0, MakeupStyleCount - 1);
						if (UTexture2D* MakeupTex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::MakeupTexPaths[MakeupIdx]))
						{
							MID->SetTextureParameterValue(TEXT("MakeupOverlayTexture"), MakeupTex);
						}
						MID->SetScalarParameterValue(TEXT("MakeupOpacity"), MakeupIdx > 0 ? 1.0f : 0.0f);

						const int32 FacialHairIdx = FMath::Clamp(Appearance.FacialHairIndex, 0, FacialHairStyleCount - 1);
						if (UTexture2D* FacialHairTex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::FacialHairTexPaths[FacialHairIdx]))
						{
							MID->SetTextureParameterValue(TEXT("FacialHairOverlayTexture"), FacialHairTex);
						}
						MID->SetScalarParameterValue(TEXT("FacialHairOpacity"), FacialHairIdx > 0 ? 1.0f : 0.0f);
					}
					else
					{
						const int32 EyeIdx = FMath::Clamp(Appearance.EyeColorIndex, 0, EyeColorCount - 1);
						MID->SetVectorParameterValue(TEXT("BaseColorFactor"), CountyCharacterAppearance::EyeColors[EyeIdx]);
						MID->SetScalarParameterValue(TEXT("RoughnessFactor"), 0.12f);
					}
				}
			}
		}
	}
}

void UCountyCharacterAppearanceComponent::ApplyPiercingStyle()
{
	if (!PiercingMesh)
	{
		return;
	}
	const int32 PiercingIdx = FMath::Clamp(Appearance.PiercingIndex, 0, PiercingStyleCount - 1);
	if (PiercingIdx <= 0)
	{
		PiercingMesh->SetStaticMesh(nullptr);
		PiercingMesh->SetVisibility(false, false);
		return;
	}
	// Hard fallback safety: if the 3D piercing mesh hasn't been imported yet, hide cleanly with zero crashes.
	UStaticMesh* LoadedPiercing = CountyCharacterAppearance::TryLoadStaticMeshSafe(CountyCharacterAppearance::PiercingAssetPaths[PiercingIdx]);
	if (!LoadedPiercing)
	{
		PiercingMesh->SetStaticMesh(nullptr);
		PiercingMesh->SetVisibility(false, false);
		return;
	}
	if (PresentationMesh)
	{
		const FName HeadSocket = (PresentationMesh->DoesSocketExist(TEXT("head")) || PresentationMesh->GetBoneIndex(TEXT("head")) != INDEX_NONE)
			? FName(TEXT("head"))
			: NAME_None;
		PiercingMesh->AttachToComponent(PresentationMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HeadSocket);
	}
	PiercingMesh->SetStaticMesh(LoadedPiercing);
	PiercingMesh->SetRelativeTransform(FTransform::Identity);
	PiercingMesh->SetVisibility(true, false);
	PiercingMesh->SetOwnerNoSee(bLastFirstPersonHideHead);
}

void UCountyCharacterAppearanceComponent::ApplyMorphsToMesh(USkeletalMeshComponent* Mesh, const bool bIncludeBodyShape) const
{
	if (!Mesh || !Mesh->GetSkeletalMeshAsset())
	{
		return;
	}
	Mesh->ClearMorphTargets();
	Mesh->SetMorphTarget(TEXT("gender_male"), Appearance.BodyPreset == ECountyCharacterBodyPreset::Male ? 1.0f : 0.0f);
	Mesh->SetMorphTarget(TEXT("gender_female"), Appearance.BodyPreset == ECountyCharacterBodyPreset::Female ? 1.0f : 0.0f);
	if (bIncludeBodyShape)
	{
		CountyCharacterAppearance::ApplyRangeMorph(Mesh, TEXT("height_short"), TEXT("height_tall"), Appearance.Height);
		CountyCharacterAppearance::ApplyRangeMorph(Mesh, TEXT("weight_min"), TEXT("weight_max"), Appearance.BodyFat);
		CountyCharacterAppearance::ApplyRangeMorph(Mesh, TEXT("muscle_min"), TEXT("muscle_max"), Appearance.Muscularity);
		CountyCharacterAppearance::ApplyRangeMorph(Mesh, TEXT("proportions_ideal"), TEXT("proportions_uncommon"), Appearance.BodyProportions);
		CountyCharacterAppearance::ApplyRangeMorph(Mesh, TEXT("breast_cup_min"), TEXT("breast_cup_max"), Appearance.ChestSilhouette);
		Mesh->SetMorphTarget(TEXT("age_old"), FMath::Clamp(Appearance.AgeMature, 0.0f, 1.0f));
	}
	for (const FCountyCharacterMorphValue& Morph : Appearance.FacialMorphValues)
	{
		if (Morph.TargetName.IsNone())
		{
			continue;
		}
		const FString BaseName = Morph.TargetName.ToString();
		const FString DecreaseTarget = BaseName + TEXT("_decr");
		const FString IncreaseTarget = BaseName + TEXT("_incr");
		Mesh->SetMorphTarget(FName(DecreaseTarget), FMath::Max(0.0f, -Morph.Value));
		Mesh->SetMorphTarget(FName(IncreaseTarget), FMath::Max(0.0f, Morph.Value));
	}
}

void UCountyCharacterAppearanceComponent::ApplyBodyAndFaceMorphs()
{
	ApplyMorphsToMesh(PresentationMesh, true);
	ApplyMorphsToMesh(HairMesh, false);
	for (int32 Index = 0; Index < ClothingMeshes.Num(); ++Index)
	{
		USkeletalMeshComponent* ClothingMesh = ClothingMeshes[Index];
		if (ClothingMesh)
		{
			ApplyMorphsToMesh(ClothingMesh, true);
		}
	}
	if (PresentationMesh)
	{
		if (UCountyCharacterRetargetAnimInstance* RetargetAnim = Cast<UCountyCharacterRetargetAnimInstance>(PresentationMesh->GetAnimInstance()))
		{
			RetargetAnim->SetHandNormalization(Appearance.BodyPreset == ECountyCharacterBodyPreset::Male, Appearance.Height);
		}
	}
}

void UCountyCharacterAppearanceComponent::ApplyHairStyle()
{
	if (!HairMesh)
	{
		return;
	}
	const int32 HairIndex = GetHairStyleIndex();
	USkeletalMesh* HairAsset = LoadHairMesh(HairIndex);
	if (HairIndex > 0 && !HairAsset)
	{
		UE_LOG(LogTemp, Error, TEXT("Requested hair asset '%s' could not be loaded."), *GetHairStyleId().ToString());
		HairMesh->SetVisibility(false, true);
		return;
	}
	HairMesh->SetSkeletalMesh(HairAsset);
	HairMesh->SetLeaderPoseComponent(PresentationMesh, true);
	const bool bWearingHat = GetHatStyleIndex() > 0;
	HairMesh->SetVisibility(HairIndex > 0 && !bWearingHat, true);
	if (HairIndex > 0 && !bWearingHat)
	{
		ApplyMorphsToMesh(HairMesh, false);
		if (HairIndex < UE_ARRAY_COUNT(CountyCharacterAppearance::HairTexPaths) && CountyCharacterAppearance::HairTexPaths[HairIndex])
		{
			if (UTexture2D* HairTex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::HairTexPaths[HairIndex]))
			{
				if (UMaterialInstanceDynamic* MID = HairMesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					MID->SetTextureParameterValue(TEXT("BaseColorTexture"), HairTex);
					MID->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor::White);
					MID->SetScalarParameterValue(TEXT("RoughnessFactor"), 0.42f);
				}
			}
		}
	}
}

void UCountyCharacterAppearanceComponent::ApplySelectedClothing()
{
	if (ClothingMeshes.Num() != UE_ARRAY_COUNT(CountyCharacterAppearance::ClothingComponentNames))
	{
		return;
	}
	const int32 ShirtIdx = GetShirtStyleIndex();
	const int32 PantsIdx = GetPantsStyleIndex();
	USkeletalMesh* SelectedAssets[] = {
		CountyCharacterAppearance::LoadStyleMesh(CountyCharacterAppearance::ShirtOptions, ShirtIdx),
		CountyCharacterAppearance::LoadStyleMesh(CountyCharacterAppearance::PantsOptions, PantsIdx),
		CountyCharacterAppearance::LoadStyleMesh(CountyCharacterAppearance::ShoesOptions, GetShoesStyleIndex()),
		CountyCharacterAppearance::LoadStyleMesh(CountyCharacterAppearance::HatOptions, GetHatStyleIndex())
	};
	if (USkeletalMesh* OccupationTop = CountyCharacterAppearance::LoadOccupationClothingMesh(Appearance.OutfitPreset, 0))
	{
		SelectedAssets[0] = OccupationTop;
	}
	const bool bRequired[] = {true, true, true, GetHatStyleIndex() > 0};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SelectedAssets); ++Index)
	{
		USkeletalMeshComponent* ClothingMesh = ClothingMeshes[Index];
		USkeletalMesh* ClothingAsset = SelectedAssets[Index];
		if (!ClothingMesh || (bRequired[Index] && !ClothingAsset))
		{
			UE_LOG(LogTemp, Error, TEXT("A required selected wardrobe asset could not be loaded (slot %d)."), Index);
			if (ClothingMesh)
			{
				ClothingMesh->SetVisibility(false, true);
			}
			continue;
		}
		ClothingMesh->SetSkeletalMesh(ClothingAsset);
		ClothingMesh->SetLeaderPoseComponent(PresentationMesh, true);
		ClothingMesh->SetVisibility(ClothingAsset != nullptr, true);
		FLinearColor OutfitColor;
		if (ClothingAsset && CountyCharacterAppearance::GetOccupationClothingColor(Appearance.OutfitPreset, Index, OutfitColor))
		{
			if (UMaterialInstanceDynamic* DynamicMaterial = ClothingMesh->CreateAndSetMaterialInstanceDynamic(0))
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("BaseColorFactor"), OutfitColor);
				DynamicMaterial->SetScalarParameterValue(TEXT("RoughnessFactor"), 0.80f);
			}
		}
		else if (ClothingAsset && Index == 0 && ShirtIdx < UE_ARRAY_COUNT(CountyCharacterAppearance::ShirtTexPaths) && CountyCharacterAppearance::ShirtTexPaths[ShirtIdx])
		{
			if (UTexture2D* Tex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::ShirtTexPaths[ShirtIdx]))
			{
				if (UMaterialInstanceDynamic* MID = ClothingMesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					MID->SetTextureParameterValue(TEXT("BaseColorTexture"), Tex);
					MID->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor::White);
					MID->SetScalarParameterValue(TEXT("RoughnessFactor"), (ShirtIdx == 7 || ShirtIdx == 15 || ShirtIdx == 16) ? 0.42f : 0.78f);
				}
			}
		}
		else if (ClothingAsset && Index == 1 && PantsIdx < UE_ARRAY_COUNT(CountyCharacterAppearance::PantsTexPaths) && CountyCharacterAppearance::PantsTexPaths[PantsIdx])
		{
			if (UTexture2D* Tex = CountyCharacterAppearance::TryLoadTextureSafe(CountyCharacterAppearance::PantsTexPaths[PantsIdx]))
			{
				if (UMaterialInstanceDynamic* MID = ClothingMesh->CreateAndSetMaterialInstanceDynamic(0))
				{
					MID->SetTextureParameterValue(TEXT("BaseColorTexture"), Tex);
					MID->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor::White);
					MID->SetScalarParameterValue(TEXT("RoughnessFactor"), 0.84f);
				}
			}
		}
	}
}

bool UCountyCharacterAppearanceComponent::SaveCurrentAppearance() const
{
	UCountyCharacterAppearanceSaveGame* Save = Cast<UCountyCharacterAppearanceSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UCountyCharacterAppearanceSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}
	Save->Appearance = Appearance;
	if (!UGameplayStatics::SaveGameToSlot(Save, AppearanceSaveSlot.ToString(), 0))
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to save player appearance in slot '%s'."), *AppearanceSaveSlot.ToString());
		return false;
	}
	return true;
}

bool UCountyCharacterAppearanceComponent::ApplyAppearance(const FCountyCharacterAppearance& NewAppearance)
{
	FCountyCharacterAppearance Normalized = NewAppearance;
	if (!NormalizeAppearance(Normalized) || !EnsurePresentationMeshes())
	{
		return false;
	}
	USkeletalMesh* BodyAsset = LoadBodyMesh();
	if (!BodyAsset || !BodyAsset->GetSkeleton() || !PresentationMesh || PresentationMesh->GetSkeletalMeshAsset() != BodyAsset)
	{
		return false;
	}
	Appearance = MoveTemp(Normalized);
	ApplyBodyMaterials();
	ApplySelectedClothing();
	ApplyBodyAndFaceMorphs();
	ApplyHairStyle();
	ApplyPiercingStyle();
	if (ATP_ThirdPersonCharacter* PlayerCharacter = Cast<ATP_ThirdPersonCharacter>(GetOwner()))
	{
		PlayerCharacter->SetFootCameraMode(PlayerCharacter->IsFirstPersonView(), false);
	}
	return true;
}

bool UCountyCharacterAppearanceComponent::ApplyPresetIndices(
	const int32 BodyIndex,
	const int32 FaceIndex,
	const int32 HairIndex,
	const bool bSave)
{
	return ApplyCustomizationIndices(BodyIndex, FaceIndex, HairIndex, GetShirtStyleIndex(), GetPantsStyleIndex(), GetShoesStyleIndex(), GetHatStyleIndex(), bSave, GetOccupationOutfitIndex());
}

bool UCountyCharacterAppearanceComponent::ApplyCustomizationIndices(
	const int32 BodyIndex,
	const int32 FaceIndex,
	const int32 HairIndex,
	const int32 ShirtIndex,
	const int32 PantsIndex,
	const int32 ShoesIndex,
	const int32 HatIndex,
	const bool bSave,
	int32 OutfitIndex)
{
	if (OutfitIndex < 0 || OutfitIndex > static_cast<int32>(ECountyCharacterOutfitPreset::Custom))
	{
		return false;
	}
	int32 ResolvedShirtIndex = ShirtIndex;
	int32 ResolvedPantsIndex = PantsIndex;
	int32 ResolvedShoesIndex = ShoesIndex;
	int32 ResolvedHatIndex = HatIndex;
	if (OutfitIndex < static_cast<int32>(ECountyCharacterOutfitPreset::Custom))
	{
		const CountyCharacterAppearance::FOutfitStyles& Outfit = CountyCharacterAppearance::OutfitStyles[OutfitIndex];
		ResolvedShirtIndex = Outfit.Shirt;
		ResolvedPantsIndex = Outfit.Pants;
		ResolvedShoesIndex = Outfit.Shoes;
		ResolvedHatIndex = Outfit.Hat;
	}
	if (!IsValidBodyPresetIndex(BodyIndex) || !IsValidFacePresetIndex(FaceIndex) || !IsValidHairStyleIndex(HairIndex)
		|| !IsValidShirtStyleIndex(ResolvedShirtIndex) || !IsValidPantsStyleIndex(ResolvedPantsIndex)
		|| !IsValidShoesStyleIndex(ResolvedShoesIndex) || !IsValidHatStyleIndex(ResolvedHatIndex))
	{
		return false;
	}
	const FCountyCharacterAppearance PreviousAppearance = Appearance;
	const bool bPreserveFaceMorphs = (FaceIndex == GetFacePresetIndex() && !Appearance.FacialMorphValues.IsEmpty());
	FCountyCharacterAppearance NewAppearance = MakePreset(BodyIndex, FaceIndex, HairIndex);
	NewAppearance.Height = Appearance.Height;
	NewAppearance.BodyFat = Appearance.BodyFat;
	NewAppearance.Muscularity = Appearance.Muscularity;
	NewAppearance.BodyProportions = Appearance.BodyProportions;
	NewAppearance.ChestSilhouette = Appearance.ChestSilhouette;
	NewAppearance.AgeMature = Appearance.AgeMature;
	NewAppearance.SkinToneIndex = Appearance.SkinToneIndex;
	NewAppearance.EyeColorIndex = Appearance.EyeColorIndex;
	NewAppearance.FacialHairIndex = Appearance.FacialHairIndex;
	NewAppearance.MakeupIndex = Appearance.MakeupIndex;
	NewAppearance.PiercingIndex = Appearance.PiercingIndex;
	if (bPreserveFaceMorphs)
	{
		NewAppearance.FacialMorphValues = Appearance.FacialMorphValues;
	}
	NewAppearance.ShirtStyleId = GetShirtStyleIdForIndex(ResolvedShirtIndex);
	NewAppearance.PantsStyleId = GetPantsStyleIdForIndex(ResolvedPantsIndex);
	NewAppearance.ShoesStyleId = GetShoesStyleIdForIndex(ResolvedShoesIndex);
	NewAppearance.HatStyleId = GetHatStyleIdForIndex(ResolvedHatIndex);
	NewAppearance.OutfitPreset = static_cast<ECountyCharacterOutfitPreset>(OutfitIndex);
	if (!ApplyAppearance(NewAppearance))
	{
		ApplyAppearance(PreviousAppearance);
		return false;
	}
	if (bSave && !SaveCurrentAppearance())
	{
		ApplyAppearance(PreviousAppearance);
		return false;
	}
	return true;
}

bool UCountyCharacterAppearanceComponent::SetSkinToneIndex(const int32 SkinIndex, const bool bSave)
{
	if (!IsValidSkinToneIndex(SkinIndex)) return false;
	Appearance.SkinToneIndex = SkinIndex;
	ApplyBodyMaterials();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::SetEyeColorIndex(const int32 EyeIndex, const bool bSave)
{
	if (!IsValidEyeColorIndex(EyeIndex)) return false;
	Appearance.EyeColorIndex = EyeIndex;
	ApplyBodyMaterials();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::SetFacialHairIndex(const int32 FacialHairIdx, const bool bSave)
{
	if (!IsValidFacialHairIndex(FacialHairIdx)) return false;
	Appearance.FacialHairIndex = FacialHairIdx;
	ApplyBodyMaterials();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::SetMakeupIndex(const int32 MakeupIdx, const bool bSave)
{
	if (!IsValidMakeupIndex(MakeupIdx)) return false;
	Appearance.MakeupIndex = MakeupIdx;
	ApplyBodyMaterials();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::SetPiercingIndex(const int32 PiercingIdx, const bool bSave)
{
	if (!IsValidPiercingIndex(PiercingIdx)) return false;
	Appearance.PiercingIndex = PiercingIdx;
	ApplyPiercingStyle();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::SetFacialMorphValue(const FName MorphBaseName, const float SignedValue)
{
	if (!CountyCharacterAppearance::IsKnownFacialMorphBase(MorphBaseName))
	{
		return false;
	}
	const float Clamped = FMath::Clamp(SignedValue, -1.0f, 1.0f);
	bool bUpdated = false;
	for (FCountyCharacterMorphValue& Morph : Appearance.FacialMorphValues)
	{
		if (Morph.TargetName == MorphBaseName)
		{
			Morph.Value = Clamped;
			bUpdated = true;
			break;
		}
	}
	if (!bUpdated)
	{
		FCountyCharacterMorphValue& Added = Appearance.FacialMorphValues.AddDefaulted_GetRef();
		Added.TargetName = MorphBaseName;
		Added.Value = Clamped;
	}
	ApplyBodyAndFaceMorphs();
	return true;
}

bool UCountyCharacterAppearanceComponent::SetBodyShapeValues(
	const float Height01,
	const float BodyFat01,
	const float Muscularity01,
	const float Proportions01,
	const float Chest01,
	const float AgeMature01,
	const bool bSave)
{
	Appearance.Height = FMath::Clamp(Height01, 0.0f, 1.0f);
	Appearance.BodyFat = FMath::Clamp(BodyFat01, 0.0f, 1.0f);
	Appearance.Muscularity = FMath::Clamp(Muscularity01, 0.0f, 1.0f);
	Appearance.BodyProportions = FMath::Clamp(Proportions01, 0.0f, 1.0f);
	Appearance.ChestSilhouette = FMath::Clamp(Chest01, 0.0f, 1.0f);
	Appearance.AgeMature = FMath::Clamp(AgeMature01, 0.0f, 1.0f);
	ApplyBodyAndFaceMorphs();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::ApplyDetailAppearance(
	const int32 SkinIdx,
	const int32 EyeIdx,
	const int32 FacialHairIdx,
	const int32 MakeupIdx,
	const int32 PiercingIdx,
	const bool bSave)
{
	if (!IsValidSkinToneIndex(SkinIdx) || !IsValidEyeColorIndex(EyeIdx) || !IsValidFacialHairIndex(FacialHairIdx)
		|| !IsValidMakeupIndex(MakeupIdx) || !IsValidPiercingIndex(PiercingIdx))
	{
		return false;
	}
	Appearance.SkinToneIndex = SkinIdx;
	Appearance.EyeColorIndex = EyeIdx;
	Appearance.FacialHairIndex = FacialHairIdx;
	Appearance.MakeupIndex = MakeupIdx;
	Appearance.PiercingIndex = PiercingIdx;
	ApplyBodyMaterials();
	ApplyPiercingStyle();
	return !bSave || SaveCurrentAppearance();
}

bool UCountyCharacterAppearanceComponent::LoadPlayerAppearance()
{
	FCountyCharacterAppearance LoadedAppearance = Appearance;
	if (UGameplayStatics::DoesSaveGameExist(AppearanceSaveSlot.ToString(), 0))
	{
		if (const UCountyCharacterAppearanceSaveGame* Save = Cast<UCountyCharacterAppearanceSaveGame>(
			UGameplayStatics::LoadGameFromSlot(AppearanceSaveSlot.ToString(), 0)))
		{
			LoadedAppearance = Save->Appearance;
		}
	}
	// Schema v1..v4 migrate cleanly through NormalizeAppearance (defaults fill new v5 fields safely).
	if (!NormalizeAppearance(LoadedAppearance))
	{
		return false;
	}
	return ApplyAppearance(LoadedAppearance);
}

void UCountyCharacterAppearanceComponent::SetCutsceneHeadVisible(const bool bVisible)
{
	bCutsceneForceHeadVisible = bVisible;
	if (bVisible)
	{
		SetFirstPersonCameraPresentation(false);
	}
}

FText UCountyCharacterAppearanceComponent::GetCharacterPresetDisplayName(const int32 PresetIndex)
{
	if (PresetIndex >= 0 && PresetIndex < UE_ARRAY_COUNT(CountyCharacterAppearance::CharacterPresets))
	{
		return FText::FromString(CountyCharacterAppearance::CharacterPresets[PresetIndex].Name);
	}
	return FText::FromString(TEXT("Custom"));
}

bool UCountyCharacterAppearanceComponent::ApplyCharacterPreset(const int32 PresetIndex, const bool bSave)
{
	if (PresetIndex < 0 || PresetIndex >= UE_ARRAY_COUNT(CountyCharacterAppearance::CharacterPresets))
	{
		return false;
	}
	const CountyCharacterAppearance::FCharacterPresetDef& Preset = CountyCharacterAppearance::CharacterPresets[PresetIndex];
	Appearance.SkinToneIndex = Preset.SkinTone;
	Appearance.EyeColorIndex = Preset.EyeColor;
	Appearance.FacialHairIndex = Preset.FacialHair;
	Appearance.MakeupIndex = Preset.Makeup;
	Appearance.PiercingIndex = Preset.Piercing;
	Appearance.Height = Preset.Height;
	Appearance.BodyFat = Preset.BodyFat;
	Appearance.Muscularity = Preset.Muscularity;
	Appearance.BodyProportions = Preset.BodyProportions;
	Appearance.ChestSilhouette = Preset.ChestSilhouette;
	Appearance.AgeMature = Preset.AgeMature;
	// Force fresh face sculpt morphs for the chosen preset.
	Appearance.FacialMorphValues.Reset();
	return ApplyCustomizationIndices(Preset.Body, Preset.Face, Preset.Hair, Preset.Shirt, Preset.Pants, Preset.Shoes, Preset.Hat, bSave,
		static_cast<int32>(ECountyCharacterOutfitPreset::Custom));
}
