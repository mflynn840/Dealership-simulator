// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyMinimapWidget.h"
#include "Quests/CountyQuestSubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void UCountyMinimapWidget::EnsureRootWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		// The HUD canvas controls the radar and expanded map sizes.
		UBorder* TransparentBg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MinimapPaintBacking"));
		TransparentBg->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		TransparentBg->SetVisibility(ESlateVisibility::HitTestInvisible);
		WidgetTree->RootWidget = TransparentBg;
	}
}

void UCountyMinimapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	EnsureRootWidget();
}

TSharedRef<SWidget> UCountyMinimapWidget::RebuildWidget()
{
	EnsureRootWidget();
	return Super::RebuildWidget();
}

void UCountyMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureRootWidget();
	CacheBuildingFootprintsIfNeeded();
}

void UCountyMinimapWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!bBuildingsCached)
	{
		CacheBuildingFootprintsIfNeeded();
	}
}

void UCountyMinimapWidget::CacheBuildingFootprintsIfNeeded()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	CachedBuildings.Reset();
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* A = *It;
		if (!IsValid(A))
		{
			continue;
		}
		if (A->GetClass()->GetName().Contains(TEXT("Bp_Building")))
		{
			FVector Orig, Ext;
			A->GetActorBounds(false, Orig, Ext);
			FBuildingRect R;
			R.Center = FVector2D(Orig.X, Orig.Y);
			R.HalfExtent = FVector2D(FMath::Clamp(Ext.X, 250.0f, 1800.0f), FMath::Clamp(Ext.Y, 250.0f, 1800.0f));
			R.bCivic = A->GetName().Contains(TEXT("Building05")) || A->GetName().Contains(TEXT("Building07"));
			CachedBuildings.Add(R);
		}
	}
	bBuildingsCached = CachedBuildings.Num() > 0;
}

int32 UCountyMinimapWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	const bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	if (Size.X < 10.0f || Size.Y < 10.0f)
	{
		return BaseLayer;
	}

	OutDrawElements.PushClip(FSlateClippingZone(AllottedGeometry));

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Bold", bFullCountyMap ? 10 : 8);

	// 1. Background & Frame
	FSlateDrawElement::MakeBox(
		OutDrawElements, BaseLayer,
		AllottedGeometry.ToPaintGeometry(),
		WhiteBrush, ESlateDrawEffect::None, FLinearColor(0.05f, 0.08f, 0.11f, 0.88f));

	UWorld* World = GetWorld();
	APlayerController* PC = GetOwningPlayer();
	if (!PC && World) PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const FVector PlayerPos = Pawn ? Pawn->GetActorLocation() : FVector(-23750.0f, 1650.0f, 585.0f);
	const float PlayerYaw = Pawn ? Pawn->GetActorRotation().Yaw : 180.0f;

	// World-to-widget projection (North = -Y? Note in county layout, +Y=North Midtown(14000), -Y=South Industrial(-12000), -X=West TownHall(-26400), +X=East Range(20000)!)
	// Put +X East to the right, +Y North upward on screen -> MapX = +X, MapY = -Y!
	const FVector2D WorldCenter = bFullCountyMap ? FVector2D(-8000.0f, 1000.0f) : FVector2D(PlayerPos.X, PlayerPos.Y);
	const float HalfSpanCm = bFullCountyMap ? 32000.0f : 14500.0f;

	auto WorldToLocal = [&](const float WX, const float WY) -> FVector2D
	{
		const float NX = (WX - WorldCenter.X) / (HalfSpanCm * 2.0f) + 0.5f;
		const float NY = (WorldCenter.Y - WY) / (HalfSpanCm * 2.0f) + 0.5f;
		return FVector2D(NX * Size.X, NY * Size.Y);
	};
	auto WorldSizeToLocal = [&](const float W, const float H) -> FVector2D
	{
		return FVector2D((W / (HalfSpanCm * 2.0f)) * Size.X, (H / (HalfSpanCm * 2.0f)) * Size.Y);
	};

	auto DrawWorldBox = [&](const float CX, const float CY, const float SX, const float SY, const FLinearColor& Col, const int32 Layer)
	{
		const FVector2D TopLeft = WorldToLocal(CX - SX * 0.5f, CY + SY * 0.5f);
		const FVector2D BoxSz = WorldSizeToLocal(SX, SY);
		if (TopLeft.X + BoxSz.X < 0.0f || TopLeft.Y + BoxSz.Y < 0.0f || TopLeft.X > Size.X || TopLeft.Y > Size.Y)
		{
			return;
		}
		FSlateDrawElement::MakeBox(
			OutDrawElements, Layer,
			AllottedGeometry.ToPaintGeometry(FVector2D(FMath::Max(2.0f, BoxSz.X), FMath::Max(2.0f, BoxSz.Y)), FSlateLayoutTransform(TopLeft)),
			WhiteBrush, ESlateDrawEffect::None, Col);
	};

	// 2. County Road Network
	const FLinearColor RoadCol(0.24f, 0.27f, 0.31f, 1.0f);
	DrawWorldBox(-6200.0f, 9200.0f, 7600.0f, 1400.0f, RoadCol, BaseLayer + 1);   // Route 98
	DrawWorldBox(-8000.0f, 14000.0f, 52000.0f, 1400.0f, RoadCol, BaseLayer + 1); // North Midtown
	DrawWorldBox(-5000.0f, 0.0f, 58000.0f, 1400.0f, RoadCol, BaseLayer + 1);     // Main St
	DrawWorldBox(-5000.0f, -12000.0f, 58000.0f, 1400.0f, RoadCol, BaseLayer + 1);// South Industrial
	DrawWorldBox(-34000.0f, 1000.0f, 1400.0f, 46000.0f, RoadCol, BaseLayer + 1); // West Ridge
	DrawWorldBox(-22000.0f, 1000.0f, 1400.0f, 46000.0f, RoadCol, BaseLayer + 1); // Civic Plaza St
	DrawWorldBox(-10000.0f, 1000.0f, 1400.0f, 46000.0f, RoadCol, BaseLayer + 1); // Enterprise Blvd
	DrawWorldBox(10000.0f, -11000.0f, 1400.0f, 26000.0f, RoadCol, BaseLayer + 1);// East Industrial
	DrawWorldBox(-23450.0f, 1950.0f, 1850.0f, 2100.0f, FLinearColor(0.30f, 0.34f, 0.38f, 1.0f), BaseLayer + 1); // TH Parking Lot

	// 3. Buildings
	for (const FBuildingRect& B : CachedBuildings)
	{
		DrawWorldBox(B.Center.X, B.Center.Y, B.HalfExtent.X * 2.0f, B.HalfExtent.Y * 2.0f,
			B.bCivic ? FLinearColor(0.55f, 0.48f, 0.35f, 1.0f) : FLinearColor(0.42f, 0.45f, 0.48f, 1.0f), BaseLayer + 2);
	}

	// 4. Buyable ($10k) & Owned Plots + Delivery Bays
	const UCountyConstructionSubsystem* ConSys = World ? World->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (ConSys)
	{
		int32 PlotNum = 1;
		for (const FCountyPlotState& P : ConSys->GetPlots())
		{
			const FLinearColor PlotCol = P.bOwned
				? FLinearColor(0.15f, 0.85f, 0.38f, 0.72f)
				: FLinearColor(0.95f, 0.60f, 0.12f, 0.65f);
			DrawWorldBox(P.CenterWorld.X, P.CenterWorld.Y, P.SizeCm.X, P.SizeCm.Y, PlotCol, BaseLayer + 3);
			// Delivery Bay dot
			DrawWorldBox(P.DeliveryZoneWorld.X, P.DeliveryZoneWorld.Y, 650.0f, 650.0f,
				P.bDeliveryBayUpgraded ? FLinearColor(0.15f, 0.90f, 1.0f, 1.0f) : FLinearColor(0.98f, 0.82f, 0.25f, 0.95f), BaseLayer + 4);

			if (bFullCountyMap)
			{
				const FVector2D LabelPos = WorldToLocal(P.CenterWorld.X, P.CenterWorld.Y) - FVector2D(18.0f, 6.0f);
				FSlateDrawElement::MakeText(
					OutDrawElements, BaseLayer + 5,
					AllottedGeometry.ToPaintGeometry(FVector2D(80.0f, 18.0f), FSlateLayoutTransform(LabelPos)),
					FString::Printf(TEXT("L%d %s"), PlotNum, P.bOwned ? TEXT("OWNED") : TEXT("$10k")),
					SmallFont, ESlateDrawEffect::None, FLinearColor::White);
			}
			++PlotNum;
		}

		// Live BuildMart Delivery Trucks
		for (const FVector& TLoc : ConSys->GetActiveDeliveryTruckLocations())
		{
			DrawWorldBox(TLoc.X, TLoc.Y, 850.0f, 850.0f, FLinearColor(1.0f, 0.50f, 0.05f, 1.0f), BaseLayer + 6);
		}

		// Town Hall Gun Table Marker
		const FVector GunLoc = ConSys->GetTownHallArmoryLocation();
		const FVector2D GunPos = WorldToLocal(GunLoc.X, GunLoc.Y);
		FSlateDrawElement::MakeBox(
			OutDrawElements, BaseLayer + 5,
			AllottedGeometry.ToPaintGeometry(FVector2D(8.0f, 8.0f), FSlateLayoutTransform(GunPos - FVector2D(4.0f, 4.0f))),
			WhiteBrush, ESlateDrawEffect::None, FLinearColor(0.20f, 0.85f, 1.0f, 1.0f));
	}

	// 5. Town Hall Star & East Campus Range
	const FVector THLoc = UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation();
	const FVector2D THPos = WorldToLocal(THLoc.X, THLoc.Y);
	FSlateDrawElement::MakeBox(
		OutDrawElements, BaseLayer + 6,
		AllottedGeometry.ToPaintGeometry(FVector2D(10.0f, 10.0f), FSlateLayoutTransform(THPos - FVector2D(5.0f, 5.0f))),
		WhiteBrush, ESlateDrawEffect::None, FLinearColor(1.0f, 0.84f, 0.20f, 1.0f));
	FSlateDrawElement::MakeText(
		OutDrawElements, BaseLayer + 7,
		AllottedGeometry.ToPaintGeometry(FVector2D(60.0f, 16.0f), FSlateLayoutTransform(THPos + FVector2D(7.0f, -6.0f))),
		TEXT("TOWN HALL"), SmallFont, ESlateDrawEffect::None, FLinearColor(1.0f, 0.86f, 0.25f, 1.0f));

	// 6. Sheriff Cruisers
	if (const UCountyPoliceDispatchSubsystem* Police = World ? World->GetSubsystem<UCountyPoliceDispatchSubsystem>() : nullptr)
	{
		for (const FVector& CLoc : Police->GetActiveCruiserLocations())
		{
			DrawWorldBox(CLoc.X, CLoc.Y, 800.0f, 800.0f, FLinearColor(1.0f, 0.22f, 0.22f, 1.0f), BaseLayer + 6);
		}
	}

	// 7. Player Marker + Heading Line
	const FVector2D PPos = WorldToLocal(PlayerPos.X, PlayerPos.Y);
	const float Rad = FMath::DegreesToRadians(PlayerYaw);
	const FVector2D FwdDir(FMath::Cos(Rad), -FMath::Sin(Rad));
	TArray<FVector2D> ArrowPts = { PPos, PPos + FwdDir * (bFullCountyMap ? 16.0f : 13.0f) };
	FSlateDrawElement::MakeLines(
		OutDrawElements, BaseLayer + 8, AllottedGeometry.ToPaintGeometry(),
		ArrowPts, ESlateDrawEffect::None, FLinearColor(0.25f, 1.0f, 0.95f, 1.0f), true, 2.5f);
	FSlateDrawElement::MakeBox(
		OutDrawElements, BaseLayer + 9,
		AllottedGeometry.ToPaintGeometry(FVector2D(8.0f, 8.0f), FSlateLayoutTransform(PPos - FVector2D(4.0f, 4.0f))),
		WhiteBrush, ESlateDrawEffect::None, FLinearColor::White);

	// Legend Header
	FSlateDrawElement::MakeText(
		OutDrawElements, BaseLayer + 10,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size.X, 18.0f), FSlateLayoutTransform(FVector2D(6.0f, 4.0f))),
		bFullCountyMap ? TEXT("ENTERPRISE COUNTY MAP [M] · Gold:Town Hall  Cyan:Guns  Orange:For Sale($10k)  Green:Owned  Trucks:Live")
		               : TEXT("COUNTY RADAR [M]"),
		SmallFont, ESlateDrawEffect::None, FLinearColor(0.85f, 0.93f, 1.0f, 0.92f));

	if (const UCountyQuestSubsystem* Quests = World ? World->GetSubsystem<UCountyQuestSubsystem>() : nullptr)
	{
		const FSlateFontInfo MarkerFont = FCoreStyle::GetDefaultFontStyle("Bold", 13);
		TSet<FIntPoint> UsedLocations;
		for (const FCountyQuestMarker& Marker : Quests->GetMarkers())
		{
			FVector2D Pos = WorldToLocal(Marker.Location.X, Marker.Location.Y);
			if (Pos.X < 9 || Pos.X > Size.X - 9 || Pos.Y < 22 || Pos.Y > Size.Y - 12)
			{
				if (Marker.bDiscovery)
				{
					continue;
				}
				Pos.X = FMath::Clamp(Pos.X, 9.0, Size.X - 9.0);
				Pos.Y = FMath::Clamp(Pos.Y, 22.0, Size.Y - 12.0);
			}
			const FIntPoint Cell(FMath::RoundToInt(Pos.X / 9), FMath::RoundToInt(Pos.Y / 12));
			if (UsedLocations.Contains(Cell))
			{
				continue;
			}
			UsedLocations.Add(Cell);
			FSlateDrawElement::MakeText(OutDrawElements, BaseLayer + 11,
				AllottedGeometry.ToPaintGeometry(FVector2D(14, 18), FSlateLayoutTransform(Pos - FVector2D(4, 9))),
				Marker.Label, MarkerFont, ESlateDrawEffect::None,
				Marker.bDiscovery ? FLinearColor(0.40f, 0.93f, 1.0f) : FLinearColor(1.0f, 0.80f, 0.22f));
		}
	}

	OutDrawElements.PopClip();
	return BaseLayer + 12;
}
