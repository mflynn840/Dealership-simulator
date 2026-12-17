// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CountyMinimapWidget.generated.h"

/**
 * Live radar minimap (and toggleable [M] whole-county map) displaying roads,
 * buildings, Town Hall, Gun Table, buyable/owned plots, delivery bays, trucks,
 * sheriff units, and live player heading.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetFullMapMode(const bool bInFullMap) { bFullCountyMap = bInFullMap; }
	bool IsFullMapMode() const { return bFullCountyMap; }

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

private:
	void EnsureRootWidget();
	void CacheBuildingFootprintsIfNeeded();

	struct FBuildingRect
	{
		FVector2D Center;
		FVector2D HalfExtent;
		bool bCivic = false;
	};

	TArray<FBuildingRect> CachedBuildings;
	bool bBuildingsCached = false;
	bool bFullCountyMap = false;
};
