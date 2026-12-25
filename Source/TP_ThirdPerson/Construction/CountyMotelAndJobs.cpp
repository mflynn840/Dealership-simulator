// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyMotelAndJobs.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

ACountyMotelBuilding::ACountyMotelBuilding()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("MotelRoot"));
	SetRootComponent(Root);

	DeskInteract = CreateDefaultSubobject<UBoxComponent>(TEXT("MotelDeskInteract"));
	DeskInteract->SetupAttachment(Root);
	DeskInteract->SetBoxExtent(FVector(220.f, 220.f, 150.f));
	DeskInteract->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	DeskInteract->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DeskInteract->SetCollisionResponseToAllChannels(ECR_Ignore);
	DeskInteract->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MotelSignText"));
	SignText->SetupAttachment(Root);
	SignText->SetRelativeLocation(FVector(0.f, -260.f, 410.f));
	SignText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetWorldSize(28.f);
	SignText->SetTextRenderColor(FColor(255, 215, 110));
	SignText->SetText(FText::FromString(TEXT("SUNSET PINES MOTEL\n[E] Work Desk / Hand Key / Clean Room")));
}

void ACountyMotelBuilding::BeginPlay()
{
	Super::BeginPlay();
	if (GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UCountyDurableStore* Store = GetWorld()->GetGameInstance()->GetSubsystem<UCountyDurableStore>())
		{
			Rooms = Store->LoadMotelRooms();
		}
	}
	if (Rooms.IsEmpty())
	{
		for (int32 i = 1; i <= 2; ++i)
		{
			FCountyMotelRoomRecord R;
			R.RoomNumber = i;
			R.Theme = TEXT("Standard");
			R.bDirty = (i == 1);
			R.bOccupied = (i == 2);
			R.bLuggagePending = (i == 2);
			R.NightlyRateCents = 8500;
			Rooms.Add(R);
			PersistRoom(R);
		}
	}
	RebuildVisualModules();
}

void ACountyMotelBuilding::PersistRoom(const FCountyMotelRoomRecord& Room)
{
	if (GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UCountyDurableStore* Store = GetWorld()->GetGameInstance()->GetSubsystem<UCountyDurableStore>())
		{
			Store->SaveMotelRoom(Room);
		}
	}
}

FLinearColor ACountyMotelBuilding::ThemeToAccentColor(const FString& Theme) const
{
	if (Theme == TEXT("Modern"))    return FLinearColor(0.22f, 0.56f, 0.72f);
	if (Theme == TEXT("Deluxe"))    return FLinearColor(0.68f, 0.52f, 0.24f);
	if (Theme == TEXT("Executive")) return FLinearColor(0.46f, 0.16f, 0.26f);
	return FLinearColor(0.38f, 0.52f, 0.36f);
}

void ACountyMotelBuilding::RebuildVisualModules()
{
	for (UStaticMeshComponent* C : DynamicParts) { if (IsValid(C)) C->DestroyComponent(); }
	for (UTextRenderComponent* T : RoomLabels) { if (IsValid(T)) T->DestroyComponent(); }
	DynamicParts.Reset();
	RoomLabels.Reset();

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube) return;
	auto AddBox = [&](const FVector& L, const FVector& S, const FLinearColor& Color, const bool bColl = true)
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
		Comp->SetStaticMesh(Cube);
		Comp->SetCollisionProfileName(bColl ? TEXT("BlockAll") : TEXT("NoCollision"));
		Comp->SetupAttachment(Root);
		Comp->SetRelativeLocation(L);
		Comp->SetRelativeScale3D(S);
		Comp->RegisterComponent();
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseMat, Comp))
			{
				M->SetVectorParameterValue(TEXT("Color"), Color);
				Comp->SetMaterial(0, M);
			}
		}
		DynamicParts.Add(Comp);
	};

	// Lobby & Front Desk module
	AddBox(FVector(0, 0, 12), FVector(7.0f, 5.2f, 0.24f), FLinearColor(0.28f, 0.26f, 0.24f));
	AddBox(FVector(0, 0, 320), FVector(7.4f, 5.6f, 0.26f), FLinearColor(0.24f, 0.14f, 0.12f));
	AddBox(FVector(0, 248, 165), FVector(7.0f, 0.24f, 3.1f), FLinearColor(0.84f, 0.78f, 0.68f));
	AddBox(FVector(0, -100, 56), FVector(2.8f, 0.9f, 1.0f), FLinearColor(0.32f, 0.20f, 0.12f)); // Reception Desk

	// Modular expandable room wing (2..12 rooms stacked along +X / second story!)
	for (int32 i = 0; i < Rooms.Num(); ++i)
	{
		const FCountyMotelRoomRecord& R = Rooms[i];
		const int32 Floor = i / 6;
		const int32 Slot = i % 6;
		const FVector Origin(560.f + Slot * 410.f, 0.f, Floor * 320.f);
		const FLinearColor Accent = ThemeToAccentColor(R.Theme);

		AddBox(Origin + FVector(0, 0, 12), FVector(4.0f, 5.0f, 0.24f), FLinearColor(0.32f, 0.30f, 0.28f));
		AddBox(Origin + FVector(0, 0, 310), FVector(4.1f, 5.4f, 0.24f), Accent * 0.65f);
		AddBox(Origin + FVector(0, 242, 160), FVector(4.0f, 0.22f, 3.0f), FLinearColor(0.86f, 0.82f, 0.74f));
		AddBox(Origin + FVector(195, 0, 160), FVector(0.22f, 5.0f, 3.0f), FLinearColor(0.82f, 0.78f, 0.70f));
		// Bed + nightstand + lamp inside each room module
		AddBox(Origin + FVector(-40, 120, 42), FVector(1.6f, 2.0f, 0.56f), Accent, true);
		AddBox(Origin + FVector(-140, 180, 40), FVector(0.55f, 0.55f, 0.56f), FLinearColor(0.32f, 0.20f, 0.12f));
		// Door accent strip indicating Clean (green) / Dirty (amber) / Occupied (blue)
		const FLinearColor DoorColor = R.bDirty ? FLinearColor(0.88f, 0.48f, 0.10f)
			: (R.bOccupied ? FLinearColor(0.18f, 0.48f, 0.88f) : FLinearColor(0.18f, 0.72f, 0.36f));
		AddBox(Origin + FVector(-130, -242, 115), FVector(1.0f, 0.14f, 2.15f), DoorColor, false);

		UTextRenderComponent* Lbl = NewObject<UTextRenderComponent>(this);
		Lbl->SetupAttachment(Root);
		Lbl->SetRelativeLocationAndRotation(Origin + FVector(-130, -256, 245), FRotator(0.f, 90.f, 0.f));
		Lbl->SetHorizontalAlignment(EHTA_Center);
		Lbl->SetWorldSize(18.f);
		Lbl->SetTextRenderColor(FColor::White);
		Lbl->SetText(FText::FromString(FString::Printf(TEXT("RM %d · %s%s"),
			R.RoomNumber, *R.Theme, R.bDirty ? TEXT(" [DIRTY]") : (R.bOccupied ? TEXT(" [GUEST]") : TEXT(" [READY]")))));
		Lbl->RegisterComponent();
		RoomLabels.Add(Lbl);
	}
}

bool ACountyMotelBuilding::ExpandAddRoom()
{
	if (Rooms.Num() >= MaxRooms) return false;
	if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
	{
		if (!Con->DebitPlayer(RoomBuildCostCents, TEXT("Motel Modular Room Expansion"))) return false;
	}
	FCountyMotelRoomRecord R;
	R.RoomNumber = Rooms.Num() + 1;
	R.Theme = TEXT("Standard");
	R.NightlyRateCents = 8500;
	Rooms.Add(R);
	PersistRoom(R);
	RebuildVisualModules();
	return true;
}

bool ACountyMotelBuilding::CustomizeRoomTheme(const int32 RoomNumber, const FString& NewTheme)
{
	FCountyMotelRoomRecord* Found = Rooms.FindByPredicate([&](const FCountyMotelRoomRecord& R) { return R.RoomNumber == RoomNumber; });
	if (!Found) return false;
	Found->Theme = NewTheme;
	Found->NightlyRateCents = (NewTheme == TEXT("Executive")) ? 26000
		: (NewTheme == TEXT("Deluxe")) ? 18500 : (NewTheme == TEXT("Modern")) ? 13000 : 8500;
	PersistRoom(*Found);
	RebuildVisualModules();
	return true;
}

bool ACountyMotelBuilding::BuyCleaningSupplies(const int32 BundleCount)
{
	if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
	{
		if (!Con->DebitPlayer(SupplyCrateCostCents, TEXT("Motel Linen & Cleaning Supply Crate"))) return false;
	}
	CleaningSupplies += FMath::Max(1, BundleCount);
	return true;
}

bool ACountyMotelBuilding::CheckInGuestAndHandKey()
{
	for (FCountyMotelRoomRecord& R : Rooms)
	{
		if (!R.bOccupied && !R.bDirty)
		{
			R.bOccupied = true;
			R.bLuggagePending = true;
			PersistRoom(R);
			float TipMult = 1.0f;
			if (UCountyPlayerLifeSubsystem* Life = GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>())
			{
				TipMult = Life->GetSalesTipMultiplier();
			}
			const int64 Pay = FMath::RoundToInt64(R.NightlyRateCents * TipMult);
			if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
			{
				Con->CreditPlayerRevenue(Pay, FString::Printf(TEXT("Motel Key Handoff RM %d (%s)"), R.RoomNumber, *R.Theme));
			}
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

bool ACountyMotelBuilding::DeliverPendingLuggage()
{
	for (FCountyMotelRoomRecord& R : Rooms)
	{
		if (R.bLuggagePending)
		{
			R.bLuggagePending = false;
			PersistRoom(R);
			float Mult = 1.0f;
			if (UCountyPlayerLifeSubsystem* Life = GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>())
			{
				Mult = (Life->GetMeleeDamageMultiplier() + Life->GetSalesTipMultiplier()) * 0.5f;
			}
			const int64 Pay = FMath::RoundToInt64(4500 * Mult);
			if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
			{
				Con->CreditPlayerRevenue(Pay, FString::Printf(TEXT("Bellhop Luggage Delivery RM %d"), R.RoomNumber));
			}
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

bool ACountyMotelBuilding::CleanNextDirtyRoom()
{
	if (CleaningSupplies <= 0) return false;
	for (FCountyMotelRoomRecord& R : Rooms)
	{
		if (R.bDirty)
		{
			--CleaningSupplies;
			R.bDirty = false;
			R.bOccupied = false;
			PersistRoom(R);
			if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
			{
				Con->CreditPlayerRevenue(6500, FString::Printf(TEXT("Motel Room Turnover Cleaning RM %d"), R.RoomNumber));
			}
			RebuildVisualModules();
			return true;
		}
	}
	return false;
}

void ACountyMotelBuilding::SetActiveRole(const ECountyMotelRole NewRole)
{
	ActiveRole = NewRole;
}

FText ACountyMotelBuilding::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	return FText::FromString(FString::Printf(
		TEXT("[E] Sunset Pines Motel (%d rooms · %d supplies) — Key / Bellhop / Clean"), Rooms.Num(), CleaningSupplies));
}

bool ACountyMotelBuilding::Interact_Implementation(AActor* /*Interactor*/)
{
	if (DeliverPendingLuggage()) return true;
	if (CleanNextDirtyRoom()) return true;
	if (CheckInGuestAndHandKey()) return true;
	if (CleaningSupplies == 0) return BuyCleaningSupplies(5);
	return ExpandAddRoom();
}
