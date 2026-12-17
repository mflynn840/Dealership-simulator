// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/CinematicCameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

ACinematicCameraActor::ACinematicCameraActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(RootSceneComponent);
	CameraComponent->FieldOfView = FieldOfView;
	CameraComponent->bUsePawnControlRotation = false;
}

void ACinematicCameraActor::BeginPlay()
{
	Super::BeginPlay();

	// Initialize orbit angle with offset
	CurrentOrbitAngle = TimeOffset * OrbitSpeed;
	DriftTime = TimeOffset * 100.0f;

	// Set initial position
	UpdateCameraPosition(0.0f);
}

void ACinematicCameraActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bEnableOrbit || bEnableDrift)
	{
		UpdateCameraPosition(DeltaTime);
	}
}

void ACinematicCameraActor::UpdateCameraPosition(float DeltaTime)
{
	// Update orbit
	if (bEnableOrbit)
	{
		CurrentOrbitAngle += OrbitSpeed * DeltaTime;
		if (CurrentOrbitAngle >= 360.0f)
		{
			CurrentOrbitAngle -= 360.0f;
		}
	}

	// Update drift
	if (bEnableDrift)
	{
		DriftTime += DeltaTime * DriftSpeed;
	}

	// Calculate camera position
	float OrbitRad = FMath::DegreesToRadians(CurrentOrbitAngle);
	
	FVector TargetPosition;
	TargetPosition.X = OrbitCenter.X + OrbitRadius * FMath::Cos(OrbitRad);
	TargetPosition.Y = OrbitCenter.Y + OrbitRadius * FMath::Sin(OrbitRad);
	TargetPosition.Z = OrbitCenter.Z + OrbitHeight;

	// Add drift
	if (bEnableDrift)
	{
		TargetPosition.X += DriftAmplitude * FMath::Sin(DriftTime * 1.3f);
		TargetPosition.Y += DriftAmplitude * FMath::Cos(DriftTime * 0.7f);
		TargetPosition.Z += DriftAmplitude * 0.3f * FMath::Sin(DriftTime * 0.5f);
	}

	// Smoothly interpolate to target position
	FVector CurrentLocation = GetActorLocation();
	FVector NewLocation = FMath::VInterpTo(CurrentLocation, TargetPosition, DeltaTime, 2.0f);
	SetActorLocation(NewLocation);

	// Look at orbit center
	FRotator NewRotation = (OrbitCenter - NewLocation).Rotation();
	FRotator CurrentRotation = GetActorRotation();
	FRotator SmoothedRotation = FMath::RInterpTo(CurrentRotation, NewRotation, DeltaTime, 3.0f);
	SetActorRotation(SmoothedRotation);

	// Update camera FOV
	if (CameraComponent)
	{
		CameraComponent->FieldOfView = FieldOfView;
	}
}