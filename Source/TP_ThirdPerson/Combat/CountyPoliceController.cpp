// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyPoliceController.h"

#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TP_ThirdPersonCharacter.h"

ACountyPoliceController::ACountyPoliceController()
{
	PrimaryActorTick.bCanEverTick = true;
	bSetControlRotationFromPawnOrientation = false;
}

void ACountyPoliceController::SetTargetSuspect(AActor* InSuspect)
{
	TargetSuspect = InSuspect;
}

void ACountyPoliceController::SetAssignedWeapon(ACountyFirearm* InWeapon)
{
	AssignedWeapon = InWeapon;
}

void ACountyPoliceController::ReleaseAssignedWeapon()
{
	if (HasAuthority())
	{
		if (ACountyFirearm* Weapon = ResolveWeapon())
		{
			Weapon->CancelReload();
			Weapon->StopFiring(false);
			Weapon->DropToWorld();
		}
		AssignedWeapon.Reset();
		TargetSuspect.Reset();
	}
}

ACountyFirearm* ACountyPoliceController::ResolveWeapon()
{
	if (AssignedWeapon.IsValid())
	{
		return AssignedWeapon.Get();
	}
	if (APawn* OfficerPawn = GetPawn())
	{
		TArray<AActor*> Attached;
		OfficerPawn->GetAttachedActors(Attached);
		for (AActor* Actor : Attached)
		{
			if (ACountyFirearm* Firearm = Cast<ACountyFirearm>(Actor))
			{
				AssignedWeapon = Firearm;
				return Firearm;
			}
		}
	}
	return nullptr;
}

void ACountyPoliceController::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ATP_ThirdPersonCharacter* Officer = Cast<ATP_ThirdPersonCharacter>(GetPawn());
	if (!IsValid(Officer) || (Officer->GetHealthComponent() && Officer->GetHealthComponent()->IsDead()))
	{
		if (ACountyFirearm* Weapon = ResolveWeapon())
		{
			Weapon->UpdateAimingPresentation(nullptr, false, false);
		}
		SetActorTickEnabled(false);
		return;
	}

	AActor* Suspect = TargetSuspect.Get();
	if (!IsValid(Suspect))
	{
		Suspect = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
		TargetSuspect = Suspect;
	}
	if (!IsValid(Suspect))
	{
		return;
	}
	if (const UCountyHealthComponent* SuspectHealth = Suspect->FindComponentByClass<UCountyHealthComponent>())
	{
		if (SuspectHealth->IsDead())
		{
			if (ACountyFirearm* Weapon = ResolveWeapon())
			{
				Weapon->UpdateAimingPresentation(Officer, false, false, DeltaSeconds);
			}
			return;
		}
	}

	const FVector OfficerLocation = Officer->GetActorLocation();
	const FVector SuspectLocation = Suspect->GetActorLocation();
	FVector ToSuspect = SuspectLocation - OfficerLocation;
	const float Distance = ToSuspect.Size();
	FVector HorizontalDir(ToSuspect.X, ToSuspect.Y, 0.0f);
	if (!HorizontalDir.Normalize())
	{
		HorizontalDir = Officer->GetActorForwardVector();
	}

	FRotator AimRotation = (SuspectLocation + FVector(0.0f, 0.0f, 35.0f)
		- (OfficerLocation + FVector(0.0f, 0.0f, 38.0f))).Rotation();
	AimRotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(AimRotation.Pitch), -45.0f, 45.0f);
	AimRotation.Roll = 0.0f;
	SetControlRotation(AimRotation);
	Officer->SetActorRotation(FRotator(0.0f, AimRotation.Yaw, 0.0f));
	if (UCharacterMovementComponent* Movement = Officer->GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}

	// Move into engagement range without relying on pre-baked NavMesh coverage across roads.
	if (Distance > 1100.0f)
	{
		FVector MoveDir = HorizontalDir;
		if (Officer->GetVelocity().Size2D() < 25.0f)
		{
			StrafeSwitchTimer += DeltaSeconds;
			if (StrafeSwitchTimer > 1.2f)
			{
				StrafeSwitchTimer = 0.0f;
				StrafeSign *= -1.0f;
			}
			MoveDir = (HorizontalDir + Officer->GetActorRightVector() * (0.55f * StrafeSign)).GetSafeNormal();
		}
		Officer->AddMovementInput(MoveDir, 1.0f);
	}

	ACountyFirearm* Weapon = ResolveWeapon();
	if (!Weapon)
	{
		return;
	}
	const bool bShouldAim = Distance <= 4500.0f;
	Weapon->UpdateAimingPresentation(Officer, bShouldAim, false, DeltaSeconds);

	FireCooldownRemaining -= DeltaSeconds;
	if (FireCooldownRemaining > 0.0f || Distance > 3800.0f)
	{
		return;
	}

	if (Weapon->GetMagazineAmmo() <= 0)
	{
		Weapon->BeginReload();
		Weapon->CompleteReload(60);
		FireCooldownRemaining = 1.4f;
		return;
	}

	FCollisionQueryParams LineParams(SCENE_QUERY_STAT(CountyPoliceLOS), true, Officer);
	LineParams.AddIgnoredActor(Weapon);
	FHitResult Hit;
	const FVector EyeLocation = OfficerLocation + FVector(0.0f, 0.0f, 60.0f);
	const FVector TargetAim = SuspectLocation + FVector(0.0f, 0.0f, 40.0f);
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, EyeLocation, TargetAim, ECC_Visibility, LineParams)
		&& Hit.GetActor() != Suspect;
	if (!bBlocked)
	{
		bool bObstructed = false;
		const bool bMoving = Officer->GetVelocity().Size2D() > 15.0f;
		Weapon->TryFireByController(this, true, bMoving, 0, bObstructed);
	}
	FireCooldownRemaining = FMath::FRandRange(0.55f, 0.95f);
}
