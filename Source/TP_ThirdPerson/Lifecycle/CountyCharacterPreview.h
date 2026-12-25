// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TP_ThirdPersonCharacter.h"
#include "CountyCharacterPreview.generated.h"

class UAnimSequence;
class UCharacterCustomizationWidget;
class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class USkeletalMesh;

UCLASS(NotBlueprintable, Transient)
class ACountyPreviewBody final : public ATP_ThirdPersonCharacter
{
	GENERATED_BODY()
};

/** Temporary local studio for crisp full-body & zoomed face/wardrobe preview. */
UCLASS(NotBlueprintable)
class TP_THIRDPERSON_API ACountyCharacterPreview final : public AActor
{
	GENERATED_BODY()

public:
	ACountyCharacterPreview();
	static ACountyCharacterPreview* CreateFor(UCharacterCustomizationWidget* Widget);
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool Initialize(UCharacterCustomizationWidget& Widget);
	void HandlePreviewClosed();
	void HandleFocusChanged(int32 FocusMode);
	void HandlePresetSelected(int32 PresetIndex);
	void UpdateCameraTarget(float DeltaSeconds, bool bSnap);

	UFUNCTION()
	void UpdateAppearance(int32 Body, int32 Face, int32 Hair, int32 Shirt, int32 Pants, int32 Shoes, int32 Hat, int32 Outfit);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneCaptureComponent2D> Capture;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	UPROPERTY(Transient)
	TObjectPtr<ATP_ThirdPersonCharacter> PreviewBody;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> PoseSourceMesh;

	UPROPERTY()
	TObjectPtr<UAnimSequence> IdlePose;

	FTransform PoseSourceTransform;
	TWeakObjectPtr<UCharacterCustomizationWidget> OwnerWidget;
	int32 ActiveFocusMode = 0; // 0=Full, 1=Face, 2=UpperBody, 3=LowerBody
	FVector CurrentFocusPos = FVector::ZeroVector;
	float CurrentOrthoWidth = 165.0f;
	bool bWasDisplayed = false;
};
