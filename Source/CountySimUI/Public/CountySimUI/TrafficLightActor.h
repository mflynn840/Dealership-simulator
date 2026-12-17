// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrafficLightActor.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UCurveFloat;
class UTimelineComponent;

UENUM(BlueprintType)
enum class ETrafficLightState : uint8
{
	Red,
	Yellow,
	Green,
	RedYellow,  // Transition state (some countries)
	FlashingRed,
	FlashingYellow,
	Off
};

UENUM(BlueprintType)
enum class ETrafficLightPhase : uint8
{
	NorthSouth,
	EastWest,
	Pedestrian,
	AllRed
};

/**
 * Traffic light actor with synchronized intersection control.
 * Supports multiple phases, configurable timing, and multiplayer replication.
 */
UCLASS()
class COUNTYSIMUI_API ATrafficLightActor : public AActor
{
	GENERATED_BODY()

public:
	ATrafficLightActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Set the traffic light state directly */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void SetLightState(ETrafficLightState NewState);

	/** Get current light state */
	UFUNCTION(BlueprintPure, Category = "Traffic Light")
	ETrafficLightState GetLightState() const { return CurrentState; }

	/** Set the intersection phase */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void SetPhase(ETrafficLightPhase NewPhase);

	/** Get current phase */
	UFUNCTION(BlueprintPure, Category = "Traffic Light")
	ETrafficLightPhase GetPhase() const { return CurrentPhase; }

	/** Enable/disable automatic cycling */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void SetAutoCycleEnabled(bool bEnabled);

	/** Check if auto cycling is enabled */
	UFUNCTION(BlueprintPure, Category = "Traffic Light")
	bool IsAutoCycleEnabled() const { return bAutoCycleEnabled; }

	/** Manually trigger next phase */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void TriggerNextPhase();

	/** Register with intersection manager for synchronization */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void RegisterWithIntersectionManager(AActor* IntersectionManager);

	/** Unregister from intersection manager */
	UFUNCTION(BlueprintCallable, Category = "Traffic Light")
	void UnregisterFromIntersectionManager();

protected:
	/** Traffic light mesh components */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> PoleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> LightHousingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> RedLightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> YellowLightMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> GreenLightMesh;

	/** Point lights for each color */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> RedPointLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> YellowPointLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPointLightComponent> GreenPointLight;

	/** Current state */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic Light", Replicated)
	ETrafficLightState CurrentState = ETrafficLightState::Red;

	/** Current intersection phase */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Traffic Light", Replicated)
	ETrafficLightPhase CurrentPhase = ETrafficLightPhase::NorthSouth;

	/** Auto cycle enabled */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light", Replicated)
	bool bAutoCycleEnabled = true;

	/** Phase durations (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Timing", meta = (ClampMin = "1.0"))
	float RedDuration = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Timing", meta = (ClampMin = "1.0"))
	float YellowDuration = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Timing", meta = (ClampMin = "1.0"))
	float GreenDuration = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Timing", meta = (ClampMin = "1.0"))
	float AllRedDuration = 2.0f;

	/** Transition durations */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Timing", meta = (ClampMin = "0.1"))
	float TransitionDuration = 0.5f;

	/** Light colors */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Appearance")
	FLinearColor RedColor = FLinearColor(1.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Appearance")
	FLinearColor YellowColor = FLinearColor(1.0f, 1.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Appearance")
	FLinearColor GreenColor = FLinearColor(0.0f, 1.0f, 0.0f);

	/** Light intensity */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Appearance", meta = (ClampMin = "0.0"))
	float LightIntensity = 5000.0f;

	/** Light attenuation radius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traffic Light|Appearance", meta = (ClampMin = "100.0"))
	float LightAttenuationRadius = 1000.0f;

	/** Intersection manager reference */
	UPROPERTY(Transient)
	TObjectPtr<AActor> IntersectionManager;

	/** Timeline for smooth transitions */
	UPROPERTY(Transient)
	TObjectPtr<UTimelineComponent> TransitionTimeline;

	/** Curve for light transitions */
	UPROPERTY(EditAnywhere, Category = "Traffic Light|Animation")
	TObjectPtr<UCurveFloat> TransitionCurve;

	/** Current phase timer */
	float PhaseTimer = 0.0f;

	/** Current phase index for cycling */
	int32 CurrentPhaseIndex = 0;

	/** Phase sequence for this intersection */
	UPROPERTY(EditAnywhere, Category = "Traffic Light|Phases")
	TArray<ETrafficLightPhase> PhaseSequence;

	/** Material instances for emissive control */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RedLightMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> YellowLightMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GreenLightMaterial;

private:
	/** Initialize components and materials */
	void InitializeComponents();

	/** Update light visuals based on current state */
	void UpdateLightVisuals();

	/** Handle phase transition */
	void OnPhaseTransition();

	/** Cycle to next phase in sequence */
	void CycleToNextPhase();

	/** Set light emissive intensity */
	void SetLightEmissive(TObjectPtr<UMaterialInstanceDynamic> Material, float Intensity);

	/** Replicated state change notification */
	UFUNCTION()
	void OnRep_CurrentState();

	UFUNCTION()
	void OnRep_CurrentPhase();

	/** Get phase duration for current phase */
	float GetCurrentPhaseDuration() const;

	/** Validate phase sequence */
	void ValidatePhaseSequence();
};