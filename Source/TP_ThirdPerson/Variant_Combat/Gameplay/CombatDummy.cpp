// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "CombatDummy.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "Combat/CountyDamageTypes.h"
#include "Combat/CountyHealthComponent.h"

ACombatDummy::ACombatDummy()
{
 	PrimaryActorTick.bCanEverTick = true;

	// create the root
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// create the base plate
	BasePlate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base Plate"));
	BasePlate->SetupAttachment(RootComponent);

	// create the dummy
	Dummy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dummy"));
	Dummy->SetupAttachment(RootComponent);

	Dummy->SetSimulatePhysics(true);

	// create the physics constraint
	PhysicsConstraint = CreateDefaultSubobject<UPhysicsConstraintComponent>(TEXT("Physics Constraint"));
	PhysicsConstraint->SetupAttachment(RootComponent);

	PhysicsConstraint->SetConstrainedComponents(BasePlate, NAME_None, Dummy, NAME_None);

	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("Health"));
	HealthComponent->OnDeath.AddUniqueDynamic(this, &ACombatDummy::HandleHealthDeath);
}

void ACombatDummy::ApplyDamage(float Damage, AActor* DamageCauser, const FVector& DamageLocation, const FVector& DamageImpulse)
{
	FCountyDamageEvent DamageEvent;
	DamageEvent.DamageAmount = FMath::IsFinite(Damage)
		? static_cast<int32>(FMath::Clamp(static_cast<double>(Damage) + 0.5, 0.0, static_cast<double>(TNumericLimits<int32>::Max())))
		: 0;
	DamageEvent.Category = ECountyDamageCategory::Melee;
	DamageEvent.DamageInstigator = DamageCauser ? DamageCauser->GetInstigator() : nullptr;
	DamageEvent.DamageCauser = DamageCauser;
	DamageEvent.HitLocation = DamageLocation;
	DamageEvent.HitDirection = DamageImpulse.GetSafeNormal();
	if (!HealthComponent || !HealthComponent->ApplyDamage(DamageEvent))
	{
		return;
	}

	// apply impulse to the dummy
	Dummy->AddImpulseAtLocation(DamageImpulse, DamageLocation);

	// call the BP handler
	BP_OnDummyDamaged(DamageLocation, DamageImpulse.GetSafeNormal());
}

void ACombatDummy::HandleDeath()
{
	if (PhysicsConstraint)
	{
		PhysicsConstraint->BreakConstraint();
	}
}

void ACombatDummy::ApplyHealing(float Healing, AActor* Healer)
{
	if (HealthComponent && FMath::IsFinite(Healing))
	{
		const int32 HealingAmount = static_cast<int32>(FMath::Clamp(
			static_cast<double>(Healing) + 0.5,
			0.0,
			static_cast<double>(TNumericLimits<int32>::Max())));
		HealthComponent->ApplyHealing(HealingAmount, Healer);
	}
}

void ACombatDummy::HandleHealthDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	(void)FatalDamageEvent;
	HandleDeath();
}

void ACombatDummy::NotifyDanger(const FVector& DangerLocation, AActor* DangerSource)
{
	// unused
}
