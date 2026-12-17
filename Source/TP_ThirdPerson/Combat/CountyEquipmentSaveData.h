// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyFirearmDefinition.h"
#include "CountyEquipmentSaveData.generated.h"

USTRUCT()
struct FCountySavedWeapon
{
	GENERATED_BODY()

	UPROPERTY()
	FName WeaponId;

	UPROPERTY()
	int32 LoadedRounds = 0;

	UPROPERTY()
	ECountyFireMode FireMode = ECountyFireMode::SemiAutomatic;

	UPROPERTY()
	FCountyWeaponAttachmentLoadout Attachments;
};

USTRUCT()
struct FCountySavedEquipment
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FCountySavedWeapon> Weapons;

	UPROPERTY()
	TMap<FName, int32> Reserves;

	UPROPERTY()
	int32 EquippedSlot = INDEX_NONE;
};
