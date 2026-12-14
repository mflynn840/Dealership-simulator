// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyEquipmentComponent.h"

#include "Camera/CameraComponent.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyHealthComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Net/UnrealNetwork.h"
#include "TP_ThirdPersonCharacter.h"
#include "TimerManager.h"

UCountyEquipmentComponent::UCountyEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCountyEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();
	if (APlayerController* PlayerController = Cast<APlayerController>(GetOwner()))
	{
		PlayerController->GetWorldTimerManager().SetTimer(
			AimRefreshTimer, this, &UCountyEquipmentComponent::UpdateAimPresentation, 0.08f, true);
	}
}

void UCountyEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, OwnedWeapons, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, CurrentWeapon, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, ReserveAmmunition, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, bAiming, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, bWeaponObstructed, COND_OwnerOnly);
}

int32 UCountyEquipmentComponent::GetReserveAmmo(const FName AmmunitionType) const
{
	for (const FCountyReserveAmmo& Stack : ReserveAmmunition)
	{
		if (Stack.AmmunitionType == AmmunitionType)
		{
			return Stack.Count;
		}
	}
	return 0;
}

int32 UCountyEquipmentComponent::GetCurrentWeaponReserveAmmo() const
{
	return CurrentWeapon && CurrentWeapon->GetDefinition()
		? GetReserveAmmo(CurrentWeapon->GetDefinition()->AmmunitionType)
		: 0;
}

bool UCountyEquipmentComponent::PickupWeapon(ACountyFirearm* Weapon)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !IsControlledCharacterAlive() || !IsValid(Weapon) || Weapon->IsEquipped()
		|| OwnedWeapons.Contains(Weapon) || OwnedWeapons.Num() >= MaximumWeaponCount || !Weapon->GetDefinition()
		|| !Weapon->GetDefinition()->IsDefinitionValid())
	{
		return false;
	}
	Weapon->SetOwner(GetOwner());
	Weapon->SetStored();
	AddReserveAmmoAuthority(Weapon->GetDefinition()->AmmunitionType, Weapon->ClaimStartingReserveAmmo());
	OwnedWeapons.Add(Weapon);
	if (!CurrentWeapon)
	{
		EquipWeapon(Weapon);
	}
	BroadcastEquipmentChanged();
	return true;
}

int32 UCountyEquipmentComponent::AddReserveAmmo(const FName AmmunitionType, const int32 Count)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !IsControlledCharacterAlive() || AmmunitionType.IsNone() || Count <= 0)
	{
		return 0;
	}
	const int32 Before = GetReserveAmmo(AmmunitionType);
	AddReserveAmmoAuthority(AmmunitionType, Count);
	const int32 Added = GetReserveAmmo(AmmunitionType) - Before;
	if (Added > 0)
	{
		BroadcastEquipmentChanged();
	}
	return Added;
}

void UCountyEquipmentComponent::StartFire()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !CanUseEquippedWeapon())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerStartFire_Implementation();
	}
	else
	{
		ServerStartFire();
	}
}

void UCountyEquipmentComponent::StopFire()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerStopFire_Implementation();
	}
	else
	{
		ServerStopFire();
	}
}

void UCountyEquipmentComponent::SetAiming(const bool bNewAiming)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored())
	{
		return;
	}
	bAiming = bNewAiming;
	UpdateAimPresentation();
	if (PC->HasAuthority())
	{
		ServerSetAiming_Implementation(bNewAiming);
	}
	else
	{
		ServerSetAiming(bNewAiming);
	}
}

void UCountyEquipmentComponent::ReloadCurrentWeapon()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !CanUseEquippedWeapon())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerReloadCurrentWeapon_Implementation();
	}
	else
	{
		ServerReloadCurrentWeapon();
	}
}

void UCountyEquipmentComponent::SelectWeaponSlot(const int32 SlotIndex)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !IsControlledCharacterAlive())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerSelectWeaponSlot_Implementation(SlotIndex);
	}
	else
	{
		ServerSelectWeaponSlot(SlotIndex);
	}
}

void UCountyEquipmentComponent::CycleWeapon()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !IsControlledCharacterAlive())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerCycleWeapon_Implementation();
	}
	else
	{
		ServerCycleWeapon();
	}
}

void UCountyEquipmentComponent::CycleFireMode()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !IsControlledCharacterAlive())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerCycleFireMode_Implementation();
	}
	else
	{
		ServerCycleFireMode();
	}
}

void UCountyEquipmentComponent::DropCurrentWeapon()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !IsControlledCharacterAlive())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerDropCurrentWeapon_Implementation();
	}
	else
	{
		ServerDropCurrentWeapon();
	}
}

void UCountyEquipmentComponent::HolsterCurrentWeapon()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		bAiming = false;
		ServerStopFire_Implementation();
		if (CurrentWeapon)
		{
			CurrentWeapon->SetStored();
		}
		UpdateAimPresentation();
		BroadcastEquipmentChanged();
	}
}

void UCountyEquipmentComponent::ReplenishAllAmmunition(const int32 RoundsPerWeapon)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	for (const TObjectPtr<ACountyFirearm>& Weapon : OwnedWeapons)
	{
		if (Weapon && Weapon->GetDefinition())
		{
			AddReserveAmmoAuthority(Weapon->GetDefinition()->AmmunitionType, FMath::Max(0, RoundsPerWeapon));
		}
	}
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::ResetForDevelopmentRange()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	ServerStopFire_Implementation();
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	}
	for (ACountyFirearm* Weapon : OwnedWeapons)
	{
		if (IsValid(Weapon))
		{
			Weapon->ResetToInitialPickupState();
		}
	}
	OwnedWeapons.Reset();
	CurrentWeapon = nullptr;
	ReserveAmmunition.Reset();
	bAiming = false;
	SetObstruction(false);
	UpdateAimPresentation();
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::ServerStartFire_Implementation()
{
	if (bTriggerHeld || !CanUseEquippedWeapon() || !CurrentWeapon || CurrentWeapon->GetFirearmState() == ECountyFirearmState::Reloading)
	{
		return;
	}
	bTriggerHeld = true;
	ShotsFiredThisTrigger = 0;
	FireNextShot();
	if (CurrentWeapon && CurrentWeapon->GetCurrentFireMode() == ECountyFireMode::FullyAutomatic && bTriggerHeld)
	{
		const float Interval = FMath::Max(0.05f, CurrentWeapon->GetDefinition()->FireIntervalSeconds);
		GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &UCountyEquipmentComponent::FireNextShot, Interval, true, Interval);
	}
}

void UCountyEquipmentComponent::ServerStopFire_Implementation()
{
	bTriggerHeld = false;
	ShotsFiredThisTrigger = 0;
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(FireTimer);
	}
	if (CurrentWeapon)
	{
		CurrentWeapon->StopFiring(bAiming);
	}
}

void UCountyEquipmentComponent::ServerSetAiming_Implementation(const bool bNewAiming)
{
	bAiming = bNewAiming && CanUseEquippedWeapon();
	UpdateAimPresentation();
}

void UCountyEquipmentComponent::ServerReloadCurrentWeapon_Implementation()
{
	if (!CanUseEquippedWeapon() || !CurrentWeapon || !CurrentWeapon->GetDefinition())
	{
		return;
	}
	ServerStopFire_Implementation();
	const FName AmmoType = CurrentWeapon->GetDefinition()->AmmunitionType;
	if (CurrentWeapon->GetMagazineAmmo() >= CurrentWeapon->GetDefinition()->MagazineCapacity || GetReserveAmmo(AmmoType) <= 0)
	{
		return;
	}
	CurrentWeapon->BeginReload();
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	GetWorld()->GetTimerManager().SetTimer(
		ReloadTimer,
		this,
		&UCountyEquipmentComponent::CompleteReload,
		FMath::Max(0.1f, CurrentWeapon->GetDefinition()->ReloadDurationSeconds),
		false);
}

void UCountyEquipmentComponent::ServerSelectWeaponSlot_Implementation(const int32 SlotIndex)
{
	if (!IsControlledCharacterAlive() || !OwnedWeapons.IsValidIndex(SlotIndex) || OwnedWeapons[SlotIndex] == CurrentWeapon)
	{
		return;
	}
	ServerStopFire_Implementation();
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	if (CurrentWeapon)
	{
		CurrentWeapon->CancelReload();
	}
	EquipWeapon(OwnedWeapons[SlotIndex]);
}

void UCountyEquipmentComponent::ServerCycleWeapon_Implementation()
{
	if (OwnedWeapons.Num() < 2)
	{
		return;
	}
	const int32 CurrentIndex = OwnedWeapons.IndexOfByKey(CurrentWeapon);
	ServerSelectWeaponSlot_Implementation((CurrentIndex + 1 + OwnedWeapons.Num()) % OwnedWeapons.Num());
}

void UCountyEquipmentComponent::ServerCycleFireMode_Implementation()
{
	if (IsControlledCharacterAlive() && CurrentWeapon)
	{
		CurrentWeapon->CycleFireMode();
		BroadcastEquipmentChanged();
	}
}

void UCountyEquipmentComponent::ServerDropCurrentWeapon_Implementation()
{
	if (!IsControlledCharacterAlive() || !CurrentWeapon)
	{
		return;
	}
	ServerStopFire_Implementation();
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	ACountyFirearm* DroppedWeapon = CurrentWeapon;
	const int32 Index = OwnedWeapons.IndexOfByKey(DroppedWeapon);
	OwnedWeapons.Remove(DroppedWeapon);
	CurrentWeapon = nullptr;
	DroppedWeapon->DropToWorld();
	DroppedWeapon->SetOwner(nullptr);
	if (!OwnedWeapons.IsEmpty())
	{
		EquipWeapon(OwnedWeapons[FMath::Clamp(Index, 0, OwnedWeapons.Num() - 1)]);
	}
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::ClientApplyRecoil_Implementation(const float PitchDegrees, const float YawDegrees)
{
	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (PC->IsLocalController())
		{
			PC->AddPitchInput(-FMath::Max(0.0f, PitchDegrees));
			PC->AddYawInput(YawDegrees);
		}
	}
}

void UCountyEquipmentComponent::OnRep_Equipment()
{
	UpdateAimPresentation();
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::CompleteReload()
{
	if (!CurrentWeapon || !CurrentWeapon->GetDefinition())
	{
		return;
	}
	const FName AmmoType = CurrentWeapon->GetDefinition()->AmmunitionType;
	const int32 Available = GetReserveAmmo(AmmoType);
	const int32 Transferred = CurrentWeapon->CompleteReload(Available);
	ConsumeReserveAmmo(AmmoType, Transferred);
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::FireNextShot()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!GetOwner() || !GetOwner()->HasAuthority() || !bTriggerHeld || !CanUseEquippedWeapon() || !CurrentWeapon)
	{
		ServerStopFire_Implementation();
		return;
	}
	UCountyFirearmDefinition* Definition = CurrentWeapon->GetDefinition();
	if (!Definition)
	{
		ServerStopFire_Implementation();
		return;
	}
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const bool bMoving = Pawn && Pawn->GetVelocity().Size2D() > 10.0f;
	bool bMuzzleObstructed = false;
	const bool bFired = CurrentWeapon->TryFire(PC, bAiming, bMoving, ShotsFiredThisTrigger, bMuzzleObstructed);
	SetObstruction(bMuzzleObstructed);
	if (!bFired)
	{
		ServerStopFire_Implementation();
		return;
	}
	++ShotsFiredThisTrigger;
	ClientApplyRecoil(Definition->RecoilPitchDegrees, FMath::FRandRange(-Definition->RecoilYawDegrees, Definition->RecoilYawDegrees));
	if (CurrentWeapon->GetMagazineAmmo() == 0)
	{
		ServerStopFire_Implementation();
	}
}

void UCountyEquipmentComponent::UpdateAimPresentation()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (!Character)
	{
		UpdateAimCharacterRotation(nullptr, false);
		if (GetOwner() && GetOwner()->HasAuthority() && CurrentWeapon && CurrentWeapon->IsEquipped())
		{
			CurrentWeapon->SetStored();
		}
		return;
	}
	if (GetOwner() && GetOwner()->HasAuthority() && CurrentWeapon && !CurrentWeapon->IsEquipped())
	{
		CurrentWeapon->SetEquipped(Character, true);
	}
	if (CameraProfilePawn.Get() != Character)
	{
		CameraProfilePawn = Character;
		DefaultFollowFov = Character->GetFollowCamera()->FieldOfView;
		DefaultFirstPersonFov = Character->GetFirstPersonCamera()->FieldOfView;
		DefaultBoomLength = Character->GetCameraBoom()->TargetArmLength;
		DefaultBoomSocketOffset = Character->GetCameraBoom()->SocketOffset;
	}

	UCountyFirearmDefinition* Definition = CurrentWeapon ? CurrentWeapon->GetDefinition() : nullptr;
	const bool bCanAim = bAiming && CurrentWeapon && CurrentWeapon->IsEquipped() && Definition
		&& CurrentWeapon->GetFirearmState() != ECountyFirearmState::Reloading;
	const bool bFirstPerson = Character->IsFirstPersonView();
	UpdateAimCharacterRotation(Character, bCanAim);
	if (bCanAim && bFirstPerson)
	{
		const float Magnification = FMath::Max(1.0f, Definition->ScopeMagnification);
		Character->GetFirstPersonCamera()->SetFieldOfView(FMath::Clamp(Definition->AimedFieldOfView / Magnification, 25.0f, DefaultFirstPersonFov));
	}
	else
	{
		Character->GetFirstPersonCamera()->SetFieldOfView(DefaultFirstPersonFov);
	}

	if (bCanAim && !bFirstPerson)
	{
		Character->GetFollowCamera()->SetFieldOfView(FMath::Clamp(Definition->AimedFieldOfView, 35.0f, DefaultFollowFov));
		Character->GetCameraBoom()->TargetArmLength = 210.0f;
		Character->GetCameraBoom()->SocketOffset = FVector(0.0f, 58.0f, 38.0f);
		Character->GetCameraBoom()->bDoCollisionTest = true;
	}
	else
	{
		Character->GetFollowCamera()->SetFieldOfView(DefaultFollowFov);
		Character->GetCameraBoom()->TargetArmLength = DefaultBoomLength;
		Character->GetCameraBoom()->SocketOffset = DefaultBoomSocketOffset;
	}

	if (CurrentWeapon)
	{
		CurrentWeapon->UpdateAimingPresentation(Character, bCanAim, bFirstPerson);
	}
	if (!bCanAim)
	{
		SetObstruction(false);
	}
	else
	{
		RefreshAimObstruction();
	}
}

void UCountyEquipmentComponent::UpdateAimCharacterRotation(
	ATP_ThirdPersonCharacter* Character,
	const bool bShouldAim)
{
	if (AimRotationPawn.Get() != Character)
	{
		if (ATP_ThirdPersonCharacter* PreviousCharacter = AimRotationPawn.Get())
		{
			PreviousCharacter->ApplyCombatRotationPolicy(false);
		}
		AimRotationPawn = Character;
	}

	if (Character)
	{
		Character->ApplyCombatRotationPolicy(bShouldAim);
	}
}

void UCountyEquipmentComponent::RefreshAimObstruction()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (GetOwner() && GetOwner()->HasAuthority() && bAiming && CurrentWeapon && PC)
	{
		SetObstruction(CurrentWeapon->IsMuzzleObstructed(PC));
	}
	else if (!bAiming || !CurrentWeapon)
	{
		SetObstruction(false);
	}
}

void UCountyEquipmentComponent::SetObstruction(const bool bNewObstructed)
{
	if (bWeaponObstructed != bNewObstructed)
	{
		bWeaponObstructed = bNewObstructed;
		OnObstructionChanged.Broadcast(bWeaponObstructed);
	}
}

void UCountyEquipmentComponent::EquipWeapon(ACountyFirearm* Weapon)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !IsValid(Weapon) || !OwnedWeapons.Contains(Weapon))
	{
		return;
	}
	if (CurrentWeapon && CurrentWeapon != Weapon)
	{
		CurrentWeapon->CancelReload();
		CurrentWeapon->SetStored();
	}
	CurrentWeapon = Weapon;
	Weapon->SetOwner(GetOwner());
	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		Weapon->SetEquipped(PC->GetPawn(), true);
	}
	bAiming = false;
	SetObstruction(false);
	UpdateAimPresentation();
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::AddReserveAmmoAuthority(const FName AmmunitionType, const int32 Count)
{
	if (AmmunitionType.IsNone() || Count <= 0)
	{
		return;
	}
	for (FCountyReserveAmmo& Stack : ReserveAmmunition)
	{
		if (Stack.AmmunitionType == AmmunitionType)
		{
			const int32 Room = FMath::Max(0, MaximumReserveAmmoPerType - Stack.Count);
			Stack.Count += FMath::Min(Room, Count);
			return;
		}
	}
	FCountyReserveAmmo& NewStack = ReserveAmmunition.AddDefaulted_GetRef();
	NewStack.AmmunitionType = AmmunitionType;
	NewStack.Count = FMath::Clamp(Count, 0, MaximumReserveAmmoPerType);
}

int32 UCountyEquipmentComponent::ConsumeReserveAmmo(const FName AmmunitionType, const int32 Count)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Count <= 0)
	{
		return 0;
	}
	for (FCountyReserveAmmo& Stack : ReserveAmmunition)
	{
		if (Stack.AmmunitionType == AmmunitionType)
		{
			const int32 Consumed = FMath::Min(Stack.Count, Count);
			Stack.Count -= Consumed;
			return Consumed;
		}
	}
	return 0;
}

void UCountyEquipmentComponent::BroadcastEquipmentChanged()
{
	OnEquipmentChanged.Broadcast(CurrentWeapon, GetCurrentWeaponReserveAmmo());
}

bool UCountyEquipmentComponent::CanUseEquippedWeapon() const
{
	if (!IsControlledCharacterAlive())
	{
		return false;
	}
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	const ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	return Character && CurrentWeapon && CurrentWeapon->IsEquipped()
		&& Character->GetHealthComponent() && !Character->GetHealthComponent()->IsDead();
}

bool UCountyEquipmentComponent::IsControlledCharacterAlive() const
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	const ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	return Character && Character->GetHealthComponent() && !Character->GetHealthComponent()->IsDead();
}

