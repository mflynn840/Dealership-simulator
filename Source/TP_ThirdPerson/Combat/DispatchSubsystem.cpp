// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/DispatchSubsystem.h"
#include "TP_VehicleAdv/County/CountyCargoVanPawn.h"
#include "Combat/CountyCombatSubsystem.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UCountyDispatchSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // Bind to the combat subsystem's incident delegate
    if (UWorld* World = GetWorld())
    {
        UCountyCombatSubsystem* CombatSubsystem = World->GetSubsystem<UCountyCombatSubsystem>();
        if (CombatSubsystem)
        {
            CombatSubsystem->OnIncidentReported.AddUObject(this, &UCountyDispatchSubsystem::ReportIncident);
        }
    }

    // Tick every second to update dispatch timers
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(TickTimerHandle, this, &UCountyDispatchSubsystem::TickDispatches, 1.0f, true);
    }
}

void UCountyDispatchSubsystem::Deinitialize()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(TickTimerHandle);
    }
    Super::Deinitialize();
}

void UCountyDispatchSubsystem::ReportIncident(const FCountyIncidentEvent& Incident)
{
    // Only handle live incidents (filter done in combat subsystem, but double-check)
    if (Incident.Kind != TEXT("firearm_injury"))
    {
        return;
    }

    const FString IncidentKey = Incident.IncidentKey;
    if (ActiveDispatches.Contains(IncidentKey))
    {
        return; // Already dispatched
    }

    FDispatchState State;
    State.Incident = Incident;
    State.Status = TEXT("Pending");
    State.AssignedVehicle = nullptr;
    State.TimeRemaining = 0.0f;

    ActiveDispatches.Add(IncidentKey, State);

    // Assign nearest available cargo van
    AssignVehicle(IncidentKey);

    OnDispatchUpdated.Broadcast(IncidentKey, State.Status);
}

void UCountyDispatchSubsystem::AssignVehicle(const FString& IncidentKey)
{
    if (!ActiveDispatches.Contains(IncidentKey))
    {
        return;
    }

    FDispatchState& State = ActiveDispatches[IncidentKey];

    // Find nearest available cargo van
    TArray<AActor*> Vehicles;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACountyCargoVanPawn::StaticClass(), Vehicles);

    float BestDistance = TNUMERIC_LIMITS<float>::Max();
    ACountyCargoVanPawn* BestVehicle = nullptr;

    for (AActor* Actor : Vehicles)
    {
        ACountyCargoVanPawn* Van = Cast<ACountyCargoVanPawn>(Actor);
        if (!Van) continue;

        // Check if van is already assigned to another dispatch
        bool bIsAssigned = false;
        for (const auto& Dispatch : ActiveDispatches)
        {
            if (Dispatch.Value.AssignedVehicle == Van)
            {
                bIsAssigned = true;
                break;
            }
        }
        if (bIsAssigned) continue;

        float Distance = FVector::Dist(Van->GetActorLocation(), State.Incident.Location);
        if (Distance < BestDistance)
        {
            BestDistance = Distance;
            BestVehicle = Van;
        }
    }

    if (BestVehicle)
    {
        State.AssignedVehicle = BestVehicle;
        State.Status = TEXT("EnRoute");
        // Rough estimate: 30 cm/s = 1.08 kph, so time in seconds = distance / 30
        State.TimeRemaining = BestDistance / 30.0f;
    }
    else
    {
        State.Status = TEXT("NoVehicleAvailable");
    }

    OnDispatchUpdated.Broadcast(IncidentKey, State.Status);
}

void UCountyDispatchSubsystem::TickDispatches(float DeltaTime)
{
    for (auto& Pair : ActiveDispatches)
    {
        FDispatchState& State = Pair.Value;

        if (State.Status == TEXT("EnRoute") && State.AssignedVehicle)
        {
            State.TimeRemaining -= DeltaTime;
            if (State.TimeRemaining <= 0.0f)
            {
                // Arrived on scene
                State.Status = TEXT("OnScene");
                State.TimeRemaining = 0.0f;
                OnDispatchUpdated.Broadcast(Pair.Key, State.Status);
            }
        }
        else if (State.Status == TEXT("OnScene"))
        {
            // For now, auto-resolve after 30 seconds on scene
            static TMap<FString, float> OnSceneTimers;
            float& Timer = OnSceneTimers.FindOrAdd(Pair.Key);
            Timer += DeltaTime;
            if (Timer >= 30.0f)
            {
                State.Status = TEXT("Resolved");
                OnDispatchUpdated.Broadcast(Pair.Key, State.Status);
                OnSceneTimers.Remove(Pair.Key);
            }
        }
    }
}

FString UCountyDispatchSubsystem::GetResponseStatus(const FString& IncidentKey) const
{
    if (const FDispatchState* State = ActiveDispatches.Find(IncidentKey))
    {
        return State->Status;
    }
    return TEXT("Unknown");
}
