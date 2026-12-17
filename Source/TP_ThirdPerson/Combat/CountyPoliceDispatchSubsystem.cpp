// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyPoliceDispatchSubsystem.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyPoliceController.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	constexpr TCHAR SheriffCharClassPath[] = TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C");
	constexpr TCHAR SheriffHandgunPath[] = TEXT("/Game/County/Combat/Weapons/DA_TrainingHandgun.DA_TrainingHandgun");
	constexpr TCHAR SheriffRiflePath[] = TEXT("/Game/County/Combat/Weapons/DA_TrainingRifle.DA_TrainingRifle");

	AActor* SpawnCruiserProp(
		UWorld* World,
		const FVector& Location,
		const FRotator& Rotation,
		TArray<TWeakObjectPtr<UPointLightComponent>>& OutRedLights,
		TArray<TWeakObjectPtr<UPointLightComponent>>& OutBlueLights)
	{
		if (!World)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		AActor* Cruiser = World->SpawnActor<AActor>(AActor::StaticClass(), Location, Rotation, Params);
		if (!Cruiser)
		{
			return nullptr;
		}
		USceneComponent* Root = NewObject<USceneComponent>(Cruiser, TEXT("CruiserRoot"));
		Root->SetMobility(EComponentMobility::Movable);
		Cruiser->SetRootComponent(Root);
		Root->RegisterComponent();

		UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

		auto AddPart = [&](const FName Name, const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, bool bEmissive)
		{
			UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Cruiser, Name);
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetStaticMesh(CubeMesh);
			Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Comp->SetupAttachment(Root);
			Comp->SetRelativeLocation(RelLoc);
			Comp->SetRelativeScale3D(Scale);
			Comp->RegisterComponent();
			UMaterialInterface* MatParent = (bEmissive && EmissiveMat) ? EmissiveMat : BaseMat;
			if (MatParent)
			{
				if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(MatParent, Comp))
				{
					Mat->SetVectorParameterValue(TEXT("Color"), Color);
					Comp->SetMaterial(0, Mat);
				}
			}
			return Comp;
		};

		AddPart(TEXT("Chassis"), FVector(0.0f, 0.0f, 55.0f), FVector(4.4f, 1.85f, 0.72f), FLinearColor(0.05f, 0.09f, 0.16f, 1.0f), false);
		AddPart(TEXT("Cabin"), FVector(-15.0f, 0.0f, 112.0f), FVector(2.2f, 1.70f, 0.56f), FLinearColor(0.88f, 0.90f, 0.94f, 1.0f), false);
		AddPart(TEXT("LightbarBase"), FVector(-15.0f, 0.0f, 145.0f), FVector(0.24f, 1.10f, 0.10f), FLinearColor(0.04f, 0.04f, 0.05f, 1.0f), false);
		AddPart(TEXT("LightbarRed"), FVector(-15.0f, -32.0f, 152.0f), FVector(0.22f, 0.44f, 0.10f), FLinearColor(14.0f, 0.6f, 0.6f, 1.0f), true);
		AddPart(TEXT("LightbarBlue"), FVector(-15.0f, 32.0f, 152.0f), FVector(0.22f, 0.44f, 0.10f), FLinearColor(0.6f, 2.2f, 15.0f, 1.0f), true);

		UPointLightComponent* RedLight = NewObject<UPointLightComponent>(Cruiser, TEXT("RedBeacon"));
		RedLight->SetupAttachment(Root);
		RedLight->SetRelativeLocation(FVector(-15.0f, -45.0f, 170.0f));
		RedLight->SetLightColor(FLinearColor(1.0f, 0.08f, 0.08f));
		RedLight->SetIntensity(18000.0f);
		RedLight->SetAttenuationRadius(1400.0f);
		RedLight->SetCastShadows(false);
		RedLight->RegisterComponent();
		OutRedLights.Add(RedLight);

		UPointLightComponent* BlueLight = NewObject<UPointLightComponent>(Cruiser, TEXT("BlueBeacon"));
		BlueLight->SetupAttachment(Root);
		BlueLight->SetRelativeLocation(FVector(-15.0f, 45.0f, 170.0f));
		BlueLight->SetLightColor(FLinearColor(0.10f, 0.35f, 1.0f));
		BlueLight->SetIntensity(0.0f);
		BlueLight->SetAttenuationRadius(1400.0f);
		BlueLight->SetCastShadows(false);
		BlueLight->RegisterComponent();
		OutBlueLights.Add(BlueLight);

		UTextRenderComponent* Label = NewObject<UTextRenderComponent>(Cruiser, TEXT("SheriffSign"));
		Label->SetupAttachment(Root);
		Label->SetRelativeLocation(FVector(0.0f, 0.0f, 185.0f));
		Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
		Label->SetWorldSize(36.0f);
		Label->SetTextRenderColor(FColor(235, 240, 250));
		Label->SetText(FText::FromString(TEXT("COUNTY SHERIFF")));
		Label->RegisterComponent();
		return Cruiser;
	}
}

void UCountyPoliceDispatchSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UCountyCombatSubsystem>();
	if (UWorld* World = GetWorld())
	{
		if (UCountyCombatSubsystem* CombatSubsystem = World->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->OnIncidentReported.AddUniqueDynamic(this, &UCountyPoliceDispatchSubsystem::HandleIncidentReported);
		}
	}
}

void UCountyPoliceDispatchSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.GetPhysicsScene())
	{
		return;
	}
	if (UCountyCombatSubsystem* CombatSubsystem = InWorld.GetSubsystem<UCountyCombatSubsystem>())
	{
		CombatSubsystem->OnIncidentReported.AddUniqueDynamic(this, &UCountyPoliceDispatchSubsystem::HandleIncidentReported);
	}
	if (!InWorld.GetTimerManager().IsTimerActive(TrafficMonitorTimer) && InWorld.GetNetMode() != NM_Client)
	{
		InWorld.GetTimerManager().SetTimer(
			TrafficMonitorTimer, this, &UCountyPoliceDispatchSubsystem::TickTrafficMonitor, 0.25f, true);
	}
}

void UCountyPoliceDispatchSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DispatchMonitorTimer);
		World->GetTimerManager().ClearTimer(TrafficMonitorTimer);
	}
	Super::Deinitialize();
}

FCountySpeedZoneInfo UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(const FVector& WorldLocation)
{
	FCountySpeedZoneInfo Info;
	const float X = WorldLocation.X;
	const float Y = WorldLocation.Y;
	if (X < -28000.0f || X > 16000.0f)
	{
		Info.ZoneName = TEXT("COUNTY HIGHWAY");
		Info.SpeedLimitMPH = 55.0f;
	}
	else if (X <= -11000.0f && Y >= -5500.0f && Y <= 5500.0f)
	{
		Info.ZoneName = TEXT("TOWN CENTER");
		Info.SpeedLimitMPH = 25.0f;
	}
	else if (Y > 5500.0f)
	{
		Info.ZoneName = TEXT("RESIDENTIAL");
		Info.SpeedLimitMPH = 30.0f;
	}
	else if (Y < -5500.0f)
	{
		Info.ZoneName = TEXT("INDUSTRIAL YARD");
		Info.SpeedLimitMPH = 35.0f;
	}
	else
	{
		Info.ZoneName = TEXT("COMMERCIAL CORRIDOR");
		Info.SpeedLimitMPH = 45.0f;
	}
	return Info;
}

void UCountyPoliceDispatchSubsystem::TriggerDispatchAlert(const FVector& IncidentLocation, AActor* Suspect)
{
	FCountyIncidentEvent Ev;
	Ev.IncidentKey = FString::Printf(TEXT("illicit_op_%lld"), FDateTime::UtcNow().GetTicks());
	Ev.Location = IncidentLocation;
	Ev.Instigator = Suspect;
	Ev.Victim = Suspect;
	Ev.Kind = TEXT("firearm_injury");
	HandleIncidentReported(Ev);
}

TArray<FVector> UCountyPoliceDispatchSubsystem::GetActiveCruiserLocations() const
{
	TArray<FVector> Locs;
	for (const TWeakObjectPtr<AActor>& C : DispatchedCruisers)
	{
		if (C.IsValid())
		{
			Locs.Add(C->GetActorLocation());
		}
	}
	return Locs;
}

void UCountyPoliceDispatchSubsystem::HandleIncidentReported(const FCountyIncidentEvent& IncidentEvent)
{
	UWorld* World = GetWorld();
	if (!World || !World->GetPhysicsScene() || World->GetNetMode() == NM_Client)
	{
		return;
	}

	// Ignore collateral damage triggered by active deputies themselves.
	for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Officer : DispatchedOfficers)
	{
		if (Officer.IsValid() && Officer.Get() == IncidentEvent.Instigator)
		{
			return;
		}
	}

	AActor* Suspect = IncidentEvent.Instigator;
	if (APlayerController* PC = Cast<APlayerController>(Suspect))
	{
		Suspect = PC->GetPawn();
	}
	if (!IsValid(Suspect))
	{
		Suspect = UGameplayStatics::GetPlayerPawn(World, 0);
	}

	CurrentSuspect = Suspect;
	EvasionSeconds = 0.0f;
	const bool bFatal = IncidentEvent.IncidentKey.Contains(TEXT("homicide")) || IncidentEvent.IncidentKey.Contains(TEXT("death"));
	WantedLevel = FMath::Clamp(WantedLevel + (bFatal ? 2 : 1), 1, 3);
	BroadcastWantedState();

	int32 LivingOfficers = 0;
	for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Officer : DispatchedOfficers)
	{
		if (Officer.IsValid() && (!Officer->GetHealthComponent() || !Officer->GetHealthComponent()->IsDead()))
		{
			++LivingOfficers;
		}
	}
	const int32 DesiredOfficers = WantedLevel >= 2 ? 3 : 2;
	const int32 SpawnCount = FMath::Max(0, DesiredOfficers - LivingOfficers);
	if (SpawnCount > 0)
	{
		DispatchSquadAround(IncidentEvent.Location, Suspect, SpawnCount);
	}

	if (!World->GetTimerManager().IsTimerActive(DispatchMonitorTimer))
	{
		World->GetTimerManager().SetTimer(
			DispatchMonitorTimer, this, &UCountyPoliceDispatchSubsystem::TickDispatchMonitor, 0.35f, true);
	}
}

void UCountyPoliceDispatchSubsystem::DispatchSquadAround(const FVector& IncidentLocation, AActor* Suspect, const int32 OfficerCount)
{
	UWorld* World = GetWorld();
	UClass* OfficerClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr, SheriffCharClassPath);
	UCountyFirearmDefinition* HandgunDef = LoadObject<UCountyFirearmDefinition>(nullptr, SheriffHandgunPath);
	UCountyFirearmDefinition* RifleDef = LoadObject<UCountyFirearmDefinition>(nullptr, SheriffRiflePath);
	if (!World || !OfficerClass)
	{
		return;
	}

	const FVector Anchor = IsValid(Suspect) ? Suspect->GetActorLocation() : IncidentLocation;
	const float BaseAngleDeg = FMath::FRandRange(0.0f, 360.0f);
	const FVector CruiserDir(FMath::Cos(FMath::DegreesToRadians(BaseAngleDeg)), FMath::Sin(FMath::DegreesToRadians(BaseAngleDeg)), 0.0f);
	const FVector CruiserPos = ResolveGroundLocation(Anchor + CruiserDir * 2400.0f);
	if (DispatchedCruisers.Num() < 2)
	{
		const FRotator CruiserYaw(0.0f, (-CruiserDir).Rotation().Yaw + 90.0f, 0.0f);
		if (AActor* Cruiser = SpawnCruiserProp(World, CruiserPos, CruiserYaw, RedLights, BlueLights))
		{
			DispatchedCruisers.Add(Cruiser);
		}
	}

	for (int32 Index = 0; Index < OfficerCount; ++Index)
	{
		const float OffsetAngle = BaseAngleDeg + (Index - 0.5f) * 24.0f;
		const FVector OffsetDir(FMath::Cos(FMath::DegreesToRadians(OffsetAngle)), FMath::Sin(FMath::DegreesToRadians(OffsetAngle)), 0.0f);
		const FVector SpawnLoc = ResolveGroundLocation(Anchor + OffsetDir * 2150.0f) + FVector(0.0f, 0.0f, 95.0f);
		const FRotator SpawnRot(0.0f, (Anchor - SpawnLoc).Rotation().Yaw, 0.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ATP_ThirdPersonCharacter* Deputy = World->SpawnActor<ATP_ThirdPersonCharacter>(OfficerClass, SpawnLoc, SpawnRot, SpawnParams);
		if (!Deputy)
		{
			continue;
		}
		if (UCountyCombatLifeComponent* Life = Deputy->FindComponentByClass<UCountyCombatLifeComponent>())
		{
			Life->SetDevelopmentAutoRespawn(false);
		}
		if (UCountyCharacterAppearanceComponent* Appearance = Deputy->GetAppearanceComponent())
		{
			// Sheriff uniform: Jacket + Cargo pants + Boots + Cap (male preset).
			Appearance->ApplyCustomizationIndices(0, 0, 7, 3, 2, 1, 5, false, 0);
		}

		ACountyPoliceController* AI = World->SpawnActor<ACountyPoliceController>(ACountyPoliceController::StaticClass(), SpawnLoc, SpawnRot);
		if (AI)
		{
			AI->Possess(Deputy);
			AI->SetTargetSuspect(Suspect);
		}

		UCountyFirearmDefinition* ChosenDef = (WantedLevel >= 2 && RifleDef) ? RifleDef : (HandgunDef ? HandgunDef : RifleDef);
		if (ChosenDef)
		{
			ACountyFirearm* Weapon = World->SpawnActor<ACountyFirearm>(ACountyFirearm::StaticClass(), SpawnLoc, SpawnRot, SpawnParams);
			if (Weapon)
			{
				Weapon->SetDefinition(ChosenDef);
				Weapon->SetEquipped(Deputy, true);
				if (AI)
				{
					AI->SetAssignedWeapon(Weapon);
				}
			}
		}
		DispatchedOfficers.Add(Deputy);
	}
}

FVector UCountyPoliceDispatchSubsystem::ResolveGroundLocation(const FVector& ApproxLocation) const
{
	if (!GetWorld())
	{
		return ApproxLocation;
	}
	const FVector Start(ApproxLocation.X, ApproxLocation.Y, ApproxLocation.Z + 3000.0f);
	const FVector End(ApproxLocation.X, ApproxLocation.Y, ApproxLocation.Z - 5000.0f);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyPoliceGround), true);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
	{
		return Hit.ImpactPoint;
	}
	return ApproxLocation;
}

void UCountyPoliceDispatchSubsystem::TickDispatchMonitor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	bBeaconPhaseRed = !bBeaconPhaseRed;
	for (const TWeakObjectPtr<UPointLightComponent>& Light : RedLights)
	{
		if (Light.IsValid())
		{
			Light->SetIntensity(bBeaconPhaseRed ? 18000.0f : 0.0f);
		}
	}
	for (const TWeakObjectPtr<UPointLightComponent>& Light : BlueLights)
	{
		if (Light.IsValid())
		{
			Light->SetIntensity(bBeaconPhaseRed ? 0.0f : 18000.0f);
		}
	}

	AActor* Suspect = CurrentSuspect.Get();
	if (IsValid(Suspect))
	{
		if (const UCountyHealthComponent* Health = Suspect->FindComponentByClass<UCountyHealthComponent>())
		{
			if (Health->IsDead())
			{
				ClearWantedState();
				return;
			}
		}

		float NearestOfficerDistance = MAX_flt;
		for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Officer : DispatchedOfficers)
		{
			if (Officer.IsValid() && (!Officer->GetHealthComponent() || !Officer->GetHealthComponent()->IsDead()))
			{
				NearestOfficerDistance = FMath::Min(NearestOfficerDistance, FVector::Distance(Officer->GetActorLocation(), Suspect->GetActorLocation()));
			}
		}
		if (NearestOfficerDistance > 16000.0f)
		{
			EvasionSeconds += 0.35f;
			if (EvasionSeconds >= 25.0f)
			{
				ClearWantedState();
				return;
			}
		}
		else
		{
			EvasionSeconds = 0.0f;
		}
	}
}

void UCountyPoliceDispatchSubsystem::ClearTrafficStopOnly()
{
	if (TrafficStopCruiser.IsValid())
	{
		TrafficStopCruiser->Destroy();
	}
	TrafficStopCruiser.Reset();
	TrafficStopState = ECountyTrafficStopState::None;
	TrafficStopStatusText = FText::GetEmpty();
	OverSpeedLimitSeconds = 0.0f;
	StoppedForStopSeconds = 0.0f;
	TrafficStopElapsedSeconds = 0.0f;
}

void UCountyPoliceDispatchSubsystem::TickTrafficMonitor()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || GIsAutomationTesting)
	{
		return;
	}
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!IsValid(PlayerPawn) || !PlayerPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		if (TrafficStopState == ECountyTrafficStopState::CitationIssued)
		{
			EvaluateVehicleTrafficStep(nullptr, 0.0f, 0.25f);
		}
		else if (TrafficStopState == ECountyTrafficStopState::PullOverOrdered)
		{
			// Stepping out during a pull-over leaves the officer nearby; if wanted level=0, keep short timer
			EvaluateVehicleTrafficStep(PlayerPawn, 0.0f, 0.25f);
		}
		return;
	}
	const float SpeedMPH = FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(PlayerPawn)) * 0.0223694f;
	EvaluateVehicleTrafficStep(PlayerPawn, SpeedMPH, 0.25f);
}

void UCountyPoliceDispatchSubsystem::EvaluateVehicleTrafficStep(AActor* VehicleActor, const float SpeedMPH, const float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World || DeltaSeconds <= 0.0f)
	{
		return;
	}

	if (TrafficStopState == ECountyTrafficStopState::CitationIssued)
	{
		CitationDisplayRemainingSeconds -= DeltaSeconds;
		if (CitationDisplayRemainingSeconds <= 0.0f)
		{
			ClearTrafficStopOnly();
		}
		return;
	}

	if (!IsValid(VehicleActor))
	{
		return;
	}
	const FCountySpeedZoneInfo Zone = GetSpeedZoneAtLocation(VehicleActor->GetActorLocation());

	if (TrafficStopState == ECountyTrafficStopState::None)
	{
		const float Excess = SpeedMPH - Zone.SpeedLimitMPH;
		if (Excess > 8.0f)
		{
			OverSpeedLimitSeconds += (Excess > 22.0f) ? DeltaSeconds * 2.5f : DeltaSeconds;
			RecordedViolationMPH = FMath::Max(RecordedViolationMPH, SpeedMPH);
		}
		else
		{
			OverSpeedLimitSeconds = FMath::Max(0.0f, OverSpeedLimitSeconds - DeltaSeconds * 1.5f);
			if (OverSpeedLimitSeconds <= 0.0f) RecordedViolationMPH = 0.0f;
		}

		if (OverSpeedLimitSeconds >= 1.75f)
		{
			TrafficStopState = ECountyTrafficStopState::PullOverOrdered;
			TrafficStopLimitMPH = Zone.SpeedLimitMPH;
			TrafficStopElapsedSeconds = 0.0f;
			StoppedForStopSeconds = 0.0f;
			OverSpeedLimitSeconds = 0.0f;

			const FVector BackDir = -VehicleActor->GetActorForwardVector().GetSafeNormal2D();
			const FVector CruiserLoc = ResolveGroundLocation(VehicleActor->GetActorLocation() + BackDir * 1250.0f);
			const FRotator CruiserYaw(0.0f, (VehicleActor->GetActorLocation() - CruiserLoc).Rotation().Yaw + 90.0f, 0.0f);
			if (!TrafficStopCruiser.IsValid())
			{
				TrafficStopCruiser = SpawnCruiserProp(World, CruiserLoc, CruiserYaw, RedLights, BlueLights);
			}
			TrafficStopStatusText = FText::FromString(FString::Printf(
				TEXT("SHERIFF TRAFFIC STOP: SPEEDING (%.0f / %.0f MPH · %s) — PULL OVER & STOP!"),
				RecordedViolationMPH, TrafficStopLimitMPH, *Zone.ZoneName));
		}
		return;
	}

	if (TrafficStopState == ECountyTrafficStopState::PullOverOrdered)
	{
		TrafficStopElapsedSeconds += DeltaSeconds;
		bBeaconPhaseRed = !bBeaconPhaseRed;
		for (const TWeakObjectPtr<UPointLightComponent>& Light : RedLights)
		{
			if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 18000.0f : 0.0f);
		}
		for (const TWeakObjectPtr<UPointLightComponent>& Light : BlueLights)
		{
			if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 0.0f : 18000.0f);
		}

		if (TrafficStopCruiser.IsValid())
		{
			const FVector DesiredPos = ResolveGroundLocation(
				VehicleActor->GetActorLocation() - VehicleActor->GetActorForwardVector().GetSafeNormal2D() * 950.0f);
			const FVector NextPos = FMath::VInterpTo(TrafficStopCruiser->GetActorLocation(), DesiredPos, DeltaSeconds, 2.2f);
			const FRotator YawRot(0.0f, (VehicleActor->GetActorLocation() - NextPos).Rotation().Yaw + 90.0f, 0.0f);
			TrafficStopCruiser->SetActorLocationAndRotation(NextPos, YawRot);
		}

		if (SpeedMPH <= 4.5f)
		{
			StoppedForStopSeconds += DeltaSeconds;
			TrafficStopStatusText = FText::FromString(TEXT("HOLD VEHICLE STOPPED — SHERIFF APPROACHING..."));
			if (StoppedForStopSeconds >= 1.5f)
			{
				const int32 OverMph = FMath::Max(1, FMath::RoundToInt(RecordedViolationMPH - TrafficStopLimitMPH));
				LastTicketCents = FMath::Clamp(15000 + OverMph * 1000, 15000, 50000);
				if (UCountyConstructionSubsystem* ConSys = World->GetSubsystem<UCountyConstructionSubsystem>())
				{
					ConSys->DebitPlayer(LastTicketCents, FString::Printf(TEXT("Speeding Citation (%d/%d MPH)"), FMath::RoundToInt(RecordedViolationMPH), FMath::RoundToInt(TrafficStopLimitMPH)));
				}
				TrafficStopState = ECountyTrafficStopState::CitationIssued;
				CitationDisplayRemainingSeconds = 3.5f;
				TrafficStopStatusText = FText::FromString(FString::Printf(
					TEXT("SPEEDING TICKET PAID ($%d) — DRIVE SAFELY"), LastTicketCents / 100));
				RecordedViolationMPH = 0.0f;
			}
		}
		else
		{
			StoppedForStopSeconds = 0.0f;
			const bool bHighSpeedFlee = (SpeedMPH > Zone.SpeedLimitMPH + 28.0f && TrafficStopElapsedSeconds >= 2.5f);
			if (TrafficStopElapsedSeconds >= 12.0f || bHighSpeedFlee)
			{
				TrafficStopState = ECountyTrafficStopState::Evading;
				TrafficStopStatusText = FText::FromString(TEXT("EVADING TRAFFIC STOP — SHERIFF PURSUIT INITIATED!"));
				TriggerDispatchAlert(VehicleActor->GetActorLocation(), VehicleActor);
			}
		}
	}
}

void UCountyPoliceDispatchSubsystem::ClearWantedState()
{
	WantedLevel = 0;
	EvasionSeconds = 0.0f;
	CurrentSuspect.Reset();
	ClearTrafficStopOnly();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DispatchMonitorTimer);
	}
	for (const TWeakObjectPtr<AActor>& Cruiser : DispatchedCruisers)
	{
		if (Cruiser.IsValid())
		{
			Cruiser->Destroy();
		}
	}
	DispatchedCruisers.Reset();
	RedLights.Reset();
	BlueLights.Reset();
	for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Officer : DispatchedOfficers)
	{
		if (Officer.IsValid() && (!Officer->GetHealthComponent() || !Officer->GetHealthComponent()->IsDead()))
		{
			Officer->Destroy();
		}
	}
	DispatchedOfficers.Reset();
	BroadcastWantedState();
}

void UCountyPoliceDispatchSubsystem::BroadcastWantedState()
{
	WantedStatusText = WantedLevel > 0
		? FText::FromString(FString::Printf(TEXT("WANTED  LVL %d  ·  SHERIFF RESPONDING"), WantedLevel))
		: FText::GetEmpty();
	OnWantedStateChanged.Broadcast(WantedLevel, WantedStatusText);
}
