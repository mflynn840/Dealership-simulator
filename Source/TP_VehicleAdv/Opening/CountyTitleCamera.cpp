// Copyright Epic Games, Inc. All Rights Reserved.

#include "Opening/CountyTitleCamera.h"

#include "Camera/CameraComponent.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"

namespace
{
	constexpr double MoveDuration = 42.0;
}

ACountyTitleCamera::ACountyTitleCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	GetCameraComponent()->SetFieldOfView(58.f);
	GetCameraComponent()->SetConstraintAspectRatio(false);
}

FTransform ACountyTitleCamera::GetScenicTransform(double Seconds)
{
	const double Phase = Seconds * UE_TWO_PI / MoveDuration;
	const FVector Landmark = UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() + FVector(0, 260, 590);
	const FVector Camera = Landmark + FVector(3200, -1000 + 690 * FMath::Sin(Phase), 1060 + 135 * FMath::Cos(Phase));
	const FVector Right = FVector::CrossProduct(FVector::UpVector, (Landmark - Camera).GetSafeNormal2D());
	const FVector Framing = Landmark - Right * 980.0;
	return FTransform((Framing - Camera).Rotation(), Camera);
}

void ACountyTitleCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedSeconds = FMath::Fmod(ElapsedSeconds + DeltaSeconds, MoveDuration);
	SetActorTransform(GetScenicTransform(ElapsedSeconds));
}
