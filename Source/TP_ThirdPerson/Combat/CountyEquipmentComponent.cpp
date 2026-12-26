// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyEquipmentComponent.h"

#include "Camera/CameraComponent.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Character/CountyCharacterRetargetAnimInstance.h"
#include "Combat/CountyDamageTypes.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyHealthComponent.h"
#include "CountySimUI/LocalPresentationPreferences.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionShape.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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
		FTimerManagerTimerParameters AimTimerParameters;
		AimTimerParameters.bLoop = true;
		AimTimerParameters.bMaxOncePerFrame = true;
		PlayerController->GetWorldTimerManager().SetTimer(
			AimRefreshTimer, this, &UCountyEquipmentComponent::UpdateAimPresentation, 0.016f, AimTimerParameters);
	}
}

void UCountyEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeleeSwingTimer);
		World->GetTimerManager().ClearTimer(MeleeHitStopTimer);
		if (World->GetWorldSettings() && World->GetWorldSettings()->TimeDilation < 0.99f)
		{
			UGameplayStatics::SetGlobalTimeDilation(World, 1.0f);
		}
	}
	FinishMeleeSwingPresentation();
	ClearMeleeVisuals();
	Super::EndPlay(EndPlayReason);
}

void UCountyEquipmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, OwnedWeapons, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, CurrentWeapon, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, ReserveAmmunition, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, bAiming, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, bWeaponObstructed, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, SprintState, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UCountyEquipmentComponent, ActiveMeleeWeapon, COND_OwnerOnly);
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
	if (!GetOwner() || !GetOwner()->HasAuthority() || !IsControlledCharacterAlive() || !IsValid(Weapon) || Weapon->IsEquipped() || Weapon->bStored
		|| OwnedWeapons.Contains(Weapon) || OwnedWeapons.Num() >= MaximumWeaponCount || !Weapon->GetDefinition()
		|| !Weapon->GetDefinition()->IsDefinitionValid())
	{
		return false;
	}
	Weapon->SetOwner(GetOwner());
	Weapon->SetStored();
	AddReserveAmmoAuthority(Weapon->GetDefinition()->AmmunitionType, Weapon->ClaimStartingReserveAmmo());
	OwnedWeapons.Add(Weapon);
	if (!CurrentWeapon && !bRequireExplicitEquip && CanEquipWeapons())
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
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !CanEquipWeapons())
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
	if (!PC || !PC->IsLocalController() || (bNewAiming && (PC->IsMoveInputIgnored() || !CanUseEquippedWeapon())))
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
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	StopSprint();
	StoreCurrentWeapon();
}

void UCountyEquipmentComponent::SetSprintingRequested(const bool bRequested)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (PC && PC->IsLocalController() && (!bRequested || !PC->IsMoveInputIgnored()))
	{
		ServerSetSprintingRequested(bRequested);
	}
}

void UCountyEquipmentComponent::ServerSetSprintingRequested_Implementation(const bool bRequested)
{
	if (!bRequested)
	{
		bSprintRequested = false;
		if (SprintState == ECountySprintState::Sprinting)
		{
			StopSprint();
		}
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (!Character || !Character->CanStartSprint())
	{
		return;
	}
	bSprintRequested = true;
	if (SprintState != ECountySprintState::Inactive)
	{
		return;
	}

	SprintCharacter = Character;
	if (CurrentWeapon)
	{
		SprintState = ECountySprintState::Holstering;
		CancelWeaponActions();
		const float Duration = CurrentWeapon->BeginHolster();
		GetWorld()->GetTimerManager().SetTimer(HolsterTimer, this, &UCountyEquipmentComponent::FinishSprintHolster, Duration, false);
		return;
	}
	FinishSprintHolster();
}

void UCountyEquipmentComponent::FinishSprintHolster()
{
	StoreCurrentWeapon();
	ATP_ThirdPersonCharacter* Character = SprintCharacter.Get();
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!bSprintRequested || !Character || !PC || PC->GetPawn() != Character || !Character->CanStartSprint())
	{
		StopSprint();
		return;
	}
	SprintState = ECountySprintState::Sprinting;
	Character->SetSprintingAuthority(true);
}

void UCountyEquipmentComponent::StopSprint()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(HolsterTimer);
	}
	if (ATP_ThirdPersonCharacter* Character = SprintCharacter.Get())
	{
		Character->SetSprintingAuthority(false);
	}
	SprintCharacter.Reset();
	bSprintRequested = false;
	SprintState = ECountySprintState::Inactive;
}

void UCountyEquipmentComponent::CancelWeaponActions()
{
	bAiming = false;
	ServerStopFire_Implementation();
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	}
	if (CurrentWeapon)
	{
		CurrentWeapon->CancelReload();
	}
}

void UCountyEquipmentComponent::StoreCurrentWeapon()
{
	CancelWeaponActions();
	bRequireExplicitEquip = true;
	if (CurrentWeapon)
	{
		CurrentWeapon->SetStored();
		CurrentWeapon = nullptr;
	}
	SetObstruction(false);
	BroadcastEquipmentChanged();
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
	StopSprint();
	CancelWeaponActions();
	bRequireExplicitEquip = false;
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
	if (!CurrentWeapon)
	{
		PerformMeleeAttack();
		return;
	}
	if (bTriggerHeld || !CanUseEquippedWeapon() || CurrentWeapon->GetFirearmState() == ECountyFirearmState::Reloading)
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
	if (!CanUseEquippedWeapon() || !CurrentWeapon->GetDefinition() || CurrentWeapon->GetFirearmState() == ECountyFirearmState::Reloading)
	{
		return;
	}
	ServerStopFire_Implementation();
	const FName AmmoType = CurrentWeapon->GetDefinition()->AmmunitionType;
	if (CurrentWeapon->GetMagazineAmmo() >= CurrentWeapon->GetEffectiveMagazineCapacity() || GetReserveAmmo(AmmoType) <= 0)
	{
		return;
	}
	CurrentWeapon->BeginReload();
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
	GetWorld()->GetTimerManager().SetTimer(
		ReloadTimer,
		this,
		&UCountyEquipmentComponent::CompleteReload,
		FMath::Max(0.1f, CurrentWeapon->GetEffectiveReloadDuration()),
		false);
}

void UCountyEquipmentComponent::ServerSelectWeaponSlot_Implementation(const int32 SlotIndex)
{
	if (!CanEquipWeapons() || !OwnedWeapons.IsValidIndex(SlotIndex) || OwnedWeapons[SlotIndex] == CurrentWeapon)
	{
		return;
	}
	CancelWeaponActions();
	EquipWeapon(OwnedWeapons[SlotIndex]);
}

void UCountyEquipmentComponent::ServerCycleWeapon_Implementation()
{
	if (OwnedWeapons.IsEmpty() || (CurrentWeapon && OwnedWeapons.Num() < 2))
	{
		return;
	}
	const int32 CurrentIndex = OwnedWeapons.IndexOfByKey(CurrentWeapon);
	ServerSelectWeaponSlot_Implementation((CurrentIndex + 1 + OwnedWeapons.Num()) % OwnedWeapons.Num());
}

void UCountyEquipmentComponent::ServerCycleFireMode_Implementation()
{
	if (CanUseEquippedWeapon())
	{
		CurrentWeapon->CycleFireMode();
		BroadcastEquipmentChanged();
	}
}

void UCountyEquipmentComponent::ServerDropCurrentWeapon_Implementation()
{
	if (!CanUseEquippedWeapon())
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
	if (!CanUseEquippedWeapon() || !CurrentWeapon->GetDefinition())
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
	ClientApplyRecoil(CurrentWeapon->GetEffectiveRecoilPitch(),
		FMath::FRandRange(-CurrentWeapon->GetEffectiveRecoilYaw(), CurrentWeapon->GetEffectiveRecoilYaw()));
	if (CurrentWeapon->GetMagazineAmmo() == 0)
	{
		ServerStopFire_Implementation();
	}
}

void UCountyEquipmentComponent::UpdateAimPresentation()
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (PC && PC->HasAuthority())
	{
		if ((!Character || !IsControlledCharacterAlive()) && (CurrentWeapon || SprintState != ECountySprintState::Inactive))
		{
			HolsterCurrentWeapon();
		}
		else if (SprintState != ECountySprintState::Inactive && SprintCharacter.Get() != Character)
		{
			HolsterCurrentWeapon();
		}
		else if (SprintState == ECountySprintState::Sprinting && Character->IsCrouched())
		{
			StopSprint();
		}
	}
	if (!Character)
	{
		UpdateAimCharacterRotation(nullptr, false);
		return;
	}
	if (CameraProfilePawn.Get() != Character)
	{
		CameraProfilePawn = Character;
		DefaultFollowFov = Character->GetFollowCamera()->FieldOfView;
		DefaultFirstPersonFov = Character->GetFirstPersonCamera()->FieldOfView;
		DefaultBoomLength = Character->GetCameraBoom()->TargetArmLength;
		DefaultBoomSocketOffset = Character->GetCameraBoom()->SocketOffset;
	}
	if (PC->IsLocalController())
	{
		if (const ULocalPresentationPreferences* Local = ULocalPresentationPreferences::Get(GetWorld()))
		{
			DefaultFollowFov = DefaultFirstPersonFov = Local->GetPreferences().FieldOfViewDegrees;
		}
	}

	UCountyFirearmDefinition* Definition = CurrentWeapon ? CurrentWeapon->GetDefinition() : nullptr;
	const bool bCanAim = bAiming && Definition && CanUseEquippedWeapon()
		&& CurrentWeapon->GetFirearmState() != ECountyFirearmState::Reloading;
	const bool bFirstPerson = Character->IsFirstPersonView();
	UpdateAimCharacterRotation(Character, bCanAim);
	if (bCanAim && bFirstPerson)
	{
		const float Magnification = FMath::Max(1.0f, CurrentWeapon->GetEffectiveScopeMagnification());
		const float TargetFov = FMath::Clamp(CurrentWeapon->GetEffectiveAimedFieldOfView() / Magnification, 18.0f, DefaultFirstPersonFov);
		const float CurrentFov = Character->GetFirstPersonCamera()->FieldOfView;
		Character->GetFirstPersonCamera()->SetFieldOfView(FMath::FInterpTo(CurrentFov, TargetFov, 0.016f, 16.0f));
	}
	else
	{
		const float CurrentFov = Character->GetFirstPersonCamera()->FieldOfView;
		Character->GetFirstPersonCamera()->SetFieldOfView(FMath::FInterpTo(CurrentFov, DefaultFirstPersonFov, 0.016f, 16.0f));
	}

	if (bCanAim && !bFirstPerson)
	{
		const float Magnification = FMath::Max(1.0f, CurrentWeapon->GetEffectiveScopeMagnification());
		const float TargetFov = FMath::Clamp(CurrentWeapon->GetEffectiveAimedFieldOfView() / FMath::Sqrt(Magnification), 32.0f, DefaultFollowFov);
		Character->GetFollowCamera()->SetFieldOfView(FMath::FInterpTo(Character->GetFollowCamera()->FieldOfView, TargetFov, 0.016f, 14.0f));
		Character->GetCameraBoom()->TargetArmLength = FMath::FInterpTo(Character->GetCameraBoom()->TargetArmLength, 200.0f, 0.016f, 14.0f);
		Character->GetCameraBoom()->SocketOffset = FMath::VInterpTo(Character->GetCameraBoom()->SocketOffset, FVector(0.0f, 56.0f, 38.0f), 0.016f, 14.0f);
		Character->GetCameraBoom()->bDoCollisionTest = true;
	}
	else
	{
		Character->GetFollowCamera()->SetFieldOfView(FMath::FInterpTo(Character->GetFollowCamera()->FieldOfView, DefaultFollowFov, 0.016f, 14.0f));
		Character->GetCameraBoom()->TargetArmLength = FMath::FInterpTo(Character->GetCameraBoom()->TargetArmLength, DefaultBoomLength, 0.016f, 14.0f);
		Character->GetCameraBoom()->SocketOffset = FMath::VInterpTo(Character->GetCameraBoom()->SocketOffset, DefaultBoomSocketOffset, 0.016f, 14.0f);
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
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanEquipWeapons() || !IsValid(Weapon) || !OwnedWeapons.Contains(Weapon))
	{
		return;
	}
	if (CurrentWeapon && CurrentWeapon != Weapon)
	{
		CurrentWeapon->CancelReload();
		CurrentWeapon->SetStored();
	}
	bRequireExplicitEquip = false;
	ClearMeleeVisuals();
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
	return CanEquipWeapons() && CurrentWeapon && CurrentWeapon->IsEquipped();
}

bool UCountyEquipmentComponent::CanEquipWeapons() const
{
	return SprintState == ECountySprintState::Inactive && IsControlledCharacterAlive();

}

bool UCountyEquipmentComponent::IsControlledCharacterAlive() const
{
	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	const ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	return Character && Character->GetHealthComponent() && !Character->GetHealthComponent()->IsDead();
}

bool UCountyEquipmentComponent::EquipWeaponFromCatalog(const FName WeaponId, const bool bReplaceCurrentIfFull)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanEquipWeapons() || WeaponId.IsNone())
	{
		return false;
	}
	UCountyFirearmDefinition* NewDef = UCountyFirearmDefinition::CreateArsenalDefinition(this, WeaponId);
	if (!NewDef || !NewDef->IsDefinitionValid())
	{
		return false;
	}

	UWorld* World = GetWorld();
	APawn* Pawn = Cast<APlayerController>(GetOwner()) ? Cast<APlayerController>(GetOwner())->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	if (OwnedWeapons.Num() >= MaximumWeaponCount && bReplaceCurrentIfFull)
	{
		ServerDropCurrentWeapon_Implementation();
	}
	FActorSpawnParameters SP;
	SP.Owner = GetOwner();
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyFirearm* NewWeapon = World->SpawnActor<ACountyFirearm>(
		ACountyFirearm::StaticClass(), Pawn->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f), FRotator::ZeroRotator, SP);
	if (!NewWeapon)
	{
		return false;
	}
	NewWeapon->SetDefinition(NewDef);
	if (!PickupWeapon(NewWeapon))
	{
		NewWeapon->Destroy();
		return false;
	}
	EquipWeapon(NewWeapon);
	return true;
}

void UCountyEquipmentComponent::CycleCurrentWeaponOptic()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanUseEquippedWeapon()) return;
	FCountyWeaponAttachmentLoadout Att = CurrentWeapon->GetAttachments();
	Att.Optic = static_cast<ECountyOpticAttachment>((static_cast<uint8>(Att.Optic) + 1) % 5);
	CurrentWeapon->SetAttachments(Att);
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::CycleCurrentWeaponMuzzle()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanUseEquippedWeapon()) return;
	FCountyWeaponAttachmentLoadout Att = CurrentWeapon->GetAttachments();
	Att.Muzzle = static_cast<ECountyMuzzleAttachment>((static_cast<uint8>(Att.Muzzle) + 1) % 4);
	CurrentWeapon->SetAttachments(Att);
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::CycleCurrentWeaponUnderbarrel()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanUseEquippedWeapon()) return;
	FCountyWeaponAttachmentLoadout Att = CurrentWeapon->GetAttachments();
	Att.Underbarrel = static_cast<ECountyUnderbarrelAttachment>((static_cast<uint8>(Att.Underbarrel) + 1) % 3);
	CurrentWeapon->SetAttachments(Att);
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::CycleCurrentWeaponMagazine()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !CanUseEquippedWeapon()) return;
	FCountyWeaponAttachmentLoadout Att = CurrentWeapon->GetAttachments();
	Att.Magazine = static_cast<ECountyMagazineAttachment>((static_cast<uint8>(Att.Magazine) + 1) % 3);
	CurrentWeapon->SetAttachments(Att);
	BroadcastEquipmentChanged();
}


FText UCountyEquipmentComponent::GetActiveMeleeDisplayName() const
{
	switch (ActiveMeleeWeapon)
	{
	case ECountyMeleeWeapon::Knife: return FText::FromString(TEXT("Combat Knife"));
	case ECountyMeleeWeapon::Axe:   return FText::FromString(TEXT("Fire Axe"));
	default:                        return FText::FromString(TEXT("Fists (Unarmed)"));
	}
}

void UCountyEquipmentComponent::SelectMeleeWeapon(const ECountyMeleeWeapon NewMelee)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || !PC->IsLocalController() || PC->IsMoveInputIgnored() || !IsControlledCharacterAlive())
	{
		return;
	}
	if (PC->HasAuthority())
	{
		ServerSelectMeleeWeapon_Implementation(NewMelee);
	}
	else
	{
		ServerSelectMeleeWeapon(NewMelee);
	}
}

void UCountyEquipmentComponent::ServerSelectMeleeWeapon_Implementation(const ECountyMeleeWeapon NewMelee)
{
	if (!CanEquipWeapons())
	{
		return;
	}
	ActiveMeleeWeapon = NewMelee;
	HolsterCurrentWeapon();
	RefreshMeleeVisualAttachment();
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::OnRep_MeleeWeapon()
{
	RefreshMeleeVisualAttachment();
	BroadcastEquipmentChanged();
}

void UCountyEquipmentComponent::ClearMeleeVisuals()
{
	ClearFirstPersonMeleeVisuals();
	for (UStaticMeshComponent* Comp : MeleeVisualParts)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	MeleeVisualParts.Reset();
	MeleeBasePartTransforms.Reset();
}

void UCountyEquipmentComponent::ClearFirstPersonMeleeVisuals()
{
	for (UStaticMeshComponent* Comp : FirstPersonMeleeParts)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	FirstPersonMeleeParts.Reset();
	if (IsValid(FirstPersonMeleePivot))
	{
		FirstPersonMeleePivot->DestroyComponent();
		FirstPersonMeleePivot = nullptr;
	}
}

void UCountyEquipmentComponent::EnsureFirstPersonMeleeVisuals(ATP_ThirdPersonCharacter* Character, const ECountyMeleeWeapon Weapon)
{
	ClearFirstPersonMeleeVisuals();
	if (!Character || !Character->GetFirstPersonCamera())
	{
		return;
	}
	UCameraComponent* Camera = Character->GetFirstPersonCamera();
	FirstPersonMeleePivot = NewObject<USceneComponent>(Character, TEXT("FirstPersonMeleePivot"), RF_Transient);
	if (!FirstPersonMeleePivot)
	{
		return;
	}
	FirstPersonMeleePivot->SetMobility(EComponentMobility::Movable);
	FirstPersonMeleePivot->SetupAttachment(Camera);
	FirstPersonMeleePivot->SetRelativeLocationAndRotation(FVector(42.0f, 16.0f, -18.0f), FRotator::ZeroRotator);
	FirstPersonMeleePivot->RegisterComponent();

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		return;
	}
	auto AddFPPart = [&](const FName Name, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Character, Name, RF_Transient);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Cube);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(false);
		Part->SetOnlyOwnerSee(true);
		Part->SetupAttachment(FirstPersonMeleePivot);
		Part->SetRelativeLocationAndRotation(Loc, Rot);
		Part->SetRelativeScale3D(Scale);
		Part->RegisterComponent();
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Part))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color);
				Part->SetMaterial(0, MID);
			}
		}
		FirstPersonMeleeParts.Add(Part);
	};

	if (Weapon == ECountyMeleeWeapon::Knife)
	{
		// Crisp tactical combat knife in camera space (pointing forward/up-left).
		AddFPPart(TEXT("FPKnifeGrip"),  FVector(0.f, 0.f, -2.f),   FRotator(38.f, 0.f, 0.f),  FVector(0.042f, 0.036f, 0.14f),  FLinearColor(0.08f, 0.08f, 0.09f));
		AddFPPart(TEXT("FPKnifeGuard"), FVector(4.f, 0.f, 4.f),    FRotator(38.f, 0.f, 0.f),  FVector(0.025f, 0.095f, 0.020f), FLinearColor(0.68f, 0.54f, 0.24f));
		AddFPPart(TEXT("FPKnifeBlade"), FVector(12.f, 0.f, 13.f),  FRotator(38.f, 0.f, 0.f),  FVector(0.012f, 0.038f, 0.24f),  FLinearColor(0.82f, 0.86f, 0.90f));
	}
	else if (Weapon == ECountyMeleeWeapon::Axe)
	{
		// Bold fireman axe in camera space (hickory handle + crimson wedge head + gleaming edge).
		AddFPPart(TEXT("FPAxeHandle"),  FVector(0.f, 0.f, 12.f),   FRotator(18.f, 0.f, 0.f),  FVector(0.044f, 0.034f, 0.62f),  FLinearColor(0.42f, 0.24f, 0.11f));
		AddFPPart(TEXT("FPAxeHead"),    FVector(12.f, 0.f, 38.f),  FRotator(18.f, 0.f, 0.f),  FVector(0.18f, 0.042f, 0.13f),   FLinearColor(0.72f, 0.10f, 0.09f));
		AddFPPart(TEXT("FPAxeEdge"),    FVector(21.f, 0.f, 39.f),  FRotator(18.f, 0.f, 0.f),  FVector(0.042f, 0.018f, 0.145f), FLinearColor(0.88f, 0.90f, 0.94f));
	}
	else
	{
		// Unarmed fist / forearm jab silhouette clearly visible in first-person combat!
		AddFPPart(TEXT("FPFistForearm"), FVector(-8.f, 0.f, -2.f), FRotator(0.f, 0.f, 0.f),   FVector(0.24f, 0.085f, 0.085f), FLinearColor(0.72f, 0.56f, 0.44f));
		AddFPPart(TEXT("FPFistKnuckles"), FVector(6.f, 0.f, 0.f),  FRotator(0.f, 0.f, 0.f),   FVector(0.11f, 0.105f, 0.095f), FLinearColor(0.68f, 0.51f, 0.40f));
		AddFPPart(TEXT("FPFistWrap"),    FVector(2.f, 0.f, 0.f),   FRotator(0.f, 0.f, 0.f),   FVector(0.09f, 0.095f, 0.092f), FLinearColor(0.14f, 0.14f, 0.16f));
	}
}

void UCountyEquipmentComponent::RefreshMeleeVisualAttachment()
{
	ClearMeleeVisuals();
	if (CurrentWeapon || ActiveMeleeWeapon == ECountyMeleeWeapon::Unarmed)
	{
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (!Character)
	{
		return;
	}
	USkeletalMeshComponent* HandOwner = Character->GetMesh();
	if (UCountyCharacterAppearanceComponent* App = Character->GetAppearanceComponent())
	{
		if (App->GetPresentationMesh())
		{
			HandOwner = App->GetPresentationMesh();
		}
	}
	if (!HandOwner)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		return;
	}
	auto AddPart = [&](const FName Name, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Character, Name);
		Part->SetStaticMesh(Cube);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetOwnerNoSee(Character->IsFirstPersonView());
		Part->SetupAttachment(HandOwner, TEXT("hand_r"));
		Part->SetRelativeLocationAndRotation(Loc, Rot);
		Part->SetRelativeScale3D(Scale);
		Part->RegisterComponent();
		if (BaseMat)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Part))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color);
				Part->SetMaterial(0, MID);
			}
		}
		MeleeVisualParts.Add(Part);
		MeleeBasePartTransforms.Add(FTransform(Rot, Loc, Scale));
	};
	if (ActiveMeleeWeapon == ECountyMeleeWeapon::Knife)
	{
		// Tactical combat knife: matte handle + brass guard + gleaming steel blade.
		AddPart(TEXT("MeleeKnifeGrip"),  FVector(4.f, 0.f, 0.f),    FRotator(0.f, 0.f, 0.f),  FVector(0.11f, 0.032f, 0.024f), FLinearColor(0.08f, 0.08f, 0.09f));
		AddPart(TEXT("MeleeKnifeGuard"), FVector(10.f, 0.f, 0.f),   FRotator(0.f, 0.f, 0.f),  FVector(0.015f, 0.085f, 0.028f), FLinearColor(0.62f, 0.50f, 0.24f));
		AddPart(TEXT("MeleeKnifeBlade"), FVector(21.f, 0.f, 0.f),   FRotator(0.f, 0.f, 0.f),  FVector(0.22f, 0.036f, 0.008f), FLinearColor(0.76f, 0.80f, 0.84f));
	}
	else if (ActiveMeleeWeapon == ECountyMeleeWeapon::Axe)
	{
		// Fireman / woodcutter axe: hickory handle + steel/red wedge axe head.
		AddPart(TEXT("MeleeAxeHandle"),  FVector(24.f, 0.f, 0.f),   FRotator(0.f, 0.f, 0.f),  FVector(0.62f, 0.042f, 0.028f), FLinearColor(0.38f, 0.22f, 0.10f));
		AddPart(TEXT("MeleeAxeHead"),    FVector(52.f, 5.f, 0.f),   FRotator(0.f, 0.f, 0.f),  FVector(0.12f, 0.18f, 0.034f), FLinearColor(0.68f, 0.12f, 0.10f));
		AddPart(TEXT("MeleeAxeEdge"),    FVector(52.f, 15.f, 0.f),  FRotator(0.f, 0.f, 0.f),  FVector(0.135f, 0.035f, 0.014f), FLinearColor(0.84f, 0.86f, 0.90f));
	}
}

void UCountyEquipmentComponent::ClientPlayMeleeSwing_Implementation(
	const ECountyMeleeWeapon Weapon,
	const int32 SwingVariant,
	const float Duration)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC || PC->HasAuthority())
	{
		return;
	}
	StartMeleeSwingPresentation(Weapon, SwingVariant, Duration);
}

void UCountyEquipmentComponent::StartMeleeSwingPresentation(
	const ECountyMeleeWeapon Weapon,
	const int32 SwingVariant,
	const float Duration)
{
	UWorld* World = GetWorld();
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (!World || !Character)
	{
		return;
	}
	ActiveSwingWeapon = Weapon;
	ActiveSwingVariant = SwingVariant;
	MeleeSwingElapsed = 0.0f;
	MeleeSwingDuration = FMath::Clamp(Duration, 0.22f, 0.60f);
	MeleeSwingCharacter = Character;
	bMeleeSwingActive = true;

	for (UStaticMeshComponent* Part : MeleeVisualParts)
	{
		if (IsValid(Part))
		{
			Part->SetOwnerNoSee(Character->IsFirstPersonView());
		}
	}
	if (Character->IsFirstPersonView() && PC->IsLocalController())
	{
		EnsureFirstPersonMeleeVisuals(Character, Weapon);
	}
	else
	{
		ClearFirstPersonMeleeVisuals();
	}

	World->GetTimerManager().ClearTimer(MeleeSwingTimer);
	World->GetTimerManager().SetTimer(
		MeleeSwingTimer, this, &UCountyEquipmentComponent::UpdateMeleeSwingPresentation, 0.016f, true);
	UpdateMeleeSwingPresentation();
}

void UCountyEquipmentComponent::UpdateMeleeArmIK(
	ATP_ThirdPersonCharacter* Character,
	const ECountyMeleeWeapon Weapon,
	const int32 SwingVariant,
	const float Alpha)
{
	if (!Character)
	{
		return;
	}
	UCountyCharacterAppearanceComponent* App = Character->GetAppearanceComponent();
	USkeletalMeshComponent* Mesh = App ? App->GetPresentationMesh() : nullptr;
	UCountyCharacterRetargetAnimInstance* Anim = Mesh
		? Cast<UCountyCharacterRetargetAnimInstance>(Mesh->GetAnimInstance())
		: nullptr;
	if (!Anim || !Mesh)
	{
		return;
	}

	// Smooth 3-phase arc: quick windup (0..0.22), snappy strike (0.22..0.52), follow-through & recover (0.52..1.0).
	float Strike = 0.0f;
	float Windup = 0.0f;
	if (Alpha < 0.22f)
	{
		Windup = FMath::SmoothStep(0.0f, 1.0f, Alpha / 0.22f);
	}
	else if (Alpha < 0.52f)
	{
		const float T = (Alpha - 0.22f) / 0.30f;
		Windup = 1.0f - T;
		Strike = FMath::InterpEaseOut(0.0f, 1.0f, T, 2.2f);
	}
	else
	{
		const float T = (Alpha - 0.52f) / 0.48f;
		Strike = 1.0f - FMath::SmoothStep(0.0f, 1.0f, T);
	}

	const FTransform MeshXform = Mesh->GetComponentTransform();
	const FVector Origin = Character->GetActorLocation() + FVector(0.0f, 0.0f, 34.0f);
	const FVector Fwd = Character->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = Character->GetActorRightVector().GetSafeNormal2D();
	const FVector Up = FVector::UpVector;

	FCountyWeaponPoseTargets Targets;
	Targets.bEnabled = true;
	Targets.bOverrideRightHandRotation = false;
	Targets.bOverrideLeftHandRotation = false;
	Targets.RightElbowPole = MeshXform.InverseTransformPosition(Origin + Right * 56.0f - Fwd * 22.0f - Up * 24.0f);
	Targets.LeftElbowPole = MeshXform.InverseTransformPosition(Origin - Right * 56.0f - Fwd * 22.0f - Up * 24.0f);

	if (Weapon == ECountyMeleeWeapon::Knife)
	{
		// Crisp horizontal slash right -> across chest to left!
		const FVector RestPos = Origin + Fwd * 24.0f + Right * 20.0f - Up * 4.0f;
		const FVector WindPos = Origin + Fwd * 16.0f + Right * 46.0f + Up * 10.0f;
		const FVector SlashPos = Origin + Fwd * 58.0f - Right * 28.0f - Up * 6.0f;
		const FVector WorldHand = RestPos + (WindPos - RestPos) * Windup + (SlashPos - RestPos) * Strike;
		Targets.RightHandTarget = MeshXform.InverseTransformPosition(WorldHand);
		Targets.bUseSupportHand = false;
	}
	else if (Weapon == ECountyMeleeWeapon::Axe)
	{
		// Dramatic overhead two-handed chop!
		const FVector RestR = Origin + Fwd * 28.0f + Right * 16.0f + Up * 4.0f;
		const FVector WindR = Origin + Fwd * 10.0f + Right * 14.0f + Up * 62.0f;
		const FVector ChopR = Origin + Fwd * 58.0f - Right * 4.0f - Up * 26.0f;
		const FVector WorldR = RestR + (WindR - RestR) * Windup + (ChopR - RestR) * Strike;
		Targets.RightHandTarget = MeshXform.InverseTransformPosition(WorldR);
		Targets.LeftHandTarget = MeshXform.InverseTransformPosition(WorldR - Right * 10.0f - Fwd * 6.0f - Up * 10.0f);
		Targets.bUseSupportHand = true;
	}
	else
	{
		// Alternating jab / hook punch!
		const bool bLeftJab = (SwingVariant % 2) == 1;
		const float SideSign = bLeftJab ? -1.0f : 1.0f;
		const FVector RestR = Origin + Fwd * 24.0f + Right * 20.0f - Up * 4.0f;
		const FVector RestL = Origin + Fwd * 24.0f - Right * 20.0f - Up * 4.0f;
		const FVector WindOffset = -Fwd * 12.0f + Right * (SideSign * 14.0f) - Up * 4.0f;
		const FVector JabOffset = Fwd * 46.0f - Right * (SideSign * 8.0f) + Up * 8.0f;
		const FVector ActiveOffset = WindOffset * Windup + JabOffset * Strike;
		Targets.bUseSupportHand = true;
		Targets.RightHandTarget = MeshXform.InverseTransformPosition(bLeftJab ? RestR : (RestR + ActiveOffset));
		Targets.LeftHandTarget = MeshXform.InverseTransformPosition(bLeftJab ? (RestL + ActiveOffset) : RestL);
	}
	Anim->SetMeleePoseTargets(Targets);
}

void UCountyEquipmentComponent::ClearMeleeArmIK(ATP_ThirdPersonCharacter* Character)
{
	if (!Character)
	{
		return;
	}
	if (UCountyCharacterAppearanceComponent* App = Character->GetAppearanceComponent())
	{
		if (USkeletalMeshComponent* Mesh = App->GetPresentationMesh())
		{
			if (UCountyCharacterRetargetAnimInstance* Anim = Cast<UCountyCharacterRetargetAnimInstance>(Mesh->GetAnimInstance()))
			{
				Anim->SetMeleePoseTargets(FCountyWeaponPoseTargets());
			}
		}
	}
}

void UCountyEquipmentComponent::UpdateMeleeSwingPresentation()
{
	UWorld* World = GetWorld();
	ATP_ThirdPersonCharacter* Character = MeleeSwingCharacter.Get();
	if (!World || !Character || !bMeleeSwingActive)
	{
		FinishMeleeSwingPresentation();
		return;
	}

	MeleeSwingElapsed += 0.016f;
	const float Alpha = FMath::Clamp(MeleeSwingElapsed / FMath::Max(0.1f, MeleeSwingDuration), 0.0f, 1.0f);
	UpdateMeleeArmIK(Character, ActiveSwingWeapon, ActiveSwingVariant, Alpha);

	// 3-phase swing envelope: windup (-1..0), forward strike (0..+1), smooth recover.
	float SwingArc = 0.0f;
	if (Alpha < 0.22f)
	{
		SwingArc = -0.45f * FMath::SmoothStep(0.0f, 1.0f, Alpha / 0.22f);
	}
	else if (Alpha < 0.52f)
	{
		const float T = (Alpha - 0.22f) / 0.30f;
		SwingArc = FMath::Lerp(-0.45f, 1.0f, FMath::InterpEaseOut(0.0f, 1.0f, T, 2.4f));
	}
	else
	{
		const float T = (Alpha - 0.52f) / 0.48f;
		SwingArc = FMath::Lerp(1.0f, 0.0f, FMath::SmoothStep(0.0f, 1.0f, T));
	}

	// Animate 1st-person camera-space pivot crisply across view.
	if (IsValid(FirstPersonMeleePivot))
	{
		if (ActiveSwingWeapon == ECountyMeleeWeapon::Knife)
		{
			// Horizontal slash sweeping right-to-left across the screen!
			const FVector Loc(42.0f + FMath::Max(0.0f, SwingArc) * 14.0f, 18.0f - SwingArc * 34.0f, -14.0f - FMath::Max(0.0f, SwingArc) * 8.0f);
			const FRotator Rot(SwingArc * -12.0f, SwingArc * -78.0f, SwingArc * -55.0f);
			FirstPersonMeleePivot->SetRelativeLocationAndRotation(Loc, Rot);
		}
		else if (ActiveSwingWeapon == ECountyMeleeWeapon::Axe)
		{
			// Overhead windup & heavy downward chop!
			const FVector Loc(38.0f + FMath::Max(0.0f, SwingArc) * 16.0f, 14.0f - SwingArc * 10.0f, -16.0f - SwingArc * 26.0f + (SwingArc < 0.0f ? -SwingArc * 44.0f : 0.0f));
			const FRotator Rot(SwingArc * -78.0f, SwingArc * -16.0f, SwingArc * -10.0f);
			FirstPersonMeleePivot->SetRelativeLocationAndRotation(Loc, Rot);
		}
		else
		{
			// Punch jab / hook alternating right & left fists!
			const bool bLeftJab = (ActiveSwingVariant % 2) == 1;
			const float SideSign = bLeftJab ? -1.0f : 1.0f;
			const FVector Loc(34.0f + SwingArc * 32.0f, SideSign * (20.0f - FMath::Max(0.0f, SwingArc) * 12.0f), -16.0f + FMath::Max(0.0f, SwingArc) * 10.0f);
			const FRotator Rot(SwingArc * 12.0f, SideSign * (-SwingArc * 22.0f), SideSign * (SwingArc * 30.0f));
			FirstPersonMeleePivot->SetRelativeLocationAndRotation(Loc, Rot);
		}
	}

	// Animate 3rd-person weapon mesh arc relative to hand_r socket!
	const FRotator PartSwingRot = (ActiveSwingWeapon == ECountyMeleeWeapon::Axe)
		? FRotator(SwingArc * -58.0f, 0.0f, 0.0f)
		: FRotator(SwingArc * -14.0f, SwingArc * -62.0f, SwingArc * -20.0f);
	const FVector PartSwingOffset = (ActiveSwingWeapon == ECountyMeleeWeapon::Axe)
		? FVector(FMath::Max(0.0f, SwingArc) * 8.0f, 0.0f, SwingArc * -10.0f)
		: FVector(FMath::Max(0.0f, SwingArc) * 10.0f, SwingArc * -10.0f, 0.0f);
	for (int32 i = 0; i < MeleeVisualParts.Num() && i < MeleeBasePartTransforms.Num(); ++i)
	{
		if (UStaticMeshComponent* Part = MeleeVisualParts[i].Get())
		{
			Part->SetOwnerNoSee(Character->IsFirstPersonView());
			const FTransform& Base = MeleeBasePartTransforms[i];
			const FVector NewLoc = PartSwingRot.RotateVector(Base.GetLocation()) + PartSwingOffset;
			const FQuat NewRot = PartSwingRot.Quaternion() * Base.GetRotation();
			Part->SetRelativeLocationAndRotation(NewLoc, NewRot.Rotator());
		}
	}

	if (Alpha >= 1.0f)
	{
		FinishMeleeSwingPresentation();
	}
}

void UCountyEquipmentComponent::FinishMeleeSwingPresentation()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeleeSwingTimer);
	}
	bMeleeSwingActive = false;
	ClearFirstPersonMeleeVisuals();
	ClearMeleeArmIK(MeleeSwingCharacter.Get());
	MeleeSwingCharacter.Reset();
	for (int32 i = 0; i < MeleeVisualParts.Num() && i < MeleeBasePartTransforms.Num(); ++i)
	{
		if (UStaticMeshComponent* Part = MeleeVisualParts[i].Get())
		{
			const FTransform& Base = MeleeBasePartTransforms[i];
			Part->SetRelativeLocationAndRotation(Base.GetLocation(), Base.GetRotation().Rotator());
		}
	}
}

void UCountyEquipmentComponent::PerformMeleeAttack()
{
	UWorld* World = GetWorld();
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	if (!World || !PC || !Character || !CanEquipWeapons())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Now < NextMeleeAttackTime)
	{
		return;
	}
	float Cooldown = 0.36f;
	float SwingDuration = 0.30f;
	float Reach = 185.0f;
	float Damage = 25.0f;
	const TCHAR* Kind = TEXT("melee_punch");
	if (ActiveMeleeWeapon == ECountyMeleeWeapon::Knife)
	{
		Cooldown = 0.32f; SwingDuration = 0.32f; Reach = 215.0f; Damage = 45.0f; Kind = TEXT("melee_knife");
	}
	else if (ActiveMeleeWeapon == ECountyMeleeWeapon::Axe)
	{
		Cooldown = 0.62f; SwingDuration = 0.42f; Reach = 260.0f; Damage = 75.0f; Kind = TEXT("melee_axe");
	}
	NextMeleeAttackTime = Now + Cooldown;
	const int32 Variant = MeleeSwingCounter++;

	// Play crisp visible swing animation in BOTH 1st-person and 3rd-person!
	StartMeleeSwingPresentation(ActiveMeleeWeapon, Variant, SwingDuration);
	if (!PC->IsLocalController())
	{
		ClientPlayMeleeSwing(ActiveMeleeWeapon, Variant, SwingDuration);
	}

	FVector EyeLoc;
	FRotator EyeRot;
	PC->GetPlayerViewPoint(EyeLoc, EyeRot);
	const FVector Dir = EyeRot.Vector().GetSafeNormal();
	const FVector TraceEnd = EyeLoc + Dir * Reach;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyMeleeSwing), false, Character);

	// Sweep both ECC_Pawn and ECC_GameTraceChannel1 so skeletal meshes AND capsules are reliably hit!
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, EyeLoc, TraceEnd, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(38.0f), Params);
	if (Hits.IsEmpty())
	{
		World->SweepMultiByChannel(Hits, EyeLoc, TraceEnd, FQuat::Identity, ECC_GameTraceChannel1, FCollisionShape::MakeSphere(38.0f), Params);
	}
	FHitResult BestHit;
	bool bFoundHit = false;
	for (const FHitResult& Candidate : Hits)
	{
		AActor* HitActor = Candidate.GetActor();
		if (!IsValid(HitActor) || HitActor == Character)
		{
			continue;
		}
		if (HitActor->FindComponentByClass<UCountyHealthComponent>())
		{
			BestHit = Candidate;
			bFoundHit = true;
			break;
		}
		if (!bFoundHit)
		{
			BestHit = Candidate;
			bFoundHit = true;
		}
	}

	// Subtle camera punch kick (stronger on hit!).
	const float BasePitchKick = ActiveMeleeWeapon == ECountyMeleeWeapon::Axe ? 2.6f : 1.1f;
	const float BaseYawKick = ActiveMeleeWeapon == ECountyMeleeWeapon::Knife ? -1.4f : ((Variant % 2 == 1) ? -0.9f : 0.9f);
	ClientApplyRecoil(bFoundHit ? BasePitchKick * 1.35f : BasePitchKick, bFoundHit ? BaseYawKick * 1.25f : BaseYawKick);

	if (bFoundHit && IsValid(BestHit.GetActor()))
	{
		AActor* Victim = BestHit.GetActor();
		if (UCountyPlayerLifeSubsystem* Life = World->GetSubsystem<UCountyPlayerLifeSubsystem>())
		{
			Damage *= Life->GetMeleeDamageMultiplier();
		}

		int32 AppliedDamage = 0;
		bool bKilledTarget = false;
		if (UCountyHealthComponent* Health = Victim->FindComponentByClass<UCountyHealthComponent>())
		{
			// Route melee damage directly through UCountyHealthComponent so NPCs actually die!
			FCountyDamageEvent DamageEvent;
			DamageEvent.DamageAmount = FMath::Max(1, FMath::RoundToInt(Damage));
			DamageEvent.Category = ECountyDamageCategory::Melee;
			DamageEvent.DamageInstigator = Character;
			DamageEvent.DamageCauser = Character;
			DamageEvent.HitLocation = BestHit.ImpactPoint.IsZero() ? Victim->GetActorLocation() : FVector(BestHit.ImpactPoint);
			DamageEvent.HitDirection = Dir;
			DamageEvent.HitComponent = BestHit.GetComponent();
			DamageEvent.HitBone = BestHit.BoneName;
			const int32 HealthBefore = Health->GetCurrentHealth();
			if (Health->ApplyDamage(DamageEvent))
			{
				AppliedDamage = HealthBefore - Health->GetCurrentHealth();
				bKilledTarget = Health->IsDead();
			}
		}
		else
		{
			// Fallback for non-County damageables (dummies, destructible boxes).
			UGameplayStatics::ApplyPointDamage(Victim, Damage, Dir, BestHit, PC, Character, UDamageType::StaticClass());
			AppliedDamage = FMath::RoundToInt(Damage);
		}

		// Crisp Hit Stop feel on melee impact (safe timer handle + weak world pointer!).
		if (ActiveMeleeWeapon == ECountyMeleeWeapon::Axe || ActiveMeleeWeapon == ECountyMeleeWeapon::Knife || bKilledTarget)
		{
			UGameplayStatics::SetGlobalTimeDilation(World, ActiveMeleeWeapon == ECountyMeleeWeapon::Axe ? 0.22f : 0.35f);
			TWeakObjectPtr<UWorld> WeakWorld = World;
			World->GetTimerManager().ClearTimer(MeleeHitStopTimer);
			World->GetTimerManager().SetTimer(MeleeHitStopTimer, [WeakWorld]()
			{
				if (WeakWorld.IsValid())
				{
					UGameplayStatics::SetGlobalTimeDilation(WeakWorld.Get(), 1.0f);
				}
			}, 0.014f, false);
		}

		if (UCountyCombatSubsystem* Combat = World->GetSubsystem<UCountyCombatSubsystem>())
		{
			if (AppliedDamage > 0)
			{
				Combat->BroadcastHitFeedback(Character, AppliedDamage, bKilledTarget);
			}
			Combat->ReportInjuryIncident(Victim, Character, BestHit.ImpactPoint,
				FString::Printf(TEXT("%s_%lld"), Kind, static_cast<long long>(Now * 100.0)), bKilledTarget);
		}
		UE_LOG(LogTemp, Display, TEXT("CountyMelee: %s hit %s for %d damage (killed=%d)."),
			Kind, *GetNameSafe(Victim), AppliedDamage, bKilledTarget ? 1 : 0);
	}
}
