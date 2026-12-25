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
class UMaterialInterface;
class UIKRetargeter;

UENUM(BlueprintType)
enum class ECountyCharacterBodyPreset : uint8
{
	Male UMETA(DisplayName="Male body"),
	Female UMETA(DisplayName="Female body")
};

/** Cosmetic clothing set. This never grants a gameplay role or permission. */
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

	static constexpr int32 CurrentVersion = 4;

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
	ECountyCharacterOutfitPreset OutfitPreset = ECountyCharacterOutfitPreset::Everyday;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance" , meta=(ClampMin="0.0", ClampMax="1.0"))
	float Height = 0.5f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float BodyFat = 0.45f;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="0.0", ClampMax="1.0"))
	float Muscularity = 0.45f;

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
 * Reusable appearance owner. It creates a retargeted presentation mesh and a compatible hair mesh,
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
	static constexpr int32 CharacterPresetCount = 10; // 5 male + 5 female named presets
	static constexpr int32 HairStyleCount = 21; // 20 styles (10 base + 10 textured variants) plus bald
	static constexpr int32 ShirtStyleCount = 15; // 5 base + 10 PBR-textured styles
	static constexpr int32 PantsStyleCount = 15; // 5 base + 10 PBR-textured styles
	static constexpr int32 ShoesStyleCount = 5;
	static constexpr int32 HatStyleCount = 6; // five CC0 hats plus no hat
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
	FName GetBodyPresetId() const;

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetFacePresetId() const { return Appearance.FacePresetId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetHairStyleId() const { return Appearance.HairStyleId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	FName GetHatStyleId() const { return Appearance.HatStyleId; }

	UFUNCTION(BlueprintPure, Category="Character|Appearance")
	USkeletalMeshComponent* GetPresentationMesh() const { return PresentationMesh; }

	/** Retargets the appearance body from the active seat animation source while occupied. */
	bool BeginVehiclePosePresentation(USkeletalMeshComponent* VehiclePoseSource);
	/** Supplies component-space hand and foot targets to the rendered-body retarget animation instance. */
	void SetVehicleSeatPoseTargets(const FCountyVehicleSeatPoseTargets& Targets);
	/** Shows the animated arms to the owning player and hides their head/hair in first person. */
	void SetFirstPersonCameraPresentation(bool bFirstPerson);
	/** Forces head/hair visible during third-person cutscenes (funeral, lawyer, taxi, mayor intro). */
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

private:
	bool EnsurePresentationMeshes();
	bool ApplyAppearance(const FCountyCharacterAppearance& NewAppearance);
	void ApplyBodyAndFaceMorphs();
	void ApplyMorphsToMesh(USkeletalMeshComponent* Mesh, bool bIncludeBodyShape) const;
	void ApplySelectedClothing();
	void ApplyHairStyle();
	void ApplyBodyMaterials();
	void RestoreSourceMeshState();
	static FCountyCharacterAppearance MakePreset(int32 BodyIndex, int32 FaceIndex, int32 HairIndex);
	static bool NormalizeAppearance(FCountyCharacterAppearance& InOutAppearance);
	static USkeletalMesh* LoadBodyMesh();
	static USkeletalMesh* LoadHairMesh(int32 StyleIndex);

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, SaveGame, Category="Character|Appearance", meta=(AllowPrivateAccess="true"))
	FCountyCharacterAppearance Appearance;

	int32 ActiveSkinToneIndex = 1;
	int32 ActiveEyeColorIndex = 0;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> PresentationMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> HairMesh;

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

};

