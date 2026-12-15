// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Combat/CountyCombatSubsystem.h"
#include "DispatchSubsystem.generated.h"

class ACountyCargoVanPawn;
class UCountyCombatSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyDispatchUpdated, const FString&, IncidentKey, const FString&, Status);

/**
 * Minimal police dispatch: listens to incident reports from UCountyCombatSubsystem,
 * assigns the nearest available cargo van as a patrol unit, and tracks response status.
 * Only one incident = one dispatch; range incidents are filtered out by the combat subsystem.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyDispatchSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Called by UCountyCombatSubsystem when a live incident is reported.
    UFUNCTION(BlueprintCallable, Category="Dispatch")
    void ReportIncident(const FCountyIncidentEvent& Incident);

    // Returns the current response status for an incident key.
    UFUNCTION(BlueprintPure, Category="Dispatch")
    FString GetResponseStatus(const FString& IncidentKey) const;

    // Multicast for UI updates.
    UPROPERTY(BlueprintAssignable, Category="Dispatch")
    FCountyDispatchUpdated OnDispatchUpdated;

private:
    struct FDispatchState
    {
        FCountyIncidentEvent Incident;
        FString Status; // "Pending", "EnRoute", "OnScene", "Resolved"
        TObjectPtr<ACountyCargoVanPawn> AssignedVehicle;
        float TimeRemaining; // seconds until arrival
    };

    TMap<FString, FDispatchState> ActiveDispatches;

    void AssignVehicle(const FString& IncidentKey);
    void TickDispatches(float DeltaTime);

    // Timer handle for per-frame updates
    FTimerHandle TickTimerHandle;
};
