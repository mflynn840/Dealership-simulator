// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBuildActors.h"

#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Construction/CountyBuildingDoor.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	UMaterialInterface* MakePartColor(UObject* Outer, const FName Name, const FLinearColor Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Mat = Base ? UMaterialInstanceDynamic::Create(Base, Outer, Name) : nullptr)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			return Mat;
		}
		return Base;
	}

	FLinearColor GetFinishBaseColor(const ECountyBuildFinishStyle Style)
	{
		switch (Style)
		{
		case ECountyBuildFinishStyle::RedBrick: return FLinearColor(0.45f, 0.16f, 0.12f, 1.0f);
		case ECountyBuildFinishStyle::NaturalCedar: return FLinearColor(0.44f, 0.27f, 0.14f, 1.0f);
		case ECountyBuildFinishStyle::IndustrialSteel: return FLinearColor(0.20f, 0.23f, 0.27f, 1.0f);
		case ECountyBuildFinishStyle::SlateConcrete: return FLinearColor(0.36f, 0.38f, 0.40f, 1.0f);
		case ECountyBuildFinishStyle::SageStorefront: return FLinearColor(0.22f, 0.39f, 0.35f, 1.0f);
		case ECountyBuildFinishStyle::ClassicPlaster:
		default: return FLinearColor(0.76f, 0.74f, 0.69f, 1.0f);
		}
	}
}

// ============================================================
// ACountyBuildPlot
// ============================================================
ACountyBuildPlot::ACountyBuildPlot()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("PlotRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("PlotInteractBox"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(120.0f, 120.0f, 120.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

	SignPost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignPost"));
	SignPost->SetupAttachment(Root);
	SignPost->SetStaticMesh(Cube);

	SignBoard = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SignBoard"));
	SignBoard->SetupAttachment(Root);
	SignBoard->SetStaticMesh(Cube);

	PlotSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PlotSignText"));
	PlotSignText->SetupAttachment(Root);
	PlotSignText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	PlotSignText->SetWorldSize(32.0f);

	DeliveryPad = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeliveryPad"));
	DeliveryPad->SetupAttachment(Root);
	DeliveryPad->SetStaticMesh(Cube);

	DeliveryBayRoof = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeliveryBayRoof"));
	DeliveryBayRoof->SetupAttachment(Root);
	DeliveryBayRoof->SetStaticMesh(Cube);

	DeliveryBayPillarL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeliveryBayPillarL"));
	DeliveryBayPillarL->SetupAttachment(Root);
	DeliveryBayPillarL->SetStaticMesh(Cube);

	DeliveryBayPillarR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeliveryBayPillarR"));
	DeliveryBayPillarR->SetupAttachment(Root);
	DeliveryBayPillarR->SetStaticMesh(Cube);

	StockCrateVisualA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StockCrateVisualA"));
	StockCrateVisualA->SetupAttachment(Root);
	StockCrateVisualA->SetStaticMesh(Cube);

	StockCrateVisualB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StockCrateVisualB"));
	StockCrateVisualB->SetupAttachment(Root);
	StockCrateVisualB->SetStaticMesh(Cube);
}

void ACountyBuildPlot::ConfigurePlot(
	const FString& InPlotId,
	const FString& InDisplayName,
	const FString& InZoneType,
	const FVector& InSizeCm,
	const FVector& InDeliveryZoneWorld,
	const int64 InPriceCents)
{
	PlotId = InPlotId;
	DisplayName = InDisplayName;
	ZoneType = InZoneType;
	SizeCm = InSizeCm;
	DeliveryZoneWorld = InDeliveryZoneWorld;
	PriceCents = InPriceCents;

	const FVector DelLocal = DeliveryZoneWorld - GetActorLocation();
	const FVector SignLocal = DelLocal + FVector(0.0f, -260.0f, 0.0f);
	InteractBox->SetRelativeLocation(SignLocal + FVector(0.0f, 0.0f, 110.0f));

	SignPost->SetRelativeLocation(SignLocal + FVector(0.0f, 0.0f, 110.0f));
	SignPost->SetRelativeScale3D(FVector(0.14f, 0.14f, 2.2f));
	SignPost->SetMaterial(0, MakePartColor(SignPost, TEXT("PlotSignPost"), FLinearColor(0.20f, 0.22f, 0.25f, 1.0f)));

	SignBoard->SetRelativeLocation(SignLocal + FVector(0.0f, 0.0f, 200.0f));
	SignBoard->SetRelativeScale3D(FVector(0.10f, 2.30f, 0.90f));
	SignBoard->SetMaterial(0, MakePartColor(SignBoard, TEXT("PlotSignBoard"), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f)));

	PlotSignText->SetRelativeLocation(SignLocal + FVector(12.0f, 0.0f, 200.0f));
	PlotSignText->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));

	DeliveryPad->SetRelativeLocation(DelLocal + FVector(0.0f, 0.0f, 3.0f));
	DeliveryPad->SetRelativeScale3D(FVector(4.4f, 3.8f, 0.08f));
	DeliveryPad->SetMaterial(0, MakePartColor(DeliveryPad, TEXT("DeliveryPadMat"), FLinearColor(0.32f, 0.28f, 0.18f, 1.0f)));

	DeliveryBayPillarL->SetRelativeLocation(DelLocal + FVector(-190.0f, -165.0f, 175.0f));
	DeliveryBayPillarL->SetRelativeScale3D(FVector(0.22f, 0.22f, 3.5f));
	DeliveryBayPillarL->SetMaterial(0, MakePartColor(DeliveryBayPillarL, TEXT("BaySteelL"), FLinearColor(0.92f, 0.45f, 0.08f, 1.0f)));

	DeliveryBayPillarR->SetRelativeLocation(DelLocal + FVector(190.0f, -165.0f, 175.0f));
	DeliveryBayPillarR->SetRelativeScale3D(FVector(0.22f, 0.22f, 3.5f));
	DeliveryBayPillarR->SetMaterial(0, MakePartColor(DeliveryBayPillarR, TEXT("BaySteelR"), FLinearColor(0.92f, 0.45f, 0.08f, 1.0f)));

	DeliveryBayRoof->SetRelativeLocation(DelLocal + FVector(0.0f, 0.0f, 355.0f));
	DeliveryBayRoof->SetRelativeScale3D(FVector(4.6f, 4.1f, 0.20f));
	DeliveryBayRoof->SetMaterial(0, MakePartColor(DeliveryBayRoof, TEXT("BayRoofMat"), FLinearColor(0.88f, 0.40f, 0.06f, 1.0f)));

	StockCrateVisualA->SetRelativeLocation(DelLocal + FVector(-95.0f, 70.0f, 52.0f));
	StockCrateVisualA->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.90f));
	StockCrateVisualA->SetMaterial(0, MakePartColor(StockCrateVisualA, TEXT("CrateMatA"), FLinearColor(0.54f, 0.36f, 0.16f, 1.0f)));

	StockCrateVisualB->SetRelativeLocation(DelLocal + FVector(85.0f, 80.0f, 45.0f));
	StockCrateVisualB->SetRelativeScale3D(FVector(1.10f, 0.85f, 0.75f));
	StockCrateVisualB->SetMaterial(0, MakePartColor(StockCrateVisualB, TEXT("CrateMatB"), FLinearColor(0.45f, 0.48f, 0.50f, 1.0f)));

	// 4 crisp corner perimeter posts
	for (UStaticMeshComponent* M : BoundaryMarkers)
	{
		if (M)
		{
			M->DestroyComponent();
		}
	}
	BoundaryMarkers.Reset();

	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		const float HX = SizeCm.X * 0.5f;
		const float HY = SizeCm.Y * 0.5f;
		const FVector Corners[4] = {
			FVector(-HX, -HY, 65.0f), FVector(HX, -HY, 65.0f),
			FVector(-HX, HY, 65.0f), FVector(HX, HY, 65.0f)
		};
		for (int32 i = 0; i < 4; ++i)
		{
			UStaticMeshComponent* Post = NewObject<UStaticMeshComponent>(this);
			Post->SetupAttachment(Root);
			Post->RegisterComponent();
			Post->SetStaticMesh(Cube);
			Post->SetRelativeLocation(Corners[i]);
			Post->SetRelativeScale3D(FVector(0.22f, 0.22f, 1.30f));
			Post->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			BoundaryMarkers.Add(Post);
		}
	}
}

void ACountyBuildPlot::RefreshVisualState(
	const bool bOwned,
	const bool bDeliveryBayUpgraded,
	const FCountyMaterialCost& Stock,
	const int32 MachineCount)
{
	bIsOwned = bOwned;
	bBayUpgraded = bDeliveryBayUpgraded;

	const FLinearColor PostCol = bIsOwned
		? FLinearColor(0.15f, 0.82f, 0.35f, 1.0f)
		: FLinearColor(0.95f, 0.55f, 0.10f, 1.0f);
	for (UStaticMeshComponent* Post : BoundaryMarkers)
	{
		if (Post)
		{
			Post->SetMaterial(0, MakePartColor(Post, TEXT("CornerPostMat"), PostCol));
		}
	}

	DeliveryBayRoof->SetVisibility(bBayUpgraded);
	DeliveryBayRoof->SetCollisionEnabled(bBayUpgraded ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	DeliveryBayPillarL->SetVisibility(bBayUpgraded);
	DeliveryBayPillarR->SetVisibility(bBayUpgraded);
	DeliveryBayPillarL->SetCollisionEnabled(bBayUpgraded ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	DeliveryBayPillarR->SetCollisionEnabled(bBayUpgraded ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);

	const int32 Units = Stock.TotalUnits() + MachineCount;
	StockCrateVisualA->SetVisibility(Units > 0);
	StockCrateVisualB->SetVisibility(Units >= 12);

	if (PlotSignText)
	{
		if (!bIsOwned)
		{
			PlotSignText->SetTextRenderColor(FColor(255, 196, 64));
			PlotSignText->SetText(FText::FromString(FString::Printf(
				TEXT("%s (%s)\nFOR SALE: $%lld  |  Press [E] or Phone [P]"),
				*DisplayName, *ZoneType, PriceCents / 100)));
		}
		else
		{
			PlotSignText->SetTextRenderColor(FColor(95, 240, 145));
			PlotSignText->SetText(FText::FromString(FString::Printf(
				TEXT("%s  [OWNED · %s]\nStock:%d  |  %s\n[B] Build  |  [P] Order BuildMart"),
				*DisplayName, *ZoneType, Units,
				bBayUpgraded ? TEXT("Covered Delivery Bay READY") : TEXT("[E] Upgrade Delivery Bay ($5,000)"))));
		}
	}
}

FText ACountyBuildPlot::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (!bIsOwned)
	{
		return FText::FromString(FString::Printf(TEXT("E  Buy %s for $%lld"), *DisplayName, PriceCents / 100));
	}
	if (!bBayUpgraded)
	{
		return FText::FromString(FString::Printf(TEXT("E  Upgrade %s Delivery Bay ($5,000)"), *DisplayName));
	}
	return FText::FromString(FString::Printf(TEXT("%s Delivery Bay Active · Use [B] Build / [P] BuildMart"), *DisplayName));
}

bool ACountyBuildPlot::Interact_Implementation(AActor* /*Interactor*/)
{
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (!Sys)
	{
		return false;
	}
	if (!bIsOwned)
	{
		return Sys->PurchasePlot(PlotId);
	}
	if (!bBayUpgraded)
	{
		return Sys->UpgradeDeliveryBay(PlotId);
	}
	return true;
}

// ============================================================
// ACountyBuildModuleActor
// ============================================================
ACountyBuildModuleActor::ACountyBuildModuleActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("ModuleRoot"));
	SetRootComponent(Root);
}

void ACountyBuildModuleActor::Destroyed()
{
	if (IsValid(SpawnedDoor))
	{
		SpawnedDoor->Destroy();
		SpawnedDoor = nullptr;
	}
	Super::Destroyed();
}

void ACountyBuildModuleActor::ClearParts()
{
	for (UStaticMeshComponent* Comp : Parts)
	{
		if (Comp)
		{
			Comp->DestroyComponent();
		}
	}
	Parts.Reset();
	if (IsValid(SpawnedDoor))
	{
		SpawnedDoor->Destroy();
		SpawnedDoor = nullptr;
	}
}

UStaticMeshComponent* ACountyBuildModuleActor::AddPart(
	const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale,
	const FLinearColor& Color, const bool bEnableCollision)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (Cube)
	{
		Comp->SetStaticMesh(Cube);
	}
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionProfileName((!bGhostMode && bEnableCollision) ? TEXT("BlockAll") : TEXT("NoCollision"));
	Comp->SetCastShadow(!bGhostMode);
	Comp->SetMaterial(0, MakePartColor(Comp, TEXT("ModuleMat"), Color));
	Parts.Add(Comp);
	return Comp;
}

void ACountyBuildModuleActor::BuildGeometry(
	const FString& InModuleId,
	const FString& InPlotId,
	const int32 InGridX,
	const int32 InGridY,
	const int32 InFloorLevel,
	const ECountyBuildPieceKind InKind,
	const int32 InRotationDeg,
	const ECountyBuildFinishStyle InFinish,
	const bool bIsGhostPreview,
	const bool bGhostValid)
{
	ClearParts();
	ModuleId = InModuleId;
	PlotId = InPlotId;
	GridX = InGridX;
	GridY = InGridY;
	FloorLevel = InFloorLevel;
	PieceKind = InKind;
	RotationDeg = InRotationDeg;
	FinishStyle = InFinish;
	bGhostMode = bIsGhostPreview;

	const FLinearColor BaseCol = bGhostMode
		? (bGhostValid ? FLinearColor(0.15f, 0.95f, 0.35f, 1.0f) : FLinearColor(0.95f, 0.20f, 0.15f, 1.0f))
		: GetFinishBaseColor(FinishStyle);
	const FLinearColor WoodCol = bGhostMode ? BaseCol : FLinearColor(0.62f, 0.44f, 0.22f, 1.0f);
	const FLinearColor TrimCol = bGhostMode ? BaseCol : FLinearColor(0.16f, 0.18f, 0.21f, 1.0f);
	const FLinearColor ConcreteCol = bGhostMode ? BaseCol : FLinearColor(0.42f, 0.44f, 0.45f, 1.0f);

	switch (PieceKind)
	{
	case ECountyBuildPieceKind::Foundation:
		AddPart(FVector(0.0f, 0.0f, 15.0f), FRotator::ZeroRotator, FVector(2.0f, 2.0f, 0.30f), ConcreteCol);
		AddPart(FVector(0.0f, 0.0f, 2.0f), FRotator::ZeroRotator, FVector(2.08f, 2.08f, 0.08f), TrimCol);
		break;

	case ECountyBuildPieceKind::Floor:
		AddPart(FVector(0.0f, 0.0f, 6.0f), FRotator::ZeroRotator, FVector(2.0f, 2.0f, 0.12f), WoodCol);
		break;

	case ECountyBuildPieceKind::WoodFrame:
		// Detailed 2x4 carpentry framing along South-North local Y=200cm edge: sill plate, top header, 4 studs + diagonal brace
		AddPart(FVector(0.0f, 0.0f, 5.0f), FRotator::ZeroRotator, FVector(0.14f, 2.0f, 0.10f), WoodCol);
		AddPart(FVector(0.0f, 0.0f, 295.0f), FRotator::ZeroRotator, FVector(0.14f, 2.0f, 0.10f), WoodCol);
		for (const float Sy : {-94.0f, -32.0f, 32.0f, 94.0f})
		{
			AddPart(FVector(0.0f, Sy, 150.0f), FRotator::ZeroRotator, FVector(0.12f, 0.10f, 2.86f), WoodCol);
		}
		AddPart(FVector(0.0f, 0.0f, 150.0f), FRotator(0.0f, 0.0f, 34.0f), FVector(0.10f, 2.30f, 0.09f), WoodCol, false);
		break;

	case ECountyBuildPieceKind::Wall:
		AddPart(FVector(0.0f, 0.0f, 150.0f), FRotator::ZeroRotator, FVector(0.18f, 2.0f, 3.0f), BaseCol);
		AddPart(FVector(0.0f, 0.0f, 9.0f), FRotator::ZeroRotator, FVector(0.22f, 2.02f, 0.18f), TrimCol);
		AddPart(FVector(0.0f, 0.0f, 294.0f), FRotator::ZeroRotator, FVector(0.22f, 2.02f, 0.12f), TrimCol);
		break;

	case ECountyBuildPieceKind::HalfWall:
		AddPart(FVector(0.0f, 0.0f, 75.0f), FRotator::ZeroRotator, FVector(0.18f, 2.0f, 1.50f), BaseCol);
		AddPart(FVector(0.0f, 0.0f, 150.0f), FRotator::ZeroRotator, FVector(0.24f, 2.02f, 0.10f), WoodCol);
		break;

	case ECountyBuildPieceKind::Roof:
		AddPart(FVector(0.0f, 0.0f, 308.0f), FRotator::ZeroRotator, FVector(2.08f, 2.08f, 0.16f), TrimCol);
		break;

	case ECountyBuildPieceKind::SlopedRoof:
		AddPart(FVector(0.0f, 0.0f, 345.0f), FRotator(24.0f, 0.0f, 0.0f), FVector(2.35f, 2.08f, 0.16f), BaseCol);
		break;

	case ECountyBuildPieceKind::DoorFrame:
		// Left jamb, right jamb, top lintel leaving open 112x226cm doorway in center
		AddPart(FVector(0.0f, -78.0f, 150.0f), FRotator::ZeroRotator, FVector(0.20f, 0.44f, 3.0f), BaseCol);
		AddPart(FVector(0.0f,  78.0f, 150.0f), FRotator::ZeroRotator, FVector(0.20f, 0.44f, 3.0f), BaseCol);
		AddPart(FVector(0.0f, 0.0f, 263.0f), FRotator::ZeroRotator, FVector(0.20f, 1.12f, 0.74f), BaseCol);
		if (!bGhostMode && GetWorld())
		{
			FActorSpawnParameters SP;
			SP.Owner = this;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnedDoor = GetWorld()->SpawnActor<ACountyBuildingDoor>(ACountyBuildingDoor::StaticClass(), GetActorLocation(), GetActorRotation(), SP);
			if (SpawnedDoor)
			{
				SpawnedDoor->ConfigureDoor(108.0f, 224.0f, false, false);
			}
		}
		break;

	case ECountyBuildPieceKind::WindowWall:
		AddPart(FVector(0.0f, 0.0f, 52.0f), FRotator::ZeroRotator, FVector(0.18f, 2.0f, 1.04f), BaseCol);
		AddPart(FVector(0.0f, 0.0f, 260.0f), FRotator::ZeroRotator, FVector(0.18f, 2.0f, 0.80f), BaseCol);
		AddPart(FVector(0.0f, -76.0f, 162.0f), FRotator::ZeroRotator, FVector(0.18f, 0.48f, 1.16f), BaseCol);
		AddPart(FVector(0.0f,  76.0f, 162.0f), FRotator::ZeroRotator, FVector(0.18f, 0.48f, 1.16f), BaseCol);
		AddPart(FVector(0.0f, 0.0f, 162.0f), FRotator::ZeroRotator, FVector(0.06f, 1.02f, 1.14f),
			bGhostMode ? BaseCol : FLinearColor(0.35f, 0.65f, 0.85f, 1.0f), false);
		break;

	case ECountyBuildPieceKind::Column:
		AddPart(FVector(0.0f, 0.0f, 150.0f), FRotator::ZeroRotator, FVector(0.28f, 0.28f, 3.0f), TrimCol);
		AddPart(FVector(0.0f, 0.0f, 6.0f), FRotator::ZeroRotator, FVector(0.46f, 0.46f, 0.12f), ConcreteCol);
		break;

	case ECountyBuildPieceKind::Stairs:
		// 8 walkable ascending steps connecting 0cm to 300cm across 360cm run
		for (int32 s = 0; s < 8; ++s)
		{
			const float SX = -75.0f + s * 42.0f;
			const float SZ = 18.0f + s * 37.5f;
			AddPart(FVector(SX, 0.0f, SZ), FRotator::ZeroRotator, FVector(0.48f, 1.90f, 0.24f), WoodCol);
		}
		break;

	case ECountyBuildPieceKind::Fence:
		AddPart(FVector(0.0f, -92.0f, 60.0f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 1.20f), WoodCol);
		AddPart(FVector(0.0f,  92.0f, 60.0f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 1.20f), WoodCol);
		AddPart(FVector(0.0f, 0.0f, 95.0f), FRotator::ZeroRotator, FVector(0.08f, 2.0f, 0.14f), WoodCol);
		AddPart(FVector(0.0f, 0.0f, 45.0f), FRotator::ZeroRotator, FVector(0.08f, 2.0f, 0.14f), WoodCol);
		break;
	}
}

void ACountyBuildModuleActor::SetGhostValidity(const bool bValid)
{
	const FLinearColor Col = bValid ? FLinearColor(0.15f, 0.95f, 0.35f, 1.0f) : FLinearColor(0.95f, 0.20f, 0.15f, 1.0f);
	for (UStaticMeshComponent* Comp : Parts)
	{
		if (Comp)
		{
			Comp->SetMaterial(0, MakePartColor(Comp, TEXT("GhostValidMat"), Col));
		}
	}
}

FText ACountyBuildModuleActor::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (PieceKind == ECountyBuildPieceKind::WoodFrame)
	{
		return FText::FromString(TEXT("E  Finish Framing into Solid Wall (Uses 1 Cladding)"));
	}
	return FText::FromString(TEXT("E  Customize Wall/Module Finish Style"));
}

bool ACountyBuildModuleActor::Interact_Implementation(AActor* /*Interactor*/)
{
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	return Sys ? Sys->UpgradeOrCustomizeModule(this) : false;
}

// ============================================================
// ACountyPlacedMachine
// ============================================================
ACountyPlacedMachine::ACountyPlacedMachine()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("MachineRoot"));
	SetRootComponent(Root);

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MachineStatus"));
	StatusText->SetupAttachment(Root);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 170.0f));
	StatusText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	StatusText->SetWorldSize(22.0f);
}

int64 ACountyPlacedMachine::GetMachinePriceCents(const ECountyMachineKind Kind)
{
	switch (Kind)
	{
	case ECountyMachineKind::UtilityPanel: return 30000;
	case ECountyMachineKind::WaterNode: return 25000;
	case ECountyMachineKind::StorageRack: return 12000;
	case ECountyMachineKind::PosTerminal: return 25000;
	case ECountyMachineKind::Workbench: return 25000;
	case ECountyMachineKind::LumberCutter: return 80000;
	case ECountyMachineKind::GoodsPacker: return 45000;
	case ECountyMachineKind::KitchenStation: return 50000;
	case ECountyMachineKind::BotanicalPlanter: return 120000;
	case ECountyMachineKind::SynthesisStation: return 240000;
	case ECountyMachineKind::CuringRack: return 65000;
	case ECountyMachineKind::AirScrubber: return 90000;
	case ECountyMachineKind::FuelPump: return 110000;
	case ECountyMachineKind::RepairLift: return 150000;
	case ECountyMachineKind::WasherDryer: return 55000;
	case ECountyMachineKind::ArcadeCabinet: return 85000;
	case ECountyMachineKind::ClinicExamBed: return 95000;
	case ECountyMachineKind::WarehouseRack: return 40000;
	default: return 25000;
	}
}

FString ACountyPlacedMachine::GetMachineDisplayName(const ECountyMachineKind Kind)
{
	switch (Kind)
	{
	case ECountyMachineKind::UtilityPanel: return TEXT("Utility Power Panel");
	case ECountyMachineKind::WaterNode: return TEXT("Water Utility Node");
	case ECountyMachineKind::StorageRack: return TEXT("Industrial Storage Rack");
	case ECountyMachineKind::PosTerminal: return TEXT("POS / Business Terminal");
	case ECountyMachineKind::Workbench: return TEXT("Assembly Workbench");
	case ECountyMachineKind::LumberCutter: return TEXT("Automated Lumber Cutter");
	case ECountyMachineKind::GoodsPacker: return TEXT("Packaging Conveyor Unit");
	case ECountyMachineKind::KitchenStation: return TEXT("Commercial Kitchen Station");
	case ECountyMachineKind::BotanicalPlanter: return TEXT("Hydroponic Grow Rack");
	case ECountyMachineKind::SynthesisStation: return TEXT("Processing Vat Bench");
	case ECountyMachineKind::CuringRack: return TEXT("Curing & Drying Cabinet");
	case ECountyMachineKind::AirScrubber: return TEXT("Carbon Air Scrubber");
	case ECountyMachineKind::FuelPump: return TEXT("Automated Fuel Dispenser");
	case ECountyMachineKind::RepairLift: return TEXT("Hydraulic Vehicle Lift");
	case ECountyMachineKind::WasherDryer: return TEXT("Commercial Washer-Dryer");
	case ECountyMachineKind::ArcadeCabinet: return TEXT("Enterprise Arcade Cabinet");
	case ECountyMachineKind::ClinicExamBed: return TEXT("Clinic Triage & Exam Bed");
	case ECountyMachineKind::WarehouseRack: return TEXT("Pallet Distribution Rack");
	default: return TEXT("Machine");
	}
}

int32 ACountyPlacedMachine::GetMachinePowerDraw(const ECountyMachineKind Kind)
{
	switch (Kind)
	{
	case ECountyMachineKind::UtilityPanel: return -20; // supplies 20 power!
	case ECountyMachineKind::LumberCutter:
	case ECountyMachineKind::KitchenStation:
	case ECountyMachineKind::SynthesisStation:
	case ECountyMachineKind::AirScrubber:
	case ECountyMachineKind::RepairLift:
	case ECountyMachineKind::WasherDryer: return 2;
	case ECountyMachineKind::GoodsPacker:
	case ECountyMachineKind::PosTerminal:
	case ECountyMachineKind::BotanicalPlanter:
	case ECountyMachineKind::FuelPump:
	case ECountyMachineKind::ArcadeCabinet:
	case ECountyMachineKind::ClinicExamBed: return 1;
	default: return 0;
	}
}

int32 ACountyPlacedMachine::GetMachineWaterDraw(const ECountyMachineKind Kind)
{
	switch (Kind)
	{
	case ECountyMachineKind::WaterNode: return -20; // supplies 20 water!
	case ECountyMachineKind::KitchenStation:
	case ECountyMachineKind::BotanicalPlanter:
	case ECountyMachineKind::SynthesisStation:
	case ECountyMachineKind::WasherDryer:
	case ECountyMachineKind::ClinicExamBed: return 1;
	default: return 0;
	}
}

int64 ACountyPlacedMachine::GetBatchPayoutCents(const ECountyMachineKind Kind)
{
	switch (Kind)
	{
	case ECountyMachineKind::Workbench: return 35000;        // $350 furniture batch
	case ECountyMachineKind::LumberCutter: return 22000;     // $220 cut board batch
	case ECountyMachineKind::GoodsPacker: return 28000;      // $280 packed goods
	case ECountyMachineKind::KitchenStation: return 18000;   // $180 catering trays
	case ECountyMachineKind::BotanicalPlanter: return 45000; // $450 crop batch token
	case ECountyMachineKind::SynthesisStation: return 95000; // $950 synth batch token
	case ECountyMachineKind::CuringRack: return 55000;       // $550 cured batch bonus
	default: return 0;
	}
}

UStaticMeshComponent* ACountyPlacedMachine::AddPart(
	const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale,
	const FLinearColor& Color, const bool bEnableCollision, const bool bIsCylinder)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
		bIsCylinder ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionProfileName((!bGhostMode && bEnableCollision) ? TEXT("BlockAll") : TEXT("NoCollision"));
	Comp->SetCastShadow(!bGhostMode);
	Comp->SetMaterial(0, MakePartColor(Comp, TEXT("MachMat"), Color));
	Parts.Add(Comp);
	return Comp;
}

void ACountyPlacedMachine::ConfigureMachine(
	const FString& InPlotId, const ECountyMachineKind InKind, const bool bAsGhost, const bool bGhostValid)
{
	for (UStaticMeshComponent* P : Parts)
	{
		if (P) P->DestroyComponent();
	}
	Parts.Reset();
	IndicatorLed = nullptr;

	PlotId = InPlotId;
	MachineKind = InKind;
	bGhostMode = bAsGhost;
	if (HasAuthority() && !bGhostMode && !PersistentMachineId.IsValid())
	{
		PersistentMachineId = FGuid::NewGuid();
	}
	CycleDuration = (InKind == ECountyMachineKind::SynthesisStation) ? 16.0f : 12.0f;

	const FLinearColor G = bGhostValid ? FLinearColor(0.15f, 0.95f, 0.35f, 1.0f) : FLinearColor(0.95f, 0.20f, 0.15f, 1.0f);
	auto C = [&](const FLinearColor Norm) { return bGhostMode ? G : Norm; };

	switch (MachineKind)
	{
	case ECountyMachineKind::UtilityPanel:
		AddPart(FVector(0.0f, 0.0f, 80.0f), FRotator::ZeroRotator, FVector(0.45f, 0.85f, 1.60f), C(FLinearColor(0.22f, 0.27f, 0.32f, 1.0f)));
		IndicatorLed = AddPart(FVector(24.0f, 0.0f, 130.0f), FRotator::ZeroRotator, FVector(0.05f, 0.35f, 0.12f), C(FLinearColor(0.10f, 0.95f, 0.35f, 1.0f)), false);
		break;

	case ECountyMachineKind::WaterNode:
		AddPart(FVector(0.0f, 0.0f, 65.0f), FRotator::ZeroRotator, FVector(0.85f, 0.85f, 1.30f), C(FLinearColor(0.16f, 0.45f, 0.72f, 1.0f)), true, true);
		IndicatorLed = AddPart(FVector(0.0f, 0.0f, 138.0f), FRotator::ZeroRotator, FVector(0.22f, 0.22f, 0.12f), C(FLinearColor(0.15f, 0.80f, 1.0f, 1.0f)), false);
		break;

	case ECountyMachineKind::BotanicalPlanter:
		// Hydroponic tray + green foliage blocks + overhead magenta LED grow bar!
		AddPart(FVector(0.0f, 0.0f, 38.0f), FRotator::ZeroRotator, FVector(1.80f, 0.95f, 0.42f), C(FLinearColor(0.18f, 0.20f, 0.22f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 70.0f), FRotator::ZeroRotator, FVector(1.62f, 0.76f, 0.34f), C(FLinearColor(0.14f, 0.48f, 0.16f, 1.0f)));
		AddPart(FVector(-82.0f, 0.0f, 88.0f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 1.70f), C(FLinearColor(0.28f, 0.30f, 0.34f, 1.0f)));
		AddPart(FVector( 82.0f, 0.0f, 88.0f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 1.70f), C(FLinearColor(0.28f, 0.30f, 0.34f, 1.0f)));
		IndicatorLed = AddPart(FVector(0.0f, 0.0f, 170.0f), FRotator::ZeroRotator, FVector(1.68f, 0.36f, 0.10f), C(FLinearColor(0.88f, 0.22f, 0.95f, 1.0f)), false);
		break;

	case ECountyMachineKind::SynthesisStation:
		// Stainless steel table + dual glass reactor cylinders + digital condenser rack
		AddPart(FVector(0.0f, 0.0f, 45.0f), FRotator::ZeroRotator, FVector(1.85f, 0.95f, 0.90f), C(FLinearColor(0.38f, 0.41f, 0.45f, 1.0f)));
		AddPart(FVector(-45.0f, 0.0f, 128.0f), FRotator::ZeroRotator, FVector(0.45f, 0.45f, 0.85f), C(FLinearColor(0.20f, 0.75f, 0.95f, 1.0f)), true, true);
		AddPart(FVector( 35.0f, 0.0f, 122.0f), FRotator::ZeroRotator, FVector(0.40f, 0.40f, 0.72f), C(FLinearColor(0.25f, 0.92f, 0.72f, 1.0f)), true, true);
		IndicatorLed = AddPart(FVector(0.0f, 42.0f, 102.0f), FRotator::ZeroRotator, FVector(0.40f, 0.08f, 0.22f), C(FLinearColor(0.20f, 0.75f, 1.0f, 1.0f)), false);
		break;

	case ECountyMachineKind::CuringRack:
		AddPart(FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, FVector(1.65f, 0.85f, 1.84f), C(FLinearColor(0.40f, 0.28f, 0.16f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 118.0f), FRotator::ZeroRotator, FVector(1.50f, 0.72f, 0.18f), C(FLinearColor(0.25f, 0.55f, 0.22f, 1.0f)));
		IndicatorLed = AddPart(FVector(0.0f, 44.0f, 165.0f), FRotator::ZeroRotator, FVector(0.32f, 0.06f, 0.10f), C(FLinearColor(0.95f, 0.75f, 0.20f, 1.0f)), false);
		break;

	case ECountyMachineKind::AirScrubber:
		AddPart(FVector(0.0f, 0.0f, 65.0f), FRotator::ZeroRotator, FVector(1.10f, 0.95f, 1.30f), C(FLinearColor(0.18f, 0.22f, 0.25f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 155.0f), FRotator::ZeroRotator, FVector(0.55f, 0.55f, 0.70f), C(FLinearColor(0.50f, 0.54f, 0.58f, 1.0f)), true, true);
		IndicatorLed = AddPart(FVector(56.0f, 0.0f, 95.0f), FRotator::ZeroRotator, FVector(0.06f, 0.30f, 0.12f), C(FLinearColor(0.25f, 0.90f, 0.60f, 1.0f)), false);
		break;

	case ECountyMachineKind::LumberCutter:
		AddPart(FVector(0.0f, 0.0f, 45.0f), FRotator::ZeroRotator, FVector(1.80f, 1.40f, 0.90f), C(FLinearColor(0.85f, 0.38f, 0.08f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 110.0f), FRotator::ZeroRotator, FVector(0.75f, 0.12f, 0.75f), C(FLinearColor(0.70f, 0.74f, 0.78f, 1.0f)), true, true);
		IndicatorLed = AddPart(FVector(88.0f, 0.0f, 75.0f), FRotator::ZeroRotator, FVector(0.08f, 0.28f, 0.12f), C(FLinearColor(0.95f, 0.68f, 0.15f, 1.0f)), false);
		break;

	case ECountyMachineKind::FuelPump:
		AddPart(FVector(0.0f, 0.0f, 70.0f), FRotator::ZeroRotator, FVector(0.85f, 0.55f, 1.40f), C(FLinearColor(0.82f, 0.16f, 0.14f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 155.0f), FRotator::ZeroRotator, FVector(0.95f, 0.62f, 0.22f), C(FLinearColor(0.92f, 0.92f, 0.94f, 1.0f)));
		IndicatorLed = AddPart(FVector(44.0f, 0.0f, 115.0f), FRotator::ZeroRotator, FVector(0.05f, 0.38f, 0.22f), C(FLinearColor(0.20f, 0.95f, 0.50f, 1.0f)), false);
		break;

	case ECountyMachineKind::RepairLift:
		AddPart(FVector(-100.0f, 0.0f, 115.0f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 2.30f), C(FLinearColor(0.14f, 0.42f, 0.78f, 1.0f)));
		AddPart(FVector( 100.0f, 0.0f, 115.0f), FRotator::ZeroRotator, FVector(0.30f, 0.30f, 2.30f), C(FLinearColor(0.14f, 0.42f, 0.78f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 18.0f), FRotator::ZeroRotator, FVector(2.20f, 1.60f, 0.16f), C(FLinearColor(0.24f, 0.26f, 0.30f, 1.0f)));
		IndicatorLed = AddPart(FVector(-100.0f, 18.0f, 165.0f), FRotator::ZeroRotator, FVector(0.12f, 0.08f, 0.16f), C(FLinearColor(0.95f, 0.72f, 0.15f, 1.0f)), false);
		break;

	case ECountyMachineKind::WasherDryer:
		AddPart(FVector(0.0f, 0.0f, 55.0f), FRotator::ZeroRotator, FVector(0.95f, 0.90f, 1.10f), C(FLinearColor(0.90f, 0.92f, 0.95f, 1.0f)));
		AddPart(FVector(48.0f, 0.0f, 56.0f), FRotator(90.0f, 0.0f, 0.0f), FVector(0.45f, 0.45f, 0.08f), C(FLinearColor(0.22f, 0.65f, 0.88f, 1.0f)), false, true);
		IndicatorLed = AddPart(FVector(46.0f, 22.0f, 98.0f), FRotator::ZeroRotator, FVector(0.05f, 0.18f, 0.10f), C(FLinearColor(0.20f, 0.90f, 0.95f, 1.0f)), false);
		break;

	case ECountyMachineKind::ArcadeCabinet:
		AddPart(FVector(0.0f, 0.0f, 82.0f), FRotator::ZeroRotator, FVector(0.78f, 0.72f, 1.64f), C(FLinearColor(0.20f, 0.12f, 0.42f, 1.0f)));
		IndicatorLed = AddPart(FVector(36.0f, 0.0f, 118.0f), FRotator(-14.0f, 0.0f, 0.0f), FVector(0.06f, 0.56f, 0.42f), C(FLinearColor(0.18f, 0.88f, 1.0f, 1.0f)), false);
		break;

	case ECountyMachineKind::ClinicExamBed:
		AddPart(FVector(0.0f, 0.0f, 40.0f), FRotator::ZeroRotator, FVector(1.85f, 0.85f, 0.24f), C(FLinearColor(0.92f, 0.95f, 0.98f, 1.0f)));
		AddPart(FVector(-65.0f, 0.0f, 20.0f), FRotator::ZeroRotator, FVector(0.16f, 0.65f, 0.40f), C(FLinearColor(0.55f, 0.60f, 0.65f, 1.0f)));
		AddPart(FVector( 65.0f, 0.0f, 20.0f), FRotator::ZeroRotator, FVector(0.16f, 0.65f, 0.40f), C(FLinearColor(0.55f, 0.60f, 0.65f, 1.0f)));
		IndicatorLed = AddPart(FVector(-82.0f, 0.0f, 64.0f), FRotator::ZeroRotator, FVector(0.12f, 0.50f, 0.14f), C(FLinearColor(0.20f, 0.92f, 0.68f, 1.0f)), false);
		break;

	case ECountyMachineKind::WarehouseRack:
		AddPart(FVector(0.0f, 0.0f, 95.0f), FRotator::ZeroRotator, FVector(1.80f, 0.85f, 1.90f), C(FLinearColor(0.18f, 0.42f, 0.62f, 1.0f)));
		AddPart(FVector(0.0f, 0.0f, 55.0f), FRotator::ZeroRotator, FVector(1.40f, 0.72f, 0.42f), C(FLinearColor(0.68f, 0.48f, 0.24f, 1.0f)));
		IndicatorLed = AddPart(FVector(0.0f, 44.0f, 175.0f), FRotator::ZeroRotator, FVector(0.45f, 0.06f, 0.12f), C(FLinearColor(0.95f, 0.78f, 0.22f, 1.0f)), false);
		break;

	case ECountyMachineKind::GoodsPacker:
	case ECountyMachineKind::KitchenStation:
	case ECountyMachineKind::PosTerminal:
	case ECountyMachineKind::StorageRack:
	case ECountyMachineKind::Workbench:
	default:
		AddPart(FVector(0.0f, 0.0f, 48.0f), FRotator::ZeroRotator, FVector(1.70f, 0.90f, 0.96f),
			C(InKind == ECountyMachineKind::PosTerminal ? FLinearColor(0.14f, 0.28f, 0.45f, 1.0f) : FLinearColor(0.45f, 0.32f, 0.18f, 1.0f)));
		IndicatorLed = AddPart(FVector(0.0f, 45.0f, 92.0f), FRotator::ZeroRotator, FVector(0.32f, 0.08f, 0.14f), C(FLinearColor(0.25f, 0.80f, 1.0f, 1.0f)), false);
		break;
	}

	if (bGhostMode)
	{
		StatusText->SetVisibility(false);
	}
	else
	{
		StatusText->SetVisibility(true);
		UpdateStatusDisplay();
	}
}

void ACountyPlacedMachine::SetGhostValidity(const bool bValid)
{
	const FLinearColor Col = bValid ? FLinearColor(0.15f, 0.95f, 0.35f, 1.0f) : FLinearColor(0.95f, 0.20f, 0.15f, 1.0f);
	for (UStaticMeshComponent* Comp : Parts)
	{
		if (Comp)
		{
			Comp->SetMaterial(0, MakePartColor(Comp, TEXT("MachGhostMat"), Col));
		}
	}
}

void ACountyPlacedMachine::RestoreCycle(const FGuid& SavedId, bool bRunning, float Progress, int32 SavedReadyBatches)
{
	if (!HasAuthority() || bGhostMode)
	{
		return;
	}
	if (SavedId.IsValid())
	{
		PersistentMachineId = SavedId;
	}
	bCycleRunning = bRunning;
	CycleProgress = bRunning ? FMath::Clamp(Progress, 0.0f, 0.999f) : 0.0f;
	ReadyBatches = FMath::Max(0, SavedReadyBatches);
	UpdateStatusDisplay();
}

void ACountyPlacedMachine::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bGhostMode || !bCycleRunning)
	{
		return;
	}

	CycleProgress += DeltaTime / FMath::Max(1.0f, CycleDuration);
	if (CycleProgress >= 1.0f)
	{
		CycleProgress = 0.0f;
		bCycleRunning = false;
		++ReadyBatches;
		if (MachineKind == ECountyMachineKind::SynthesisStation)
		{
			if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
			{
				Sys->HandleIllicitMachineCycleCompleted(PlotId, GetActorLocation());
			}
		}
	}
	UpdateStatusDisplay();
}

void ACountyPlacedMachine::UpdateStatusDisplay()
{
	if (!StatusText)
	{
		return;
	}
	const FString Name = GetMachineDisplayName(MachineKind);
	if (MachineKind == ECountyMachineKind::UtilityPanel || MachineKind == ECountyMachineKind::WaterNode
		|| MachineKind == ECountyMachineKind::StorageRack || MachineKind == ECountyMachineKind::AirScrubber)
	{
		StatusText->SetTextRenderColor(FColor(110, 235, 160));
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nONLINE"), *Name)));
		return;
	}
	if (ReadyBatches > 0)
	{
		StatusText->SetTextRenderColor(FColor(95, 255, 120));
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nREADY (%d batch) [E] Collect & Sell"), *Name, ReadyBatches)));
	}
	else if (bCycleRunning)
	{
		StatusText->SetTextRenderColor(FColor(255, 200, 75));
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nPROCESSING %d%%"), *Name, FMath::RoundToInt(CycleProgress * 100.0f))));
	}
	else
	{
		StatusText->SetTextRenderColor(FColor(165, 225, 255));
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nIDLE  |  [E] Start Batch"), *Name)));
	}
}

FText ACountyPlacedMachine::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	FText BusinessPrompt;
	const UCountyConstructionSubsystem* BusinessSystem = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (BusinessSystem && BusinessSystem->GetBusinessMachinePrompt(PlotId, MachineKind, BusinessPrompt))
	{
		return BusinessPrompt;
	}
	const FString Name = GetMachineDisplayName(MachineKind);
	if (ReadyBatches > 0)
	{
		const int64 Pay = GetBatchPayoutCents(MachineKind) / 100;
		return FText::FromString(FString::Printf(TEXT("E  Collect & Sell Batch (+$%lld) at %s"), Pay, *Name));
	}
	if (MachineKind == ECountyMachineKind::UtilityPanel || MachineKind == ECountyMachineKind::WaterNode
		|| MachineKind == ECountyMachineKind::AirScrubber || MachineKind == ECountyMachineKind::StorageRack)
	{
		return FText::FromString(FString::Printf(TEXT("%s Online (Infrastructure)"), *Name));
	}
	if (bCycleRunning)
	{
		return FText::FromString(FString::Printf(TEXT("%s Running (%d%%)"), *Name, FMath::RoundToInt(CycleProgress * 100.0f)));
	}
	return FText::FromString(FString::Printf(TEXT("E  Start Production Batch on %s"), *Name));
}

bool ACountyPlacedMachine::Interact_Implementation(AActor* Interactor)
{
	if (bGhostMode)
	{
		return false;
	}
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	if (Sys && MachineKind == ECountyMachineKind::ArcadeCabinet)
	{
		if (APawn* Pawn = Cast<APawn>(Interactor))
		{
			if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
			{
				Sys->OpenArcadeCabinetGame(PlotId, PC);
			}
		}
	}
	if (Sys && MachineKind == ECountyMachineKind::ClinicExamBed && Interactor)
	{
		if (HasAuthority() && Sys->CompleteClinicVisit(PlotId, Interactor, true, false))
		{
			return true;
		}
	}
	FText BusinessPrompt;
	if (Sys && Sys->GetBusinessMachinePrompt(PlotId, MachineKind, BusinessPrompt))
	{
		return HasAuthority() && Sys->AdvanceBusinessLoopStep(PlotId, true, MachineKind);
	}
	if (ReadyBatches > 0)
	{
		const int64 TotalPay = GetBatchPayoutCents(MachineKind) * ReadyBatches;
		ReadyBatches = 0;
		if (Sys && TotalPay > 0)
		{
			Sys->CreditPlayerRevenue(TotalPay, FString::Printf(TEXT("Batch Sale (%s)"), *GetMachineDisplayName(MachineKind)));
		}
		UpdateStatusDisplay();
		return true;
	}
	if (GetBatchPayoutCents(MachineKind) > 0 && !bCycleRunning)
	{
		if (Sys && !Sys->CheckPlotHasUtilitiesForMachine(PlotId, MachineKind))
		{
			if (StatusText)
			{
				StatusText->SetTextRenderColor(FColor(255, 80, 70));
				StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nMISSING UTILITY PANEL / WATER NODE"), *GetMachineDisplayName(MachineKind))));
			}
			return false;
		}
		bCycleRunning = true;
		CycleProgress = 0.0f;
		UpdateStatusDisplay();
		return true;
	}
	return true;
}

// ============================================================
// ACountyDeliveryTruck
// ============================================================
ACountyDeliveryTruck::ACountyDeliveryTruck()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("TruckRoot"));
	SetRootComponent(Root);

	TruckLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TruckLabel"));
	TruckLabel->SetupAttachment(Root);
	TruckLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 240.0f));
	TruckLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	TruckLabel->SetWorldSize(34.0f);
	TruckLabel->SetTextRenderColor(FColor(255, 165, 50));
	TruckLabel->SetText(FText::FromString(TEXT("BUILDMART DELIVERY")));
}

void ACountyDeliveryTruck::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildTruckVisuals();
}

void ACountyDeliveryTruck::BuildTruckVisuals()
{
	if (BodyParts.Num() > 0)
	{
		return;
	}
	// Orange & White BuildMart Hardware Delivery Flatbed Truck
	AddTruckBox(FVector(150.0f, 0.0f, 108.0f), FVector(1.8f, 2.2f, 1.55f), FLinearColor(0.95f, 0.42f, 0.06f, 1.0f)); // Orange Cab
	AddTruckBox(FVector(235.0f, 0.0f, 130.0f), FVector(0.12f, 1.90f, 0.65f), FLinearColor(0.22f, 0.35f, 0.48f, 1.0f)); // Windshield
	AddTruckBox(FVector(-95.0f, 0.0f, 75.0f), FVector(3.4f, 2.3f, 0.45f), FLinearColor(0.92f, 0.92f, 0.90f, 1.0f));  // Flatbed
	CargoPallets = AddTruckBox(FVector(-95.0f, 0.0f, 140.0f), FVector(2.8f, 1.9f, 0.85f), FLinearColor(0.60f, 0.42f, 0.20f, 1.0f)); // Crates
	BeaconMesh = AddTruckBox(FVector(155.0f, 0.0f, 198.0f), FVector(0.28f, 0.28f, 0.22f), FLinearColor(1.0f, 0.78f, 0.10f, 1.0f)); // Beacon

	for (const float WX : {165.0f, -15.0f, -185.0f})
	{
		for (const float WY : {-108.0f, 108.0f})
		{
			AddTruckBox(FVector(WX, WY, 38.0f), FVector(0.75f, 0.32f, 0.75f), FLinearColor(0.10f, 0.10f, 0.11f, 1.0f), true);
		}
	}
}

UStaticMeshComponent* ACountyDeliveryTruck::AddTruckBox(
	const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const bool bWheel)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (Mesh) Comp->SetStaticMesh(Mesh);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(bWheel ? FRotator(0.0f, 0.0f, 0.0f) : FRotator::ZeroRotator);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetMaterial(0, MakePartColor(Comp, TEXT("TruckMat"), Color));
	BodyParts.Add(Comp);
	return Comp;
}

void ACountyDeliveryTruck::DispatchOrder(
	const FString& InOrderId, const FVector& InDestinationWorld, const bool bFastBayUnload, const float RoadHeightZ,
	const float RestoredProgress)
{
	BuildTruckVisuals();
	OrderId = InOrderId;
	RoadZ = RoadHeightZ;
	UnloadDuration = bFastBayUnload ? 1.0f : 2.8f;

	// Spawn out on Wholesale Boulevard and route onto the road network toward DestinationWorld
	const FVector StartPos(-3000.0f, -12000.0f, RoadZ);
	SetActorLocation(StartPos);
	Waypoints.Reset();
	Waypoints.Add(FVector(-10000.0f, -12000.0f, RoadZ));
	Waypoints.Add(FVector(-10000.0f, InDestinationWorld.Y, RoadZ));
	Waypoints.Add(FVector(InDestinationWorld.X, InDestinationWorld.Y, RoadZ));
	WaypointIdx = FMath::Clamp(FMath::RoundToInt(RestoredProgress * Waypoints.Num()), 0, Waypoints.Num());
	if (WaypointIdx > 0)
	{
		SetActorLocation(Waypoints[WaypointIdx - 1]);
	}
}

void ACountyDeliveryTruck::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Waypoints.Num() == 0)
	{
		return;
	}

	if (bUnloading)
	{
		UnloadTimer += DeltaTime;
		if (BeaconMesh)
		{
			const bool bFlash = FMath::Fmod(UnloadTimer, 0.4f) < 0.2f;
			BeaconMesh->SetMaterial(0, MakePartColor(BeaconMesh, TEXT("BeaconFlash"), bFlash ? FLinearColor(1.0f, 0.8f, 0.0f) : FLinearColor(0.3f, 0.2f, 0.0f)));
		}
		if (UnloadTimer >= UnloadDuration)
		{
			bUnloading = false;
			bDelivered = true;
			bReturning = true;
			if (CargoPallets)
			{
				CargoPallets->SetVisibility(false);
			}
			if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
			{
				Sys->CompleteDeliveryOrder(OrderId);
			}
			Waypoints.Reset();
			Waypoints.Add(FVector(-10000.0f, -12000.0f, RoadZ));
			Waypoints.Add(FVector(6000.0f, -12000.0f, RoadZ));
			WaypointIdx = 0;
		}
		return;
	}

	if (WaypointIdx >= Waypoints.Num())
	{
		if (!bReturning)
		{
			bUnloading = true;
			UnloadTimer = 0.0f;
			if (TruckLabel)
			{
				TruckLabel->SetText(FText::FromString(TEXT("BUILDMART: UNLOADING...")));
			}
		}
		else
		{
			Destroy();
		}
		return;
	}

	const FVector Pos = GetActorLocation();
	const FVector Target = Waypoints[WaypointIdx];
	const FVector To = Target - Pos;
	const float Dist = To.Size2D();
	if (Dist < 120.0f)
	{
		++WaypointIdx;
		if (!bReturning)
		{
			if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
			{
				Sys->UpdateDeliveryOrderProgress(OrderId, static_cast<float>(WaypointIdx) / FMath::Max(1.0f, static_cast<float>(Waypoints.Num())));
			}
		}
		return;
	}

	const FVector Dir = To.GetSafeNormal2D();
	const float Speed = 2100.0f;
	SetActorLocation(Pos + Dir * FMath::Min(Dist, Speed * DeltaTime));
	SetActorRotation(FRotator(0.0f, Dir.Rotation().Yaw, 0.0f));
}
