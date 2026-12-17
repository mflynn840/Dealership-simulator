// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyEquipmentComponent.h"

#include "Combat/CountyEquipmentSaveData.h"
#include "Combat/CountyFirearm.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	UCountyFirearmDefinition* ResolveSavedDefinition(UObject* Outer, FName WeaponId)
	{
		if (UCountyFirearmDefinition* Catalog = UCountyFirearmDefinition::CreateArsenalDefinition(Outer, WeaponId))
		{
			return Catalog;
		}

		// Accept authored training IDs and their older range-prototype aliases.
		struct FTrainingDefinition
		{
			const TCHAR* Id;
			const TCHAR* LegacyId;
			const TCHAR* AssetName;
		};
		static const FTrainingDefinition TrainingDefinitions[] =
		{
			{TEXT("training.compact"), TEXT("training.handgun"), TEXT("DA_TrainingHandgun")},
			{TEXT("training.scattergun"), TEXT("training.shotgun"), TEXT("DA_TrainingShotgun")},
			{TEXT("training.service_rifle"), TEXT("training.rifle"), TEXT("DA_TrainingRifle")},
			{TEXT("training.longview_precision"), TEXT("training.scoped_rifle"), TEXT("DA_TrainingScopedRifle")},
			{TEXT("training.patrol_auto"), TEXT("training.automatic_rifle"), TEXT("DA_TrainingAutomaticRifle")}
		};
		for (const FTrainingDefinition& Entry : TrainingDefinitions)
		{
			if (WeaponId == FName(Entry.Id) || WeaponId == FName(Entry.LegacyId))
			{
				const FString Path = FString::Printf(TEXT("/Game/County/Combat/Weapons/%s.%s"), Entry.AssetName, Entry.AssetName);
				return LoadObject<UCountyFirearmDefinition>(nullptr, *Path);
			}
		}
		return nullptr;
	}

	bool IsValidLoadout(const FCountyWeaponAttachmentLoadout& Attachments)
	{
		return Attachments.Optic <= ECountyOpticAttachment::LongRangeScope4x
			&& Attachments.Muzzle <= ECountyMuzzleAttachment::HeavyChoke
			&& Attachments.Underbarrel <= ECountyUnderbarrelAttachment::TacticalLaser
			&& Attachments.Magazine <= ECountyMagazineAttachment::QuickDrawMag;
	}
}

void UCountyEquipmentComponent::CaptureSaveState(FCountySavedEquipment& OutState) const
{
	OutState.Weapons.Reset();
	OutState.Reserves.Reset();
	OutState.EquippedSlot = INDEX_NONE;
	for (ACountyFirearm* Weapon : OwnedWeapons)
	{
		if (IsValid(Weapon) && Weapon->GetDefinition())
		{
			const int32 Index = OutState.Weapons.Add({Weapon->GetDefinition()->DefinitionId, Weapon->GetMagazineAmmo(),
				Weapon->GetCurrentFireMode(), Weapon->GetAttachments()});
			if (Weapon == CurrentWeapon)
			{
				OutState.EquippedSlot = Index;
			}
		}
	}
	for (const FCountyReserveAmmo& Stack : ReserveAmmunition)
	{
		OutState.Reserves.Add(Stack.AmmunitionType, Stack.Count);
	}
}

bool UCountyEquipmentComponent::RestoreSaveState(const FCountySavedEquipment& State)
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	UWorld* World = GetWorld();
	if (!World || !Player || !Player->HasAuthority() || !IsControlledCharacterAlive()
		|| State.Weapons.Num() > MaximumWeaponCount
		|| (State.EquippedSlot != INDEX_NONE && !State.Weapons.IsValidIndex(State.EquippedSlot)))
	{
		return false;
	}
	for (const TPair<FName, int32>& Stack : State.Reserves)
	{
		if (Stack.Key.IsNone() || Stack.Value < 0 || Stack.Value > MaximumReserveAmmoPerType)
		{
			return false;
		}
	}

	TArray<UCountyFirearmDefinition*> Definitions;
	for (const FCountySavedWeapon& Record : State.Weapons)
	{
		UCountyFirearmDefinition* Definition = ResolveSavedDefinition(this, Record.WeaponId);
		if (!Definition || !Definition->IsDefinitionValid() || !IsValidLoadout(Record.Attachments)
			|| !Definition->AvailableFireModes.Contains(Record.FireMode) || Record.LoadedRounds < 0
			|| Record.LoadedRounds > Definition->GetModifiedMagazineCapacity(Record.Attachments))
		{
			return false;
		}
		Definitions.Add(Definition);
	}

	TArray<TObjectPtr<ACountyFirearm>> Restored;
	FActorSpawnParameters Spawn;
	Spawn.Owner = GetOwner();
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < State.Weapons.Num(); ++Index)
	{
		ACountyFirearm* Weapon = World->SpawnActor<ACountyFirearm>(
			ACountyFirearm::StaticClass(), Player->GetPawn()->GetActorLocation(), FRotator::ZeroRotator, Spawn);
		if (!Weapon)
		{
			for (ACountyFirearm* Provisional : Restored)
			{
				Provisional->Destroy();
			}
			return false;
		}
		const FCountySavedWeapon& Record = State.Weapons[Index];
		Weapon->SetDefinition(Definitions[Index]);
		Weapon->SetAttachments(Record.Attachments);
		Weapon->SetStored();
		Weapon->CurrentMagazineAmmo = Record.LoadedRounds;
		Weapon->CurrentFireModeIndex = Definitions[Index]->AvailableFireModes.IndexOfByKey(Record.FireMode);
		Weapon->bStartingReserveGranted = true;
		Restored.Add(Weapon);
	}

	HolsterCurrentWeapon();
	for (ACountyFirearm* OldWeapon : OwnedWeapons)
	{
		if (IsValid(OldWeapon))
		{
			OldWeapon->Destroy();
		}
	}
	OwnedWeapons = MoveTemp(Restored);
	ReserveAmmunition.Reset();
	for (const TPair<FName, int32>& Stack : State.Reserves)
	{
		AddReserveAmmoAuthority(Stack.Key, Stack.Value);
	}
	if (State.EquippedSlot != INDEX_NONE)
	{
		EquipWeapon(OwnedWeapons[State.EquippedSlot]);
	}
	BroadcastEquipmentChanged();
	return true;
}
