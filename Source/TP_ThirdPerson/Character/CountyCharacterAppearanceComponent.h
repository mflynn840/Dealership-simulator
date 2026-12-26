// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "CountyCharacterAppearanceComponent.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UIKRetargeter;

UENUM(BlueprintType)
enum class ECountyCharacterBodyPreset : uint8
{
	Male UMETA(DisplayName="Male body"),
	Female UMETA(DisplayName="Female body")
};

/** Cosmetic clothing set. Kept for backward compatibility with existing callers and saves. */
UENUM(BlueprintType)
enum class ECountyCharacterOutfitPreset : uint8
{
	Everyday UMETA(DisplayName="Everyday"),
	PoliceOfficer UMETA(DisplayName="Police officer"),
	Paramedic UMETA(DisplayName="Paramedic"),
	Judge UMETA(DisplayName="Judge"),
	Criminal UMETA(DisplayName="Criminal"),
	Custom UMETA(DisplayName="Custom")
};

/** Named value stored with a cosmetic profile and applied to a real mesh morph target. */
USTRUCT(BlueprintType)
struct FCountyCharacterMorphValue
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName TargetName = NAME_None;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	float Value = 0.0f;
};

/** Versioned cosmetic profile. Gameplay and identity state are deliberately stored elsewhere. */
USTRUCT(BlueprintType)
struct FCountyCharacterAppearance
{
	GENERATED_BODY()

	static constexpr int32 CurrentVersion = 5;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	int32 Version = CurrentVersion;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	ECountyCharacterBodyPreset BodyPreset = ECountyCharacterBodyPreset::Female;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName FacePresetId = TEXT("county.face.classic");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName HairStyleId = TEXT("county.hair.short02");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName ShirtStyleId = TEXT("county.shirt.tshirt");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName PantsStyleId = TEXT("county.pants.jeans");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName ShoesStyleId = TEXT("county.shoes.shoes");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	FName HatStyleId = TEXT("county.hat.none");

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	ECountyCharacterOutfitPreset OutfitPreset = ECountyCharacterOutfitPreset::Custom;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Height = 0.5f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BodyFat = 0.45f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Muscularity = 0.45f;

	// --- v5 AAA Character Creator fields (zero/default-safe for v1..v4 saves) ---
	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0", ClampMax="5"))
	int32 SkinToneIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0", ClampMax="6"))
	int32 EyeColorIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0", ClampMax="4"))
	int32 FacialHairIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0", ClampMax="6"))
	int32 MakeupIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0", ClampMax="8"))
	int32 PiercingIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BodyProportions = 0.5f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float ChestSilhouette = 0.5f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float AgeMature = 0.0f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance")
	TArray<FCountyCharacterMorphValue> FacialMorphValues;
};

/** Local profile save for cosmetic appearance only. */
UCLASS()
class TP_THIRDPERSON_API UCountyCharacterAppearanceSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	FCountyCharacterAppearance Appearance;
};

/**
 * Reusable appearance owner. It creates a retargeted presentation mesh, compatible hair mesh,
 * fitted clothing meshes, and optional 3D piercing mesh attached to the head socket,
 * while the Character's original mesh remains the animation source and keeps gameplay integrations stable.
 */
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class TP_THIRDPERSON_API UCountyCharacterAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCountyCharacterAppearanceComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static constexpr int32 BodyPresetCount = 2;
	static constexpr int32 FacePresetCount = 10;
	static constexpr int32 CharacterPresetCount = 6; // 6 AAA reference-sheet presets (Marcus, Liam, Kenji, Maya, Hannah, Lin)
	static constexpr int32 HairStyleCount = 21; // 20 styles (10 base + 10 textured variants) plus bald
	static constexpr int32 ShirtStyleCount = 21; // 5 base + 10 PBR-textured + 6 tailored AAA preset tops (closed-front SK_CountyHumanShirt)
	static constexpr int32 PantsStyleCount = 21; // 5 base + 10 PBR-textured + 6 tailored AAA preset pants (high-poly SK_CountyHumanWoolPants)
	static constexpr int32 ShoesStyleCount = 5;
	static constexpr int32 HatStyleCount = 6; // five CC0 hats plus no hat
	static constexpr int32 SkinToneCount = 6;
	static constexpr int32 EyeColorCount = 7;
	static constexpr int32 FacialHairStyleCount = 5; // None, Stubble, Trimmed, Full, Goatee
	static constexpr int32 MakeupStyleCount = 7; // None, Natural, SoftRose, WingedLiner, SmokeyEye, BoldRed, Glamour
	static constexpr int32 PiercingStyleCount = 9; // None + 8 real 3D metallic meshes
	static const FName AppearanceSaveSlot;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetBodyPresetIndex() const;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetFacePresetIndex() const;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetHairStyleIndex() const;
	int32 GetShirtStyleIndex() const;
	int32 GetPantsStyleIndex() const;
	int32 GetShoesStyleIndex() const;
	int32 GetHatStyleIndex() const;
	int32 GetOccupationOutfitIndex() const { return static_cast<int32>(Appearance.OutfitPreset); }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetSkinToneIndex() const { return Appearance.SkinToneIndex; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetEyeColorIndex() const { return Appearance.EyeColorIndex; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetFacialHairIndex() const { return Appearance.FacialHairIndex; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetMakeupIndex() const { return Appearance.MakeupIndex; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	int32 GetPiercingIndex() const { return Appearance.PiercingIndex; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetBodyHeight() const { return Appearance.Height; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetBodyFat() const { return Appearance.BodyFat; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetBodyMuscularity() const { return Appearance.Muscularity; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetBodyProportions() const { return Appearance.BodyProportions; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetChestSilhouette() const { return Appearance.ChestSilhouette; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	float GetAgeMature() const { return Appearance.AgeMature; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetBodyPresetId() const;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetFacePresetId() const { return Appearance.FacePresetId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetHairStyleId() const { return Appearance.HairStyleId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetHatStyleId() const { return Appearance.HatStyleId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	USkeletalMeshComponent* GetPresentationMesh() const { return PresentationMesh; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	UStaticMeshComponent* GetPiercingMesh() const { return PiercingMesh; }

	/** Retargets the appearance body from the active seat animation source while occupied. */
	bool BeginVehiclePosePresentation(USkeletalMeshComponent* VehiclePoseSource);
	/** Supplies component-space hand and foot targets to the rendered-body retarget animation instance. */
	void SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets);
	/** Shows the animated arms to the owning player and hides their head/hair/piercings in first person. */
	void SetFirstPersonCameraPresentation(bool bFirstPerson);
	/** Forces head/hair/piercings visible during third-person cutscenes (funeral, lawyer, taxi, mayor intro). */
	void SetCutsceneHeadVisible(bool bVisible);
	bool ApplyCharacterPreset(int32 PresetIndex, bool bSave = false);
	static FText GetCharacterPresetDisplayName(int32 PresetIndex);

	/** Restores the normal on-foot retarget source when the character leaves a vehicle. */
	void EndVehiclePosePresentation();

	bool IsVehiclePosePresentationActive() const { return bVehiclePosePresentationActive; }
	USkeletalMeshComponent* GetVehiclePoseSource() const { return VehiclePoseSource; }
	FCountyCharacterVehicleFitMetrics GetVehicleFitMetrics() const;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	USkeletalMeshComponent* GetHairMesh() const { return HairMesh; }

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool ApplyPresetIndices(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, bool bSave = true);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool ApplyCustomizationIndices(int32 BodyIndex, int32 FaceIndex, int32 HairIndex, int32 ShirtIndex, int32 PantsIndex, int32 ShoesIndex, int32 HatIndex, bool bSave = true, int32 OutfitIndex = 5);

	// --- v5 AAA Face / Detail / Body APIs ---
	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetSkinToneIndex(int32 SkinIndex, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetEyeColorIndex(int32 EyeIndex, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetFacialHairIndex(int32 FacialHairIdx, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetMakeupIndex(int32 MakeupIdx, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetPiercingIndex(int32 PiercingIdx, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetFacialMorphValue(FName MorphBaseName, float SignedValue);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool SetBodyShapeValues(float Height01, float BodyFat01, float Muscularity01, float Proportions01, float Chest01, float AgeMature01, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool ApplyDetailAppearance(int32 SkinIdx, int32 EyeIdx, int32 FacialHairIdx, int32 MakeupIdx, int32 PiercingIdx, bool bSave = false);

	UFUNCTION(BlueprintCallable, Category="Character|Appearance")
	bool LoadPlayerAppearance();

	const FCountyCharacterAppearance& GetSavedAppearance() const { return Appearance; }
	bool RestoreSavedAppearance(const FCountyCharacterAppearance& SavedAppearance) { return ApplyAppearance(SavedAppearance); }

	static bool IsValidBodyPresetIndex(int32 PresetIndex);
	static bool IsValidFacePresetIndex(int32 PresetIndex);
	static bool IsValidHairStyleIndex(int32 StyleIndex);
	static bool IsValidShirtStyleIndex(int32 StyleIndex);
	static bool IsValidPantsStyleIndex(int32 StyleIndex);
	static bool IsValidShoesStyleIndex(int32 StyleIndex);
	static bool IsValidHatStyleIndex(int32 StyleIndex);
	static bool IsValidSkinToneIndex(int32 Index);
	static bool IsValidEyeColorIndex(int32 Index);
	static bool IsValidFacialHairIndex(int32 Index);
	static bool IsValidMakeupIndex(int32 Index);
	static bool IsValidPiercingIndex(int32 Index);
	static FName GetBodyPresetIdForIndex(int32 PresetIndex);
	static FName GetFacePresetIdForIndex(int32 PresetIndex);
	static FName GetHairStyleIdForIndex(int32 StyleIndex);
	static FName GetShirtStyleIdForIndex(int32 StyleIndex);
	static FName GetPantsStyleIdForIndex(int32 StyleIndex);
	static FName GetShoesStyleIdForIndex(int32 StyleIndex);
	static FName GetHatStyleIdForIndex(int32 StyleIndex);
	static FText GetBodyPresetDisplayName(int32 PresetIndex);
	static FText GetFacePresetDisplayName(int32 PresetIndex);
	static FText GetHairStyleDisplayName(int32 StyleIndex);
	static FText GetShirtStyleDisplayName(int32 StyleIndex);
	static FText GetPantsStyleDisplayName(int32 StyleIndex);
	static FText GetShoesStyleDisplayName(int32 StyleIndex);
	static FText GetHatStyleDisplayName(int32 StyleIndex);
	static FText GetSkinToneDisplayName(int32 Index);
	static FText GetEyeColorDisplayName(int32 Index);
	static FText GetFacialHairDisplayName(int32 Index);
	static FText GetMakeupDisplayName(int32 Index);
	static FText GetPiercingDisplayName(int32 Index);

private:
	bool EnsurePresentationMeshes();
	bool ApplyAppearance(const FCountyCharacterAppearance& NewAppearance);
	void ApplyBodyAndFaceMorphs();
	void ApplyMorphsToMesh(USkeletalMeshComponent* Mesh, bool bIncludeBodyShape) const;
	void ApplySelectedClothing();
	void ApplyHairStyle();
	void ApplyBodyMaterials();
	void ApplyPiercingStyle();
	void RestoreSourceMeshState();
	bool SaveCurrentAppearance() const;
	static FCountyCharacterAppearance MakePreset(int32 BodyIndex, int32 FaceIndex, int32 HairIndex);
	static bool NormalizeAppearance(FCountyCharacterAppearance& InOutAppearance);
	static USkeletalMesh* LoadBodyMesh();
	static USkeletalMesh* LoadHairMesh(int32 StyleIndex);

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, SaveGame, Category="Character|Appearance", meta=(AllowPrivateAccess="true"))
	FCountyCharacterAppearance Appearance;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> PresentationMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> HairMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PiercingMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> ClothingMeshes;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> SourceMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> VehiclePoseSource;

	UPROPERTY(Transient)
	TObjectPtr<UIKRetargeter> Retargeter;

	/** Hard references keep the imported face materials in cooked builds and fix material slots on the runtime presentation mesh. */
	UPROPERTY(VisibleDefaultsOnly, Category="Character|Appearance")
	TArray<TObjectPtr<UMaterialInterface>> BodyMaterials;

	UPROPERTY(Transient)
	bool bSourceWasVisible = true;

	UPROPERTY(Transient)
	bool bSourceWasHiddenInGame = false;

	UPROPERTY(Transient)
	bool bVehiclePosePresentationActive = false;

	bool bCutsceneForceHeadVisible = false;
	bool bLastFirstPersonHideHead = false;
};
