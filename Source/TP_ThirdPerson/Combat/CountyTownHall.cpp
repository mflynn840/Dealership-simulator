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
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Quests/CountyQuestSubsystem.h"
#include "UObject/ConstructorHelpers.h"

ACountyTownHall::ACountyTownHall()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("TownHallRoot"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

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

	SignPlaqueMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaqueMesh"));
	SignPlaqueMesh->SetupAttachment(Root);
	if (CubeMesh.Succeeded())
	{
		SignPlaqueMesh->SetStaticMesh(CubeMesh.Object);
	}
	SignPlaqueMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
	SignPlaqueMesh->SetRelativeScale3D(FVector(0.14f, 2.8f, 0.85f));
	SignPlaqueMesh->SetCollisionProfileName(TEXT("NoCollision"));

	if (BasicMat.Succeeded() && BasicMat.Object)
	{
		if (UMaterialInstanceDynamic* DeskMat = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallDeskMat")))
		{
			DeskMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.24f, 0.16f, 0.10f, 1.0f));
			DeskMesh->SetMaterial(0, DeskMat);
		}
		if (UMaterialInstanceDynamic* PlaqueMat = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallPlaqueMat")))
		{
			PlaqueMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.08f, 0.12f, 0.18f, 1.0f));
			SignPlaqueMesh->SetMaterial(0, PlaqueMat);
		}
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

	// Working sliding glass/oak double doors framing the grand lobby entrance.
	AutoDoorLeft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TownHallAutoDoorLeft"));
	AutoDoorLeft->SetupAttachment(Root);
	AutoDoorRight = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TownHallAutoDoorRight"));
	AutoDoorRight->SetupAttachment(Root);
	if (CubeMesh.Succeeded())
	{
		AutoDoorLeft->SetStaticMesh(CubeMesh.Object);
		AutoDoorRight->SetStaticMesh(CubeMesh.Object);
	}
	AutoDoorLeft->SetRelativeLocation(FVector(580.0f, -68.0f, 130.0f));
	AutoDoorLeft->SetRelativeScale3D(FVector(0.10f, 1.32f, 2.55f));
	AutoDoorLeft->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	AutoDoorRight->SetRelativeLocation(FVector(580.0f, 68.0f, 130.0f));
	AutoDoorRight->SetRelativeScale3D(FVector(0.10f, 1.32f, 2.55f));
	AutoDoorRight->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	if (BasicMat.Succeeded() && BasicMat.Object)
	{
		if (UMaterialInstanceDynamic* DoorMat = UMaterialInstanceDynamic::Create(BasicMat.Object, this, TEXT("TownHallDoorMat")))
		{
			DoorMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.20f, 0.13f, 1.0f));
			AutoDoorLeft->SetMaterial(0, DoorMat);
			AutoDoorRight->SetMaterial(0, DoorMat);
		}
	}
}

void ACountyTownHall::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	bool bSomeoneNear = false;
	if (UWorld* World = GetWorld())
	{
		const FVector DoorWorld = GetActorTransform().TransformPosition(FVector(580.0f, 0.0f, 110.0f));
		for (TActorIterator<ACharacter> It(World); It; ++It)
		{
			if (IsValid(*It) && !It->IsHidden() && FVector::DistSquared2D(It->GetActorLocation(), DoorWorld) < FMath::Square(520.0f))
			{
				bSomeoneNear = true;
				break;
			}
		}
	}
	DoorOpenAlpha = FMath::FInterpTo(DoorOpenAlpha, bSomeoneNear ? 1.0f : 0.0f, DeltaSeconds, 4.5f);
	const float Slide = 112.0f * DoorOpenAlpha;
	if (AutoDoorLeft)
	{
		AutoDoorLeft->SetRelativeLocation(FVector(580.0f, -68.0f - Slide, 130.0f));
		AutoDoorLeft->SetCollisionEnabled(DoorOpenAlpha > 0.35f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
	if (AutoDoorRight)
	{
		AutoDoorRight->SetRelativeLocation(FVector(580.0f, 68.0f + Slide, 130.0f));
		AutoDoorRight->SetCollisionEnabled(DoorOpenAlpha > 0.35f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}

void ACountyTownHall::BeginPlay()
{
	Super::BeginPlay();
	if (UCountyRadioBroadcastSubsystem* RadioSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>() : nullptr)
	{
		SetResidentRegisteredVisual(RadioSubsystem->IsResidentRegistered());
	}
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

FText ACountyTownHall::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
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
