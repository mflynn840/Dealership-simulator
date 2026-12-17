// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyHealthComponent.h"

#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Net/UnrealNetwork.h"

UCountyHealthComponent::UCountyHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	const FName HeadBones[] = {TEXT("head"), TEXT("Head"), TEXT("head_l")};
	for (const FName BoneName : HeadBones)
	{
		BoneHitRegions.Add(BoneName, ECountyCharacterHitRegion::Head);
	}

	const FName TorsoBones[] = {TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("pelvis"), TEXT("root")};
	for (const FName BoneName : TorsoBones)
	{
		BoneHitRegions.Add(BoneName, ECountyCharacterHitRegion::Torso);
	}

	const FName ArmBones[] = {TEXT("clavicle_l"), TEXT("clavicle_r"), TEXT("upperarm_l"), TEXT("upperarm_r"),
		TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("hand_l"), TEXT("hand_r")};
	for (const FName BoneName : ArmBones)
	{
		BoneHitRegions.Add(BoneName, ECountyCharacterHitRegion::Arms);
	}

	const FName LegBones[] = {TEXT("thigh_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("calf_r"),
		TEXT("foot_l"), TEXT("foot_r"), TEXT("ball_l"), TEXT("ball_r")};
	for (const FName BoneName : LegBones)
	{
		BoneHitRegions.Add(BoneName, ECountyCharacterHitRegion::Legs);
	}
}

void UCountyHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCountyHealthComponent, CurrentHealth);
	DOREPLIFETIME(UCountyHealthComponent, bDeathEventFired);
	DOREPLIFETIME(UCountyHealthComponent, LastDeathEvent);
}

void UCountyHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureInitialized();
}

float UCountyHealthComponent::GetNormalizedHealth() const
{
	return MaximumHealth > 0 ? static_cast<float>(CurrentHealth) / static_cast<float>(MaximumHealth) : 0.0f;
}

bool UCountyHealthComponent::ApplyDamage(FCountyDamageEvent DamageEvent)
{
	if (!HasMutationAuthority() || bInvulnerable || bDeathEventFired || DamageEvent.DamageAmount <= 0)
	{
		return false;
	}
	EnsureInitialized();

	DamageEvent.HitRegion = ResolveHitRegion(DamageEvent.HitBone);
	const float ConfiguredResistance = DamageResistance.FindRef(DamageEvent.Category);
	const float Resistance = FMath::IsFinite(ConfiguredResistance) ? FMath::Clamp(ConfiguredResistance, 0.0f, 1.0f) : 0.0f;
	const float ConfiguredRegionMultiplier = GetHitRegionMultiplier(DamageEvent.HitRegion);
	const double RegionMultiplier = FMath::IsFinite(ConfiguredRegionMultiplier) ? FMath::Max(0.0f, ConfiguredRegionMultiplier) : 0.0;
	const double ScaledDamage = static_cast<double>(DamageEvent.DamageAmount) * RegionMultiplier * (1.0 - Resistance);
	const double ClampedDamage = FMath::Clamp(ScaledDamage + 0.5, 0.0, static_cast<double>(MaximumHealth));
	DamageEvent.AppliedDamage = static_cast<int32>(ClampedDamage);
	if (DamageEvent.AppliedDamage <= 0)
	{
		return false;
	}

	DamageEvent.TimestampSeconds = DamageEvent.TimestampSeconds > 0.0 ? DamageEvent.TimestampSeconds : GetEventTimestamp();
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageEvent.AppliedDamage, 0, MaximumHealth);
	DamageEvent.AppliedDamage = PreviousHealth - CurrentHealth;
	if (DamageEvent.AppliedDamage <= 0)
	{
		return false;
	}

	FCountyHealthChange Change;
	Change.PreviousHealth = PreviousHealth;
	Change.CurrentHealth = CurrentHealth;
	Change.MaximumHealth = MaximumHealth;
	const bool bFatal = CurrentHealth == 0;
	if (bFatal)
	{
		bDeathEventFired = true;
		LastDeathEvent = DamageEvent;
		GetOwner()->ForceNetUpdate();
	}
	OnDamageReceived.Broadcast(DamageEvent);
	OnHealthChanged.Broadcast(Change);
	if (bFatal)
	{
		OnDeath.Broadcast(DamageEvent);
	}
	return true;
}

bool UCountyHealthComponent::ApplyHealing(const int32 HealingAmount, AActor* Healer)
{
	(void)Healer;
	if (!HasMutationAuthority() || bDeathEventFired || HealingAmount <= 0)
	{
		return false;
	}
	EnsureInitialized();
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = static_cast<int32>(FMath::Clamp(
		static_cast<int64>(CurrentHealth) + static_cast<int64>(HealingAmount),
		static_cast<int64>(0),
		static_cast<int64>(MaximumHealth)));
	if (CurrentHealth == PreviousHealth)
	{
		return false;
	}

	FCountyHealthChange Change;
	Change.PreviousHealth = PreviousHealth;
	Change.CurrentHealth = CurrentHealth;
	Change.MaximumHealth = MaximumHealth;
	OnHealthChanged.Broadcast(Change);
	return true;
}

bool UCountyHealthComponent::ResetHealth()
{
	if (!HasMutationAuthority())
	{
		return false;
	}
	EnsureInitialized();
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Max(1, MaximumHealth);
	bDeathEventFired = false;
	LastDeathEvent = FCountyDamageEvent();
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
	if (PreviousHealth != CurrentHealth)
	{
		FCountyHealthChange Change;
		Change.PreviousHealth = PreviousHealth;
		Change.CurrentHealth = CurrentHealth;
		Change.MaximumHealth = MaximumHealth;
		OnHealthChanged.Broadcast(Change);
	}
	return true;
}

bool UCountyHealthComponent::RestoreSavedHealth(const int32 SavedHealth)
{
	if (!HasMutationAuthority() || IsDead() || SavedHealth <= 0)
	{
		return false;
	}
	EnsureInitialized();
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Min(SavedHealth, MaximumHealth);
	if (CurrentHealth != PreviousHealth)
	{
		GetOwner()->ForceNetUpdate();
		OnRep_CurrentHealth(PreviousHealth);
	}
	return true;
}

bool UCountyHealthComponent::RestoreSavedNpcDeath()
{
	if (!HasMutationAuthority() || IsDead())
	{
		return false;
	}
	EnsureInitialized();
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = 0;
	bDeathEventFired = true;
	LastDeathEvent = FCountyDamageEvent();
	LastDeathEvent.TimestampSeconds = FMath::Max(GetEventTimestamp(), UE_DOUBLE_SMALL_NUMBER);
	LastDeathEvent.bRestoredFromSave = true;
	GetOwner()->ForceNetUpdate();
	OnRep_CurrentHealth(PreviousHealth);
	OnDeath.Broadcast(LastDeathEvent);
	return true;
}

void UCountyHealthComponent::SetInvulnerable(const bool bNewInvulnerable)
{
	if (HasMutationAuthority())
	{
		bInvulnerable = bNewInvulnerable;
	}
}

void UCountyHealthComponent::SetDamageResistance(const ECountyDamageCategory Category, const float Resistance)
{
	if (HasMutationAuthority())
	{
		DamageResistance.Add(Category, FMath::Clamp(Resistance, 0.0f, 1.0f));
	}
}

ECountyCharacterHitRegion UCountyHealthComponent::ResolveHitRegion(const FName BoneName) const
{
	if (const ECountyCharacterHitRegion* Region = BoneHitRegions.Find(BoneName))
	{
		return *Region;
	}
	return ECountyCharacterHitRegion::Torso;
}

float UCountyHealthComponent::GetHitRegionMultiplier(const ECountyCharacterHitRegion HitRegion) const
{
	switch (HitRegion)
	{
	case ECountyCharacterHitRegion::Head: return FMath::Max(0.0f, HeadDamageMultiplier);
	case ECountyCharacterHitRegion::Arms: return FMath::Max(0.0f, ArmDamageMultiplier);
	case ECountyCharacterHitRegion::Legs: return FMath::Max(0.0f, LegDamageMultiplier);
	case ECountyCharacterHitRegion::Torso:
	default: return FMath::Max(0.0f, TorsoDamageMultiplier);
	}
}

bool UCountyHealthComponent::HasMutationAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}

void UCountyHealthComponent::EnsureInitialized()
{
	MaximumHealth = FMath::Max(1, MaximumHealth);
	if (!bInitializedForPlay)
	{
		CurrentHealth = MaximumHealth;
		bInitializedForPlay = true;
	}
	else
	{
		CurrentHealth = FMath::Clamp(CurrentHealth, 0, MaximumHealth);
	}
}

double UCountyHealthComponent::GetEventTimestamp() const
{
	if (const UWorld* World = GetWorld())
	{
		return static_cast<double>(World->GetTimeSeconds());
	}
	return FPlatformTime::Seconds();
}

void UCountyHealthComponent::OnRep_CurrentHealth(const int32 PreviousHealth)
{
	FCountyHealthChange Change;
	Change.PreviousHealth = PreviousHealth;
	Change.CurrentHealth = CurrentHealth;
	Change.MaximumHealth = MaximumHealth;
	OnHealthChanged.Broadcast(Change);
}

void UCountyHealthComponent::OnRep_LastDeathEvent()
{
	if (LastDeathEvent.TimestampSeconds > LastObservedDeathTimestamp
		&& (LastDeathEvent.AppliedDamage > 0 || LastDeathEvent.bRestoredFromSave))
	{
		LastObservedDeathTimestamp = LastDeathEvent.TimestampSeconds;
		if (LastDeathEvent.AppliedDamage > 0)
		{
			OnDamageReceived.Broadcast(LastDeathEvent);
		}
		OnDeath.Broadcast(LastDeathEvent);
	}
}
