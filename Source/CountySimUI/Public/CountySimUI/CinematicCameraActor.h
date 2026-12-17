// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CinematicCameraActor.generated.h"

class UCameraComponent;
class USceneComponent;

/**
 * Cinematic camera actor for main menu background.
 * Provides a composed view of the county with smooth camera motion.
 */
UCLASS()
class COUNTYSIMUI_API ACinematicCameraActor : public AActor
{
	GENERATED_BODY()

public:
	ACinematicCameraActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** Camera component for the cinematic view */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> CameraComponent;

	/** Root scene component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootSceneComponent;

	/** Camera orbit center point */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (Units = "cm"))
	FVector OrbitCenter = FVector(0.0f, 0.0f, 5000.0f);

	/** Camera orbit radius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (ClampMin = "1000.0", Units = "cm"))
	float OrbitRadius = 15000.0f;

	/** Camera orbit height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (Units = "cm"))
	float OrbitHeight = 8000.0f;

	/** Orbit speed (degrees per second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic")
	float OrbitSpeed = 2.0f;

	/** Camera field of view */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (ClampMin = "30.0", ClampMax = "120.0"))
	float FieldOfView = 75.0f;

	/** Enable smooth camera motion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic")
	bool bEnableOrbit = true;

	/** Enable subtle camera drift */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic")
	bool bEnableDrift = true;

	/** Drift amplitude */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic", meta = (Units = "cm"))
	float DriftAmplitude = 500.0f;

	/** Drift speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic")
	float DriftSpeed = 0.1f;

	/** Start time offset for variation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cinematic")
	float TimeOffset = 0.0f;

protected:
	/** Current orbit angle */
	float CurrentOrbitAngle = 0.0f;

	/** Drift time accumulator */
	float DriftTime = 0.0f;

	/** Update camera position based on orbit and drift */
	void UpdateCameraPosition(float DeltaTime);
};