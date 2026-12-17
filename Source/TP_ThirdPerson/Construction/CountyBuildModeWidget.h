// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyBuildModeWidget.generated.h"

class UCountyUiClickAction;
class UTextBlock;
class UVerticalBox;

/** Rust-inspired Construction HUD overlay ([B]) showing Ghost validity, Framing/Finish tools & Machines. */
UCLASS()
class TP_THIRDPERSON_API UCountyBuildModeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void RefreshState();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildWidgetTree();
	void RebuildButtons();

	UPROPERTY(Transient) TObjectPtr<UTextBlock> GhostBannerText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> StockpileText;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ControlsHintText;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> PaletteBox;
	UPROPERTY(Transient) TArray<TObjectPtr<UCountyUiClickAction>> ActionRefs;

	float Accum = 0.0f;
};
