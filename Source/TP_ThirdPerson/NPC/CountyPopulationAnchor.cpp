// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPC/CountyPopulationAnchor.h"

#include "Components/SceneComponent.h"

ACountyPopulationAnchor::ACountyPopulationAnchor()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Approach")));
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
}
