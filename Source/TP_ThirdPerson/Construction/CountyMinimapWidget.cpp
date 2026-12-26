// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyMinimapWidget.h"
#include "Quests/CountyQuestSubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "CollisionQueryParams.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyPoliceController.h"
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"

namespace
{
	struct FPoliceMapUnit
	{
		FVector WorldLocation = FVector::ZeroVector;
		float YawDeg = 0.0f;
		bool bCruiser = false;
		bool bAlerted = false;
	};
}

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
	const FSlateRenderTransform& MapRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	const FSlateResourceHandle& WhiteResource = WhiteBrush->GetRenderingResource();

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
	const double RealTimeSec = World ? World->GetRealTimeSeconds() : 0.0;

	// World-to-widget projection (+X East right, +Y North up -> MapX = +X, MapY = -Y)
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

	auto DrawCircleDot = [&](const FVector2D& CenterPx, const float RadiusPx, const FLinearColor& Color, const int32 Layer)
	{
		if (RadiusPx <= 0.5f)
		{
			return;
		}
		constexpr int32 Segments = 14;
		TArray<FSlateVertex> Verts;
		TArray<SlateIndex> Indices;
		Verts.Reserve(Segments + 1);
		Indices.Reserve(Segments * 3);

		const FColor VertexCol = Color.ToFColor(true);
		const FVector2f Center2f(CenterPx);
		const FVector2f UV(0.5f, 0.5f);
		Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(MapRenderTransform, Center2f, UV, VertexCol));
		for (int32 i = 0; i < Segments; ++i)
		{
			const float Angle = (static_cast<float>(i) / static_cast<float>(Segments)) * UE_TWO_PI;
			const FVector2f RimPt(
				Center2f.X + FMath::Cos(Angle) * RadiusPx,
				Center2f.Y + FMath::Sin(Angle) * RadiusPx);
			Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(MapRenderTransform, RimPt, UV, VertexCol));
		}
		for (int32 i = 0; i < Segments; ++i)
		{
			const SlateIndex NextIdx = static_cast<SlateIndex>(((i + 1) % Segments) + 1);
			Indices.Add(0);
			Indices.Add(static_cast<SlateIndex>(i + 1));
			Indices.Add(NextIdx);
		}
		FSlateDrawElement::MakeCustomVerts(
			OutDrawElements, static_cast<uint32>(Layer), WhiteResource,
			Verts, Indices, nullptr, 0, 0, ESlateDrawEffect::None);
	};

	auto DrawVisionCone = [&](
		const FVector& OriginWorld,
		const float YawDeg,
		const float RangeCm,
		const float HalfAngleDeg,
		const FLinearColor& InnerCol,
		const FLinearColor& EdgeCol,
		const int32 Layer)
	{
		const FVector2D OriginPx = WorldToLocal(OriginWorld.X, OriginWorld.Y);
		const FVector2D RangePxVec = WorldSizeToLocal(RangeCm, RangeCm);
		const float MaxPxRadius = FMath::Max(RangePxVec.X, RangePxVec.Y);
		if (OriginPx.X + MaxPxRadius < -8.0f || OriginPx.Y + MaxPxRadius < -8.0f ||
			OriginPx.X - MaxPxRadius > Size.X + 8.0f || OriginPx.Y - MaxPxRadius > Size.Y + 8.0f)
		{
			return;
		}

		constexpr int32 ArcSegments = 16;
		TArray<FSlateVertex> Verts;
		TArray<SlateIndex> Indices;
		TArray<FVector2D> OutlinePts;
		Verts.Reserve(ArcSegments + 2);
		Indices.Reserve(ArcSegments * 3);
		OutlinePts.Reserve(ArcSegments + 3);

		const FColor InnerFColor = InnerCol.ToFColor(true);
		const FLinearColor OuterFade(InnerCol.R, InnerCol.G, InnerCol.B, InnerCol.A * 0.25f);
		const FColor OuterFColor = OuterFade.ToFColor(true);
		const FVector2f UV(0.5f, 0.5f);

		Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(MapRenderTransform, FVector2f(OriginPx), UV, InnerFColor));
		OutlinePts.Add(OriginPx);

		for (int32 i = 0; i <= ArcSegments; ++i)
		{
			const float Alpha = static_cast<float>(i) / static_cast<float>(ArcSegments);
			const float WorldAngleDeg = YawDeg + FMath::Lerp(-HalfAngleDeg, HalfAngleDeg, Alpha);
			const float Rad = FMath::DegreesToRadians(WorldAngleDeg);
			const FVector2D TipPx = WorldToLocal(
				OriginWorld.X + FMath::Cos(Rad) * RangeCm,
				OriginWorld.Y + FMath::Sin(Rad) * RangeCm);
			Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(MapRenderTransform, FVector2f(TipPx), UV, OuterFColor));
			OutlinePts.Add(TipPx);
		}
		OutlinePts.Add(OriginPx);

		for (int32 i = 0; i < ArcSegments; ++i)
		{
			Indices.Add(0);
			Indices.Add(static_cast<SlateIndex>(i + 1));
			Indices.Add(static_cast<SlateIndex>(i + 2));
		}

		FSlateDrawElement::MakeCustomVerts(
			OutDrawElements, static_cast<uint32>(Layer), WhiteResource,
			Verts, Indices, nullptr, 0, 0, ESlateDrawEffect::None);
		FSlateDrawElement::MakeLines(
			OutDrawElements, Layer + 1, AllottedGeometry.ToPaintGeometry(),
			OutlinePts, ESlateDrawEffect::None, EdgeCol, true, bFullCountyMap ? 1.25f : 1.0f);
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

	// 6. Active Police Officers & Sheriff Cruisers (flashing Blue/Red dots + directional vision cones)
	if (World)
	{
		const UCountyPoliceDispatchSubsystem* Police = World->GetSubsystem<UCountyPoliceDispatchSubsystem>();
		const ECountyTrafficStopState StopState = Police ? Police->GetTrafficStopState() : ECountyTrafficStopState::None;
		const bool bGlobalPursuit = Police && (
			Police->GetWantedLevel() > 0 ||
			StopState == ECountyTrafficStopState::HostileShootout ||
			StopState == ECountyTrafficStopState::Evading);
		const bool bTrafficStopActive = StopState == ECountyTrafficStopState::PullOverOrdered ||
			StopState == ECountyTrafficStopState::OfficerApproaching;

		auto HasPlayerLOSInCone = [&](const FVector& UnitLoc, const float UnitYawDeg, const float RangeCm, const float HalfAngleDeg, const AActor* IgnoreActor) -> bool
		{
			if (!IsValid(Pawn))
			{
				return false;
			}
			const FVector ToPlayer2D(PlayerPos.X - UnitLoc.X, PlayerPos.Y - UnitLoc.Y, 0.0f);
			const float DistSq = ToPlayer2D.SizeSquared2D();
			if (DistSq > RangeCm * RangeCm || DistSq < 1.0f)
			{
				return false;
			}
			const float Rad = FMath::DegreesToRadians(UnitYawDeg);
			const FVector Fwd2D(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);
			const float CosHalf = FMath::Cos(FMath::DegreesToRadians(HalfAngleDeg));
			if (FVector::DotProduct(Fwd2D, ToPlayer2D.GetSafeNormal2D()) < CosHalf)
			{
				return false;
			}
			FCollisionQueryParams LOSParams(SCENE_QUERY_STAT(CountyMinimapPoliceLOS), true);
			if (IsValid(IgnoreActor))
			{
				LOSParams.AddIgnoredActor(IgnoreActor);
			}
			FHitResult Hit;
			const FVector Start = UnitLoc + FVector(0.0f, 0.0f, 80.0f);
			const FVector End = PlayerPos + FVector(0.0f, 0.0f, 60.0f);
			const bool bBlocked = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, LOSParams) &&
				Hit.GetActor() != Pawn;
			return !bBlocked;
		};

		TArray<FPoliceMapUnit> PoliceUnits;

		// 6a. Dispatched Sheriff Officers (on foot)
		for (TActorIterator<ACountyPoliceController> It(World); It; ++It)
		{
			ACountyPoliceController* Ctrl = *It;
			if (!IsValid(Ctrl))
			{
				continue;
			}
			APawn* OfficerPawn = Ctrl->GetPawn();
			if (!IsValid(OfficerPawn) || OfficerPawn->IsHidden())
			{
				continue;
			}
			if (const UCountyHealthComponent* Health = OfficerPawn->FindComponentByClass<UCountyHealthComponent>();
				Health && Health->IsDead())
			{
				continue;
			}
			const FVector Loc = OfficerPawn->GetActorLocation();
			const float YawDeg = OfficerPawn->GetActorRotation().Yaw;
			const bool bHasTarget = IsValid(Ctrl->GetTargetSuspect());
			const bool bAlerted = bGlobalPursuit || bHasTarget ||
				HasPlayerLOSInCone(Loc, YawDeg, 4600.0f, 55.0f, OfficerPawn);
			PoliceUnits.Add({ Loc, YawDeg, false, bAlerted });
		}

		// 6b. Active Sheriff Patrol / Traffic-Stop Cruisers (with exact forward yaw)
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!IsValid(Actor) || Actor->IsHidden())
			{
				continue;
			}
			const USceneComponent* RootComp = Actor->GetRootComponent();
			if (!RootComp || RootComp->GetFName() != TEXT("CruiserRoot"))
			{
				continue;
			}
			const FVector Loc = Actor->GetActorLocation();
			const float YawDeg = Actor->GetActorRotation().Yaw;
			const bool bAlerted = bGlobalPursuit || bTrafficStopActive ||
				HasPlayerLOSInCone(Loc, YawDeg, 5600.0f, 55.0f, Actor);
			PoliceUnits.Add({ Loc, YawDeg, true, bAlerted });
		}

		// 6c. Fallback for any cruiser reported by subsystem without a CruiserRoot match
		if (Police)
		{
			for (const FVector& CLoc : Police->GetActiveCruiserLocations())
			{
				bool bMatched = false;
				for (const FPoliceMapUnit& Existing : PoliceUnits)
				{
					if (Existing.bCruiser && FVector::DistSquared2D(Existing.WorldLocation, CLoc) <= FMath::Square(250.0f))
					{
						bMatched = true;
						break;
					}
				}
				if (!bMatched)
				{
					const float FallbackYaw = IsValid(Pawn)
						? (PlayerPos - CLoc).Rotation().Yaw
						: 0.0f;
					PoliceUnits.Add({ CLoc, FallbackYaw, true, bGlobalPursuit || bTrafficStopActive });
				}
			}
		}

		// Draw vision cones underneath dots, then crisp flashing Blue & Red dots on top
		const FLinearColor SirenRed(1.0f, 0.12f, 0.14f, 1.0f);
		const FLinearColor SirenBlue(0.12f, 0.50f, 1.0f, 1.0f);
		const FLinearColor PatrolConeFill(0.12f, 0.65f, 1.0f, 0.28f);
		const FLinearColor PatrolConeEdge(0.28f, 0.88f, 1.0f, 0.72f);
		const FLinearColor AlertConeFill(1.0f, 0.24f, 0.08f, 0.36f);
		const FLinearColor AlertConeEdge(1.0f, 0.48f, 0.14f, 0.88f);

		for (int32 UnitIdx = 0; UnitIdx < PoliceUnits.Num(); ++UnitIdx)
		{
			const FPoliceMapUnit& Unit = PoliceUnits[UnitIdx];
			const float HalfAngleDeg = Unit.bAlerted ? 60.0f : 45.0f;
			const float RangeCm = Unit.bAlerted
				? (Unit.bCruiser ? 5800.0f : 4800.0f)
				: (Unit.bCruiser ? 4600.0f : 3800.0f);
			DrawVisionCone(
				Unit.WorldLocation,
				Unit.YawDeg,
				RangeCm,
				HalfAngleDeg,
				Unit.bAlerted ? AlertConeFill : PatrolConeFill,
				Unit.bAlerted ? AlertConeEdge : PatrolConeEdge,
				BaseLayer + 5);

			const FVector2D UnitPx = WorldToLocal(Unit.WorldLocation.X, Unit.WorldLocation.Y);
			if (UnitPx.X < -16.0f || UnitPx.Y < -16.0f || UnitPx.X > Size.X + 16.0f || UnitPx.Y > Size.Y + 16.0f)
			{
				continue;
			}

			// Alternate Red/Blue siren phase using real-time seconds
			const double FlashRateHz = Unit.bAlerted ? 5.5 : 2.8;
			const bool bPhaseRed = FMath::Fmod(RealTimeSec * FlashRateHz + static_cast<double>(UnitIdx) * 0.37, 1.0) < 0.5;
			const FLinearColor PrimaryCol = bPhaseRed ? SirenRed : SirenBlue;
			const FLinearColor SecondaryCol = bPhaseRed ? SirenBlue : SirenRed;
			const float DotRadius = Unit.bCruiser
				? (bFullCountyMap ? 6.5f : 5.2f)
				: (bFullCountyMap ? 5.0f : 4.2f);

			// Pulsing siren halo + dark crisp rim + bright alternating dot
			DrawCircleDot(UnitPx, DotRadius + 3.0f, FLinearColor(PrimaryCol.R, PrimaryCol.G, PrimaryCol.B, 0.32f), BaseLayer + 7);
			DrawCircleDot(UnitPx, DotRadius + 1.2f, FLinearColor(0.03f, 0.04f, 0.06f, 0.92f), BaseLayer + 7);
			DrawCircleDot(UnitPx, DotRadius, PrimaryCol, BaseLayer + 8);

			// Cruisers display subtle opposite-phase side strobe pip so B/R identity reads immediately
			if (Unit.bCruiser)
			{
				const float Rad = FMath::DegreesToRadians(Unit.YawDeg);
				const FVector2D RightPx(FMath::Sin(Rad), FMath::Cos(Rad));
				DrawCircleDot(UnitPx + RightPx * (DotRadius * 0.95f), DotRadius * 0.48f, SecondaryCol, BaseLayer + 8);
			}
			else
			{
				DrawCircleDot(UnitPx, DotRadius * 0.36f, FLinearColor(1.0f, 1.0f, 1.0f, 0.85f), BaseLayer + 8);
			}
		}
	}

	// 7. Player Marker + Heading Line
	const FVector2D PPos = WorldToLocal(PlayerPos.X, PlayerPos.Y);
	const float Rad = FMath::DegreesToRadians(PlayerYaw);
	const FVector2D FwdDir(FMath::Cos(Rad), -FMath::Sin(Rad));
	TArray<FVector2D> ArrowPts = { PPos, PPos + FwdDir * (bFullCountyMap ? 16.0f : 13.0f) };
	FSlateDrawElement::MakeLines(
		OutDrawElements, BaseLayer + 9, AllottedGeometry.ToPaintGeometry(),
		ArrowPts, ESlateDrawEffect::None, FLinearColor(0.25f, 1.0f, 0.95f, 1.0f), true, 2.5f);
	FSlateDrawElement::MakeBox(
		OutDrawElements, BaseLayer + 10,
		AllottedGeometry.ToPaintGeometry(FVector2D(8.0f, 8.0f), FSlateLayoutTransform(PPos - FVector2D(4.0f, 4.0f))),
		WhiteBrush, ESlateDrawEffect::None, FLinearColor::White);

	// Legend Header
	FSlateDrawElement::MakeText(
		OutDrawElements, BaseLayer + 11,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size.X, 18.0f), FSlateLayoutTransform(FVector2D(6.0f, 4.0f))),
		bFullCountyMap ? TEXT("ENTERPRISE COUNTY MAP [M] · Gold:Town Hall  Cyan:Guns  Orange:For Sale($10k)  Green:Owned  Police:B/R Cones")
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
			FSlateDrawElement::MakeText(OutDrawElements, BaseLayer + 12,
				AllottedGeometry.ToPaintGeometry(FVector2D(14, 18), FSlateLayoutTransform(Pos - FVector2D(4, 9))),
				Marker.Label, MarkerFont, ESlateDrawEffect::None,
				Marker.bDiscovery ? FLinearColor(0.40f, 0.93f, 1.0f) : FLinearColor(1.0f, 0.80f, 0.22f));
		}
	}

	OutDrawElements.PopClip();
	return BaseLayer + 13;
}