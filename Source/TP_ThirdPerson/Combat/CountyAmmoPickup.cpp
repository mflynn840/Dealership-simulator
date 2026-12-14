// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyAmmoPickup.h"

#include "Combat/CountyEquipmentComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ACountyAmmoPickup::ACountyAmmoPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	SetRootComponent(PickupCollision);
	PickupCollision->InitSphereRadius(28.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(true);

	ContainerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ContainerMesh"));
	ContainerMesh->SetupAttachment(PickupCollision);
	ContainerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		ContainerMesh->SetStaticMesh(CubeMesh.Object);
		ContainerMesh->SetRelativeScale3D(FVector(0.28f, 0.20f, 0.18f));
	}
}

void ACountyAmmoPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyAmmoPickup, RoundCount);
}

FText ACountyAmmoPickup::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return FText::Format(NSLOCTEXT("CountyCombat", "PickUpAmmo", "E  Pick up {0} rounds"), FText::AsNumber(RoundCount));
}

bool ACountyAmmoPickup::Interact_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || !IsValid(Interactor))
	{
		return false;
	}
	APawn* Pawn = Cast<APawn>(Interactor);
	APlayerController* PlayerController = Pawn ? Cast<APlayerController>(Pawn->GetController()) : Cast<APlayerController>(Interactor);
	UCountyEquipmentComponent* Equipment = PlayerController ? PlayerController->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
	if (!Equipment)
	{
		return false;
	}
	const int32 Added = Equipment->AddReserveAmmo(AmmunitionType, RoundCount);
	if (Added <= 0)
	{
		return false;
	}
	RoundCount -= Added;
	ForceNetUpdate();
	if (RoundCount <= 0)
	{
		Destroy();
	}
	return true;
}

