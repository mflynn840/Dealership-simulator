// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyTownHall.h"

#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyGraphicsDirectorSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Quests/CountyQuestSubsystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Town Hall geometry from Scripts/unreal/fit_out_town_hall.py:
	// PIVOT_X = -25675.0, PIVOT_Y = -393.25, FLOOR = 704.0
	// Facade_Portal_{0,1,2}: x = 733 -> world X = -24942.0
	//   y = (-675, 0, +675) -> world Y = (-1068.25, -393.25, +281.75)
	//   Jambs at y +/- 152 (width 17) -> inner clear width = 287 cm (+/- 143.5 cm)
	//   Head at z = 1057 (height 16) -> clear height = 345 cm (704 .. 1049)
	constexpr float TownHallPivotY = -393.25f;
	constexpr float PortalLocalOffsetsY[ACountyTownHall::NumDoorPortals] = { -675.0f, 0.0f, 675.0f };

	constexpr float PortalClearWidthCm = 287.0f;
	constexpr float PortalHalfClearWidthCm = PortalClearWidthCm * 0.5f; // 143.5
	constexpr float PortalClearHeightCm = 345.0f;

	constexpr float LeafHeightCm = 257.0f;
	constexpr float LeafWidthCm = 143.0f;
	constexpr float LeafHalfWidthCm = LeafWidthCm * 0.5f; // 71.5
	constexpr float LeafClosedCenterY = 71.75f; // Leaves tiny 0.5 cm center meeting seam
	constexpr float LeafSlideDistanceCm = 136.0f; // Opens to 272 cm clear passage
	constexpr float LeafThicknessCm = 6.0f;

	constexpr float TransomBarCenterZ = 262.0f;
	constexpr float TransomBarHeightCm = 10.0f;
	constexpr float TransomGlassBottomZ = TransomBarCenterZ + TransomBarHeightCm * 0.5f; // 267
	constexpr float TransomGlassHeightCm = 70.0f; // 267 .. 337
	constexpr float HeaderRailCenterZ = 341.0f;
	constexpr float HeaderRailHeightCm = 8.0f;

	constexpr float CollisionDisableAlpha = 0.28f;
	constexpr float DoorOpenInterpSpeed = 5.0f;
	constexpr float DoorCloseInterpSpeed = 3.1f;
	constexpr float DoorSoundTriggerAlpha = 0.06f;

	constexpr float ClockDialCenterX = 100.0f;
	constexpr float ClockDialCenterZ = 237.0f;
	constexpr float ClockDialRadiusCm = 116.0f;
	constexpr float ClockDefaultTimeHours = 10.5f;
}

float ACountyTownHall::GetPortalWorldY(const int32 PortalIndex)
{
	const int32 SafeIndex = FMath::Clamp(PortalIndex, 0, NumDoorPortals - 1);
	return TownHallPivotY + PortalLocalOffsetsY[SafeIndex];
}

ACountyTownHall::ACountyTownHall()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("TownHallRoot"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> EmissiveMat(
		TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> WalnutAsset(
		TEXT("/Game/County/Environment/TownHall/MI_TownHall_Walnut.MI_TownHall_Walnut"));
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> BronzeAsset(
		TEXT("/Game/County/Environment/TownHall/MI_TownHall_DarkBronze.MI_TownHall_DarkBronze"));
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> BrassAsset(
		TEXT("/Game/County/Environment/TownHall/MI_TownHall_Brass.MI_TownHall_Brass"));
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> CivicGreenAsset(
		TEXT("/Game/County/Environment/TownHall/MI_TownHall_CivicGreen.MI_TownHall_CivicGreen"));
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> GlassAsset(
		TEXT("/Game/Buildings04/Mats/MI_Glass.MI_Glass"));
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> OpenSfxAsset(
		TEXT("/Game/County/Audio/SFX/SFX_DoorOpen.SFX_DoorOpen"));
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> CloseSfxAsset(
		TEXT("/Game/County/Audio/SFX/SFX_DoorClose.SFX_DoorClose"));

	DoorOpenSound = OpenSfxAsset.Get();
	DoorCloseSound = CloseSfxAsset.Get();

	UMaterialInterface* WalnutMat = WalnutAsset.Get();
	UMaterialInterface* BronzeMat = BronzeAsset.Get();
	UMaterialInterface* BrassMat = BrassAsset.Get();
	UMaterialInterface* GreenMat = CivicGreenAsset.Get();
	UMaterialInterface* GlassMat = GlassAsset.Get();

	if (BasicMat.Succeeded() && BasicMat.Object)
	{
		if (!WalnutMat)
		{
			UMaterialInstanceDynamic* Fallback = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallWalnutFallback"));
			if (Fallback)
			{
				Fallback->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.22f, 0.105f, 0.052f, 1.0f));
				WalnutMat = Fallback;
			}
		}
		if (!BronzeMat)
		{
			UMaterialInstanceDynamic* Fallback = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallBronzeFallback"));
			if (Fallback)
			{
				Fallback->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.075f, 0.052f, 0.031f, 1.0f));
				BronzeMat = Fallback;
			}
		}
		if (!BrassMat)
		{
			UMaterialInstanceDynamic* Fallback = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallBrassFallback"));
			if (Fallback)
			{
				Fallback->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.72f, 0.50f, 0.14f, 1.0f));
				BrassMat = Fallback;
			}
		}
		if (!GreenMat)
		{
			UMaterialInstanceDynamic* Fallback = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallGreenFallback"));
			if (Fallback)
			{
				Fallback->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.037f, 0.115f, 0.081f, 1.0f));
				GreenMat = Fallback;
			}
		}
		if (!GlassMat)
		{
			UMaterialInstanceDynamic* Fallback = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallGlassFallback"));
			if (Fallback)
			{
				Fallback->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.55f, 0.72f, 0.82f, 1.0f));
				GlassMat = Fallback;
			}
		}
	}

	DeskMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReceptionDeskMesh"));
	DeskMesh->SetupAttachment(Root);
	if (CubeMesh.Succeeded())
	{
		DeskMesh->SetStaticMesh(CubeMesh.Object);
	}
	DeskMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));
	DeskMesh->SetRelativeScale3D(FVector(1.1f, 3.2f, 1.04f));
	DeskMesh->SetCollisionObjectType(ECC_WorldDynamic);
	DeskMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	DeskMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	if (WalnutMat)
	{
		DeskMesh->SetMaterial(0, WalnutMat);
	}

	SignPlaqueMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaqueMesh"));
	SignPlaqueMesh->SetupAttachment(Root);
	if (CubeMesh.Succeeded())
	{
		SignPlaqueMesh->SetStaticMesh(CubeMesh.Object);
	}
	SignPlaqueMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
	SignPlaqueMesh->SetRelativeScale3D(FVector(0.14f, 2.8f, 0.85f));
	SignPlaqueMesh->SetCollisionProfileName(TEXT("NoCollision"));
	if (GreenMat)
	{
		SignPlaqueMesh->SetMaterial(0, GreenMat);
	}

	InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("RegistrationVolume"));
	InteractionVolume->SetupAttachment(Root);
	InteractionVolume->SetRelativeLocation(FVector(50.0f, 0.0f, 75.0f));
	InteractionVolume->SetBoxExtent(FVector(190.0f, 220.0f, 120.0f));
	InteractionVolume->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionVolume->SetCollisionResponseToAllChannels(ECR_Overlap);
	InteractionVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	ClerkSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ClerkSignText"));
	ClerkSignText->SetupAttachment(Root);
	ClerkSignText->SetRelativeLocation(FVector(12.0f, 0.0f, 168.0f));
	ClerkSignText->SetHorizontalAlignment(EHTA_Center);
	ClerkSignText->SetVerticalAlignment(EVRTA_TextCenter);
	ClerkSignText->SetWorldSize(24.0f);
	ClerkSignText->SetTextRenderColor(FColor(250, 215, 110, 255));
	ClerkSignText->SetText(FText::FromString(TEXT("TOWN HALL RECEPTION\n[E] Register as Resident")));

	// Build framed double walnut-and-glass sliding doors aligned flush in all three
	// real East facade portals (South Council, Center Lobby, North Main Entrance).
	UStaticMesh* Mesh = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
	for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
	{
		BuildDoorPortal(PortalIdx, GetPortalWorldY(PortalIdx), Mesh, WalnutMat, BronzeMat, GlassMat, BrassMat);
	}

	// Preserve legacy component pointers mapped to the Center Portal (Portal 1).
	AutoDoorLeft = DoorPortals[1].LeftCollisionPanel;
	AutoDoorRight = DoorPortals[1].RightCollisionPanel;

	// Build working civic clock tower mounted atop the Town Hall East facade pediment.
	UMaterialInterface* ClockStoneMat = nullptr;
	UMaterialInterface* ClockHandMat = nullptr;
	UMaterialInterface* ClockDialMat = nullptr;
	if (BasicMat.Succeeded() && BasicMat.Object)
	{
		if (UMaterialInstanceDynamic* StoneMid = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallClockStoneFallback")))
		{
			StoneMid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.76f, 0.72f, 0.64f, 1.0f));
			ClockStoneMat = StoneMid;
		}
		if (UMaterialInstanceDynamic* HandMid = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallClockHandFallback")))
		{
			HandMid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.03f, 0.03f, 0.035f, 1.0f));
			ClockHandMat = HandMid;
		}
	}
	if (EmissiveMat.Succeeded() && EmissiveMat.Get())
	{
		if (UMaterialInstanceDynamic* DialMid = UMaterialInstanceDynamic::Create(EmissiveMat.Get(), this, TEXT("TownHallClockDialEmissive")))
		{
			DialMid->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.55f, 1.50f, 1.32f, 1.0f));
			ClockDialMat = DialMid;
		}
	}
	else if (BasicMat.Succeeded() && BasicMat.Object)
	{
		if (UMaterialInstanceDynamic* DialMid = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallClockDialFallback")))
		{
			DialMid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.94f, 0.88f, 1.0f));
			ClockDialMat = DialMid;
		}
	}
	BuildClockTower(
		Mesh,
		CylinderMesh.Succeeded() ? CylinderMesh.Object : nullptr,
		SphereMesh.Succeeded() ? SphereMesh.Object : nullptr,
		ClockStoneMat,
		ClockDialMat,
		BrassMat,
		ClockHandMat,
		BronzeMat);
}

UStaticMeshComponent* ACountyTownHall::CreateDoorPart(
	const FString& PartName,
	USceneComponent* Parent,
	UStaticMesh* Mesh,
	const FVector& RelLocation,
	const FVector& RelScale,
	UMaterialInterface* Material,
	const bool bBlockingPanel)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*PartName);
	Part->SetupAttachment(Parent);
	if (Mesh)
	{
		Part->SetStaticMesh(Mesh);
	}
	Part->SetRelativeLocation(RelLocation);
	Part->SetRelativeScale3D(RelScale);
	Part->SetCanEverAffectNavigation(false);
	if (Material)
	{
		Part->SetMaterial(0, Material);
	}
	if (bBlockingPanel)
	{
		Part->SetCollisionObjectType(ECC_WorldDynamic);
		Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	else
	{
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		Part->SetGenerateOverlapEvents(false);
	}
	return Part;
}

void ACountyTownHall::BuildSlidingLeaf(
	const FString& LeafTag,
	USceneComponent* ParentPivot,
	const float HandleSideSign,
	UStaticMesh* CubeMesh,
	UMaterialInterface* WalnutMat,
	UMaterialInterface* GlassMat,
	UMaterialInterface* BrassMat,
	TObjectPtr<UStaticMeshComponent>& OutCollisionPanel)
{
	// Invisible/thin structural collision slab spanning the whole sliding leaf so
	// players collide solidly when closed and pass cleanly once opening begins.
	OutCollisionPanel = CreateDoorPart(
		LeafTag + TEXT("_Collision"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, 0.0f, LeafHeightCm * 0.5f),
		FVector(LeafThicknessCm / 100.0f, LeafWidthCm / 100.0f, LeafHeightCm / 100.0f),
		WalnutMat,
		true);
	OutCollisionPanel->SetHiddenInGame(true);
	OutCollisionPanel->SetVisibility(false);

	// Walnut perimeter frame: bottom kickplate, top rail, inner & outer stiles.
	const float KickHeight = 36.0f;
	const float TopRailHeight = 16.0f;
	const float StileWidth = 14.0f;
	const float GlassHeight = LeafHeightCm - KickHeight - TopRailHeight; // 205 cm
	const float GlassWidth = LeafWidthCm - StileWidth * 2.0f;            // 115 cm
	const float GlassCenterZ = KickHeight + GlassHeight * 0.5f;          // 138.5 cm
	const float DepthScale = LeafThicknessCm / 100.0f;

	CreateDoorPart(
		LeafTag + TEXT("_Kickplate"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, 0.0f, KickHeight * 0.5f),
		FVector(DepthScale, LeafWidthCm / 100.0f, KickHeight / 100.0f),
		WalnutMat,
		false);

	CreateDoorPart(
		LeafTag + TEXT("_TopRail"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, 0.0f, LeafHeightCm - TopRailHeight * 0.5f),
		FVector(DepthScale, LeafWidthCm / 100.0f, TopRailHeight / 100.0f),
		WalnutMat,
		false);

	const float StileOffsetY = LeafHalfWidthCm - StileWidth * 0.5f;
	CreateDoorPart(
		LeafTag + TEXT("_StileInner"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, HandleSideSign * StileOffsetY, GlassCenterZ),
		FVector(DepthScale, StileWidth / 100.0f, GlassHeight / 100.0f),
		WalnutMat,
		false);

	CreateDoorPart(
		LeafTag + TEXT("_StileOuter"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, -HandleSideSign * StileOffsetY, GlassCenterZ),
		FVector(DepthScale, StileWidth / 100.0f, GlassHeight / 100.0f),
		WalnutMat,
		false);

	// Center mid-rail mullion for classic civic double-door styling.
	CreateDoorPart(
		LeafTag + TEXT("_MidMullion"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, 0.0f, 118.0f),
		FVector((LeafThicknessCm + 1.2f) / 100.0f, GlassWidth / 100.0f, 5.5f / 100.0f),
		WalnutMat,
		false);

	// Translucent architectural glass pane.
	CreateDoorPart(
		LeafTag + TEXT("_GlassPane"),
		ParentPivot,
		CubeMesh,
		FVector(0.0f, 0.0f, GlassCenterZ),
		FVector(1.8f / 100.0f, GlassWidth / 100.0f, GlassHeight / 100.0f),
		GlassMat,
		false);

	// Interior and exterior vertical brass push-handles near the meeting edge.
	const float HandleY = HandleSideSign * (LeafHalfWidthCm - 15.0f);
	const float HandleZ = 112.0f;
	const float HandleHeight = 72.0f;
	for (const float SideX : { -1.0f, 1.0f })
	{
		const FString SideSuffix = SideX > 0.0f ? TEXT("_Ext") : TEXT("_Int");
		CreateDoorPart(
			LeafTag + TEXT("_Handle") + SideSuffix,
			ParentPivot,
			CubeMesh,
			FVector(SideX * 7.2f, HandleY, HandleZ),
			FVector(3.0f / 100.0f, 3.2f / 100.0f, HandleHeight / 100.0f),
			BrassMat,
			false);
		// Upper and lower brass standoff brackets anchoring the handle bar to the stile.
		for (const float EndZ : { -1.0f, 1.0f })
		{
			const FString EndSuffix = EndZ > 0.0f ? TEXT("_Top") : TEXT("_Bot");
			CreateDoorPart(
				LeafTag + TEXT("_Bracket") + SideSuffix + EndSuffix,
				ParentPivot,
				CubeMesh,
				FVector(SideX * 4.8f, HandleY, HandleZ + EndZ * 26.0f),
				FVector(4.4f / 100.0f, 2.8f / 100.0f, 2.8f / 100.0f),
				BrassMat,
				false);
		}
	}
}

void ACountyTownHall::BuildDoorPortal(
	const int32 PortalIndex,
	const float PortalWorldY,
	UStaticMesh* CubeMesh,
	UMaterialInterface* WalnutMat,
	UMaterialInterface* BronzeMat,
	UMaterialInterface* GlassMat,
	UMaterialInterface* BrassMat)
{
	FSlidingDoorPortal& Portal = DoorPortals[PortalIndex];
	Portal.WorldCenter = FVector(DoorPortalWorldX, PortalWorldY, DoorPortalFloorZ);

	const FString Prefix = FString::Printf(TEXT("THDoor_%d"), PortalIndex);
	Portal.PortalRoot = CreateDefaultSubobject<USceneComponent>(*(Prefix + TEXT("_Root")));
	Portal.PortalRoot->SetupAttachment(Root);
	Portal.PortalRoot->SetAbsolute(true, true, true);
	Portal.PortalRoot->SetRelativeLocation(Portal.WorldCenter);
	Portal.PortalRoot->SetRelativeRotation(FRotator::ZeroRotator);
	Portal.PortalRoot->SetRelativeScale3D(FVector::OneVector);

	// Visible side jambs tucked cleanly inside the building's structural portal frame.
	const float JambWidth = 6.0f;
	const float JambDepth = 22.0f;
	for (const float SideSign : { -1.0f, 1.0f })
	{
		const FString SideSuffix = SideSign < 0.0f ? TEXT("_JambL") : TEXT("_JambR");
		CreateDoorPart(
			Prefix + SideSuffix,
			Portal.PortalRoot,
			CubeMesh,
			FVector(0.0f, SideSign * (PortalHalfClearWidthCm - JambWidth * 0.5f), PortalClearHeightCm * 0.5f),
			FVector(JambDepth / 100.0f, JambWidth / 100.0f, PortalClearHeightCm / 100.0f),
			BronzeMat,
			false);
	}

	// Horizontal transom cross-bar separating the sliding doors from the upper transom window.
	CreateDoorPart(
		Prefix + TEXT("_TransomBar"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(0.0f, 0.0f, TransomBarCenterZ),
		FVector(20.0f / 100.0f, PortalClearWidthCm / 100.0f, TransomBarHeightCm / 100.0f),
		BronzeMat,
		false);

	// Thin brass accent strip along the exterior transom bar.
	CreateDoorPart(
		Prefix + TEXT("_TransomBrass"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(10.6f, 0.0f, TransomBarCenterZ),
		FVector(1.5f / 100.0f, (PortalClearWidthCm - 12.0f) / 100.0f, 2.2f / 100.0f),
		BrassMat,
		false);

	// Upper header trim rail meeting the portal lintel flush.
	CreateDoorPart(
		Prefix + TEXT("_HeaderRail"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(0.0f, 0.0f, HeaderRailCenterZ),
		FVector(20.0f / 100.0f, PortalClearWidthCm / 100.0f, HeaderRailHeightCm / 100.0f),
		BronzeMat,
		false);

	// Transom glass pane and vertical center mullion above the sliding doors.
	CreateDoorPart(
		Prefix + TEXT("_TransomGlass"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(0.0f, 0.0f, TransomGlassBottomZ + TransomGlassHeightCm * 0.5f),
		FVector(1.8f / 100.0f, (PortalClearWidthCm - JambWidth * 2.0f) / 100.0f, TransomGlassHeightCm / 100.0f),
		GlassMat,
		false);
	CreateDoorPart(
		Prefix + TEXT("_TransomMullion"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(0.0f, 0.0f, TransomGlassBottomZ + TransomGlassHeightCm * 0.5f),
		FVector(8.0f / 100.0f, 5.0f / 100.0f, TransomGlassHeightCm / 100.0f),
		BronzeMat,
		false);

	// Subtle brass threshold strip flush on the landing floor.
	CreateDoorPart(
		Prefix + TEXT("_Threshold"),
		Portal.PortalRoot,
		CubeMesh,
		FVector(0.0f, 0.0f, 1.0f),
		FVector(22.0f / 100.0f, PortalClearWidthCm / 100.0f, 2.0f / 100.0f),
		BrassMat,
		false);

	// Sliding door leaf pivots.
	Portal.LeftLeafPivot = CreateDefaultSubobject<USceneComponent>(*(Prefix + TEXT("_LeftPivot")));
	Portal.LeftLeafPivot->SetupAttachment(Portal.PortalRoot);
	Portal.LeftLeafPivot->SetRelativeLocation(FVector(0.0f, -LeafClosedCenterY, 0.0f));

	Portal.RightLeafPivot = CreateDefaultSubobject<USceneComponent>(*(Prefix + TEXT("_RightPivot")));
	Portal.RightLeafPivot->SetupAttachment(Portal.PortalRoot);
	Portal.RightLeafPivot->SetRelativeLocation(FVector(0.0f, LeafClosedCenterY, 0.0f));

	// Left leaf handle sits on its +Y (meeting) edge; Right leaf handle sits on its -Y edge.
	BuildSlidingLeaf(Prefix + TEXT("_LeftLeaf"), Portal.LeftLeafPivot, 1.0f, CubeMesh, WalnutMat, GlassMat, BrassMat, Portal.LeftCollisionPanel);
	BuildSlidingLeaf(Prefix + TEXT("_RightLeaf"), Portal.RightLeafPivot, -1.0f, CubeMesh, WalnutMat, GlassMat, BrassMat, Portal.RightCollisionPanel);
}

void ACountyTownHall::ApplyPortalWorldTransforms()
{
	for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
	{
		FSlidingDoorPortal& Portal = DoorPortals[PortalIdx];
		Portal.WorldCenter = FVector(DoorPortalWorldX, GetPortalWorldY(PortalIdx), DoorPortalFloorZ);
		if (Portal.PortalRoot)
		{
			Portal.PortalRoot->SetAbsolute(true, true, true);
			Portal.PortalRoot->SetWorldLocationAndRotation(Portal.WorldCenter, FRotator::ZeroRotator);
			Portal.PortalRoot->SetWorldScale3D(FVector::OneVector);
		}
	}
}

UStaticMeshComponent* ACountyTownHall::CreateClockPart(
	const FString& PartName,
	USceneComponent* Parent,
	UStaticMesh* Mesh,
	const FVector& RelLocation,
	const FRotator& RelRotation,
	const FVector& RelScale,
	UMaterialInterface* Material)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*PartName);
	Part->SetupAttachment(Parent);
	if (Mesh)
	{
		Part->SetStaticMesh(Mesh);
	}
	Part->SetRelativeLocationAndRotation(RelLocation, RelRotation);
	Part->SetRelativeScale3D(RelScale);
	Part->SetCollisionProfileName(TEXT("NoCollision"));
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	if (Material)
	{
		Part->SetMaterial(0, Material);
	}
	return Part;
}

void ACountyTownHall::BuildClockTower(
	UStaticMesh* CubeMesh,
	UStaticMesh* CylinderMesh,
	UStaticMesh* SphereMesh,
	UMaterialInterface* StoneMat,
	UMaterialInterface* DialMat,
	UMaterialInterface* BrassMat,
	UMaterialInterface* HandMat,
	UMaterialInterface* BronzeMat)
{
	ClockTowerRoot = CreateDefaultSubobject<USceneComponent>(TEXT("TownHallClockTowerRoot"));
	ClockTowerRoot->SetupAttachment(Root);
	ApplyClockTowerWorldTransform();

	// Architectural pediment/tower housing resting solidly on Facade_Stone_Sign_Surround.
	CreateClockPart(TEXT("ClockTower_BasePlinth"), ClockTowerRoot, CubeMesh,
		FVector(0.0f, 0.0f, 28.0f), FRotator::ZeroRotator, FVector(1.20f, 4.40f, 0.56f), StoneMat);
	CreateClockPart(TEXT("ClockTower_LowerMolding"), ClockTowerRoot, CubeMesh,
		FVector(-5.0f, 0.0f, 66.0f), FRotator::ZeroRotator, FVector(1.40f, 4.00f, 0.22f), BronzeMat);
	CreateClockPart(TEXT("ClockTower_Body"), ClockTowerRoot, CubeMesh,
		FVector(-10.0f, 0.0f, ClockDialCenterZ), FRotator::ZeroRotator, FVector(2.20f, 3.40f, 3.20f), StoneMat);

	// Flanking corner pilasters framing the illuminated East clock dial.
	for (const float Side : { -1.0f, 1.0f })
	{
		const FString Tag = Side < 0.0f ? TEXT("S") : TEXT("N");
		CreateClockPart(FString::Printf(TEXT("ClockTower_Pilaster_%s"), *Tag), ClockTowerRoot, CubeMesh,
			FVector(96.0f, Side * 155.0f, ClockDialCenterZ), FRotator::ZeroRotator, FVector(0.26f, 0.34f, 3.20f), StoneMat);
		CreateClockPart(FString::Printf(TEXT("ClockTower_PilasterCap_%s"), *Tag), ClockTowerRoot, CubeMesh,
			FVector(98.0f, Side * 155.0f, 391.0f), FRotator::ZeroRotator, FVector(0.32f, 0.42f, 0.14f), BrassMat);
		CreateClockPart(FString::Printf(TEXT("ClockTower_PilasterBase_%s"), *Tag), ClockTowerRoot, CubeMesh,
			FVector(98.0f, Side * 155.0f, 84.0f), FRotator::ZeroRotator, FVector(0.32f, 0.42f, 0.16f), BronzeMat);
	}

	// Upper cornice, stepped cupola tiers, and brushed-brass spire finial.
	CreateClockPart(TEXT("ClockTower_Cornice"), ClockTowerRoot, CubeMesh,
		FVector(-10.0f, 0.0f, 409.0f), FRotator::ZeroRotator, FVector(2.60f, 3.92f, 0.24f), BronzeMat);
	CreateClockPart(TEXT("ClockTower_Tier1"), ClockTowerRoot, CubeMesh,
		FVector(-10.0f, 0.0f, 444.0f), FRotator::ZeroRotator, FVector(2.10f, 3.16f, 0.46f), StoneMat);
	CreateClockPart(TEXT("ClockTower_Tier2"), ClockTowerRoot, CubeMesh,
		FVector(-10.0f, 0.0f, 486.0f), FRotator::ZeroRotator, FVector(1.54f, 2.28f, 0.40f), StoneMat);
	CreateClockPart(TEXT("ClockTower_SpireBase"), ClockTowerRoot, CubeMesh,
		FVector(-10.0f, 0.0f, 514.0f), FRotator::ZeroRotator, FVector(0.76f, 0.76f, 0.16f), BrassMat);
	CreateClockPart(TEXT("ClockTower_SpireRod"), ClockTowerRoot, CylinderMesh,
		FVector(-10.0f, 0.0f, 560.0f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.88f), BrassMat);
	CreateClockPart(TEXT("ClockTower_FinialOrb"), ClockTowerRoot, SphereMesh,
		FVector(-10.0f, 0.0f, 608.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 0.28f), BrassMat);

	// Backing brass bezel disc & softly illuminated white dial face facing East (+X).
	const FRotator FaceEastRot(90.0f, 0.0f, 0.0f);
	const float BezelBackScaleXY = (ClockDialRadiusCm + 10.0f) * 2.0f / 100.0f;
	const float DialScaleXY = ClockDialRadiusCm * 2.0f / 100.0f;
	CreateClockPart(TEXT("Clock_BezelBack"), ClockTowerRoot, CylinderMesh,
		FVector(ClockDialCenterX + 1.0f, 0.0f, ClockDialCenterZ), FaceEastRot,
		FVector(BezelBackScaleXY, BezelBackScaleXY, 0.10f), BrassMat);

	ClockDialFaceMesh = CreateClockPart(TEXT("Clock_DialFace"), ClockTowerRoot, CylinderMesh,
		FVector(ClockDialCenterX + 4.0f, 0.0f, ClockDialCenterZ), FaceEastRot,
		FVector(DialScaleXY, DialScaleXY, 0.06f), DialMat);

	// Raised 3D brushed-brass bezel ring segments around the dial perimeter.
	constexpr int32 BezelSegments = 24;
	constexpr float BezelRingRadiusCm = ClockDialRadiusCm + 5.0f;
	for (int32 SegIdx = 0; SegIdx < BezelSegments; ++SegIdx)
	{
		const float AngleRad = (static_cast<float>(SegIdx) / static_cast<float>(BezelSegments)) * UE_TWO_PI;
		const FVector RadialDir(0.0f, -FMath::Sin(AngleRad), FMath::Cos(AngleRad));
		const FRotator SegRot = FRotationMatrix::MakeFromXZ(FVector::ForwardVector, RadialDir).Rotator();
		const FVector SegPos = FVector(ClockDialCenterX + 6.5f, 0.0f, ClockDialCenterZ) + RadialDir * BezelRingRadiusCm;
		CreateClockPart(FString::Printf(TEXT("Clock_BezelSeg_%02d"), SegIdx), ClockTowerRoot, CubeMesh,
			SegPos, SegRot, FVector(0.11f, 0.34f, 0.11f), BrassMat);
	}

	// 12 crisp radial hour tick marks (cardinal 12/3/6/9 ticks emphasized).
	constexpr float TickRadiusCm = 96.0f;
	for (int32 HourIdx = 0; HourIdx < 12; ++HourIdx)
	{
		const bool bCardinal = (HourIdx % 3) == 0;
		const float AngleRad = (static_cast<float>(HourIdx) / 12.0f) * UE_TWO_PI;
		const FVector RadialDir(0.0f, -FMath::Sin(AngleRad), FMath::Cos(AngleRad));
		const FRotator TickRot = FRotationMatrix::MakeFromXZ(FVector::ForwardVector, RadialDir).Rotator();
		const float TickLenScale = bCardinal ? 0.24f : 0.16f;
		const float TickWidthScale = bCardinal ? 0.075f : 0.045f;
		const FVector TickPos = FVector(ClockDialCenterX + 8.5f, 0.0f, ClockDialCenterZ) + RadialDir * TickRadiusCm;
		CreateClockPart(FString::Printf(TEXT("Clock_Tick_%02d"), HourIdx), ClockTowerRoot, CubeMesh,
			TickPos, TickRot, FVector(0.03f, TickWidthScale, TickLenScale), HandMat);
	}

	// Hour & Minute hand pivots centered cleanly in front of the dial face (zero Z-fighting).
	ClockHourHandPivot = CreateDefaultSubobject<USceneComponent>(TEXT("Clock_HourHandPivot"));
	ClockHourHandPivot->SetupAttachment(ClockTowerRoot);
	ClockHourHandPivot->SetRelativeLocation(FVector(ClockDialCenterX + 10.5f, 0.0f, ClockDialCenterZ));
	CreateClockPart(TEXT("Clock_HourHandMesh"), ClockHourHandPivot, CubeMesh,
		FVector(0.0f, 0.0f, 26.0f), FRotator::ZeroRotator, FVector(0.032f, 0.105f, 0.80f), HandMat);

	ClockMinuteHandPivot = CreateDefaultSubobject<USceneComponent>(TEXT("Clock_MinuteHandPivot"));
	ClockMinuteHandPivot->SetupAttachment(ClockTowerRoot);
	ClockMinuteHandPivot->SetRelativeLocation(FVector(ClockDialCenterX + 14.0f, 0.0f, ClockDialCenterZ));
	CreateClockPart(TEXT("Clock_MinuteHandMesh"), ClockMinuteHandPivot, CubeMesh,
		FVector(0.0f, 0.0f, 37.0f), FRotator::ZeroRotator, FVector(0.028f, 0.068f, 1.10f), HandMat);

	// Center brushed-brass boss cap pinning both hands.
	CreateClockPart(TEXT("Clock_CenterCap"), ClockTowerRoot, SphereMesh,
		FVector(ClockDialCenterX + 16.0f, 0.0f, ClockDialCenterZ), FRotator::ZeroRotator,
		FVector(0.19f, 0.19f, 0.19f), BrassMat);

	UpdateClockHands();
}

void ACountyTownHall::ApplyClockTowerWorldTransform()
{
	if (ClockTowerRoot)
	{
		ClockTowerRoot->SetAbsolute(true, true, true);
		ClockTowerRoot->SetWorldLocationAndRotation(
			FVector(ClockTowerWorldX, ClockTowerWorldY, ClockTowerBaseZ),
			FRotator::ZeroRotator);
		ClockTowerRoot->SetWorldScale3D(FVector::OneVector);
	}
}

void ACountyTownHall::UpdateClockHands()
{
	float RawHours = ClockDefaultTimeHours;
	if (const UWorld* World = GetWorld())
	{
		if (const UCountyGraphicsDirectorSubsystem* Graphics = World->GetSubsystem<UCountyGraphicsDirectorSubsystem>())
		{
			RawHours = Graphics->GetTimeOfDayHours();
		}
		else
		{
			// Smooth live fallback (1 in-game minute per real second starting at 10:30 AM)
			RawHours = ClockDefaultTimeHours + static_cast<float>(World->GetTimeSeconds() / 60.0);
		}
	}

	float WrappedHours = FMath::Fmod(RawHours, 24.0f);
	if (WrappedHours < 0.0f)
	{
		WrappedHours += 24.0f;
	}
	DisplayedClockHours = WrappedHours;

	const float Hour12 = FMath::Fmod(WrappedHours, 12.0f);
	const float MinuteOfHour = FMath::Fmod(WrappedHours * 60.0f, 60.0f);

	// Viewer faces West (-X) looking at East (+X) dial: UP=+Z, RIGHT=-Y, LEFT=+Y.
	const float HourRad = (Hour12 / 12.0f) * UE_TWO_PI;
	const float MinuteRad = (MinuteOfHour / 60.0f) * UE_TWO_PI;

	if (ClockHourHandPivot)
	{
		const FVector HourUp(0.0f, -FMath::Sin(HourRad), FMath::Cos(HourRad));
		ClockHourHandPivot->SetRelativeRotation(FRotationMatrix::MakeFromXZ(FVector::ForwardVector, HourUp).Rotator());
	}
	if (ClockMinuteHandPivot)
	{
		const FVector MinuteUp(0.0f, -FMath::Sin(MinuteRad), FMath::Cos(MinuteRad));
		ClockMinuteHandPivot->SetRelativeRotation(FRotationMatrix::MakeFromXZ(FVector::ForwardVector, MinuteUp).Rotator());
	}
}

void ACountyTownHall::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyPortalWorldTransforms();
	ApplyClockTowerWorldTransform();
	UpdateClockHands();
}

void ACountyTownHall::BeginPlay()
{
	Super::BeginPlay();
	ApplyPortalWorldTransforms();
	ApplyClockTowerWorldTransform();
	UpdateClockHands();
	if (UCountyRadioBroadcastSubsystem* RadioSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>() : nullptr)
	{
		SetResidentRegisteredVisual(RadioSubsystem->IsResidentRegistered());
	}
}

void ACountyTownHall::SetForceDoorsOpen(const bool bForceOpen)
{
	bForceDoorsOpen = bForceOpen;
}

bool ACountyTownHall::ToggleManualDoorsOpen()
{
	bManualDoorsOpen = !bManualDoorsOpen;
	return bManualDoorsOpen;
}

bool ACountyTownHall::IsAnyDoorOpen() const
{
	return DoorOpenAlpha > 0.25f;
}

void ACountyTownHall::UpdateDoorPortalState(FSlidingDoorPortal& Portal, const bool bShouldOpen, const float DeltaSeconds)
{
	const float PrevAlpha = Portal.OpenAlpha;
	const float Target = bShouldOpen ? 1.0f : 0.0f;
	const float Speed = bShouldOpen ? DoorOpenInterpSpeed : DoorCloseInterpSpeed;
	Portal.OpenAlpha = FMath::FInterpTo(Portal.OpenAlpha, Target, DeltaSeconds, Speed);

	// Play door SFX once on clear open/close transitions.
	if (UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		if (bShouldOpen && !Portal.bWasOpening && PrevAlpha < 0.2f && DoorOpenSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, DoorOpenSound, Portal.WorldCenter + FVector(0.0f, 0.0f, 120.0f), 0.55f);
		}
		else if (!bShouldOpen && Portal.bWasOpening && PrevAlpha > 0.2f && DoorCloseSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, DoorCloseSound, Portal.WorldCenter + FVector(0.0f, 0.0f, 120.0f), 0.45f);
		}
	}
	if (!bShouldOpen && PrevAlpha > DoorSoundTriggerAlpha && Portal.OpenAlpha <= DoorSoundTriggerAlpha)
	{
		Portal.OpenAlpha = 0.0f;
	}
	Portal.bWasOpening = bShouldOpen;

	const float Slide = LeafSlideDistanceCm * Portal.OpenAlpha;
	const ECollisionEnabled::Type CollisionState = Portal.OpenAlpha > CollisionDisableAlpha
		? ECollisionEnabled::NoCollision
		: ECollisionEnabled::QueryAndPhysics;

	if (Portal.LeftLeafPivot)
	{
		Portal.LeftLeafPivot->SetRelativeLocation(FVector(0.0f, -LeafClosedCenterY - Slide, 0.0f));
	}
	if (Portal.RightLeafPivot)
	{
		Portal.RightLeafPivot->SetRelativeLocation(FVector(0.0f, LeafClosedCenterY + Slide, 0.0f));
	}
	if (Portal.LeftCollisionPanel)
	{
		Portal.LeftCollisionPanel->SetCollisionEnabled(CollisionState);
	}
	if (Portal.RightCollisionPanel)
	{
		Portal.RightCollisionPanel->SetCollisionEnabled(CollisionState);
	}
}

void ACountyTownHall::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	bool bPortalTriggered[NumDoorPortals] = { false, false, false };
	const bool bOverrideOpen = bForceDoorsOpen || bManualDoorsOpen;

	if (bOverrideOpen)
	{
		for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
		{
			bPortalTriggered[PortalIdx] = true;
		}
	}
	else if (UWorld* World = GetWorld())
	{
		const float TriggerDistSq = FMath::Square(DoorTriggerRadiusCm);
		for (TActorIterator<ACharacter> It(World); It; ++It)
		{
			if (!IsValid(*It) || It->IsHidden())
			{
				continue;
			}
			const FVector CharLoc = It->GetActorLocation();
			// Quick reject if character is on a completely different floor/height.
			if (FMath::Abs(CharLoc.Z - (DoorPortalFloorZ + 95.0f)) > 360.0f)
			{
				continue;
			}
			for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
			{
				if (!bPortalTriggered[PortalIdx]
					&& FVector::DistSquared2D(CharLoc, DoorPortals[PortalIdx].WorldCenter) <= TriggerDistSq)
				{
					bPortalTriggered[PortalIdx] = true;
				}
			}
		}
	}

	float MaxAlpha = 0.0f;
	for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
	{
		UpdateDoorPortalState(DoorPortals[PortalIdx], bPortalTriggered[PortalIdx], DeltaSeconds);
		MaxAlpha = FMath::Max(MaxAlpha, DoorPortals[PortalIdx].OpenAlpha);
	}
	DoorOpenAlpha = MaxAlpha;
	UpdateClockHands();
}

void ACountyTownHall::SetResidentRegisteredVisual(const bool bRegistered)
{
	bResidentRegistered = bRegistered;
	if (!ClerkSignText)
	{
		return;
	}
	if (bRegistered)
	{
		ClerkSignText->SetTextRenderColor(FColor(120, 245, 155, 255));
		ClerkSignText->SetText(FText::FromString(TEXT("RESIDENT REGISTERED\nWelcome to Enterprise County")));
	}
	else
	{
		ClerkSignText->SetTextRenderColor(FColor(250, 215, 110, 255));
		ClerkSignText->SetText(FText::FromString(TEXT("TOWN HALL RECEPTION\n[E] Register as Resident")));
	}
}

bool ACountyTownHall::IsInteractorAtDoorway(const AActor* Interactor) const
{
	if (!Interactor || Interactor == this)
	{
		return false;
	}
	const FVector InteractorLoc = Interactor->GetActorLocation();
	const float DistToDeskSq = FVector::DistSquared2D(InteractorLoc, GetActorLocation());
	if (DistToDeskSq <= FMath::Square(280.0f))
	{
		return false;
	}
	const float DoorInteractSq = FMath::Square(DoorManualInteractRadiusCm);
	for (int32 PortalIdx = 0; PortalIdx < NumDoorPortals; ++PortalIdx)
	{
		const float DistToPortalSq = FVector::DistSquared2D(InteractorLoc, DoorPortals[PortalIdx].WorldCenter);
		if (DistToPortalSq <= DoorInteractSq && DistToPortalSq < DistToDeskSq)
		{
			return true;
		}
	}
	return false;
}

FText ACountyTownHall::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	if (IsInteractorAtDoorway(Interactor))
	{
		return bManualDoorsOpen
			? NSLOCTEXT("CountyTownHall", "ReleaseDoorHold", "Close Town Hall Doors (Auto Mode)")
			: NSLOCTEXT("CountyTownHall", "OpenDoorsManual", "Open Town Hall Doors");
	}
	const UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
	if (Quests && Quests->IsAwaitingMayorGreeting())
	{
		return NSLOCTEXT("CountyTownHall", "MeetMayorAtReception", "Mayor Ward is waiting in her office.");
	}
	return bResidentRegistered
		? FText::FromString(TEXT("Town Hall · Registered Resident of Enterprise County"))
		: FText::FromString(TEXT("Register as a resident of Enterprise County"));
}

bool ACountyTownHall::Interact_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !GetWorld())
	{
		return false;
	}
	if (IsInteractorAtDoorway(Interactor))
	{
		ToggleManualDoorsOpen();
		return true;
	}
	if (const UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
		Quests && Quests->IsAwaitingMayorGreeting())
	{
		return false;
	}
	if (UCountyRadioBroadcastSubsystem* RadioSubsystem = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		RadioSubsystem->CompleteResidentRegistration(Interactor);
	}
	SetResidentRegisteredVisual(true);
	return true;
}
