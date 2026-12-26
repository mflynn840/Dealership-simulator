// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyPoliceDispatchSubsystem.h"

#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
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

	constexpr float CruiserWheelRadiusCm = 39.27f;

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
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* Cruiser = World->SpawnActor<AActor>(AActor::StaticClass(), Location, Rotation, Params);
		if (!Cruiser)
		{
			return nullptr;
		}
		USceneComponent* Root = NewObject<USceneComponent>(Cruiser, TEXT("CruiserRoot"));
		Root->SetMobility(EComponentMobility::Movable);
		Cruiser->SetRootComponent(Root);
		Root->RegisterComponent();

		UStaticMesh* BodyMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
		UStaticMesh* WheelMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"));
		UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UMaterialInterface* EmissiveMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

		auto AddMeshPart = [&](const FName Name, UStaticMesh* Mesh, const FVector& RelLoc, const FRotator& RelRot,
			const FVector& Scale, const FLinearColor& Color, bool bEmissive, bool bCollision)
		{
			if (!Mesh) return static_cast<UStaticMeshComponent*>(nullptr);
			UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Cruiser, Name);
			Comp->SetMobility(EComponentMobility::Movable);
			Comp->SetStaticMesh(Mesh);
			Comp->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			if (bCollision) Comp->SetCollisionResponseToAllChannels(ECR_Block);
			Comp->SetupAttachment(Root);
			Comp->SetRelativeLocationAndRotation(RelLoc, RelRot);
			Comp->SetRelativeScale3D(Scale);
			Comp->RegisterComponent();
			if (bEmissive && EmissiveMat)
			{
				if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(EmissiveMat, Comp))
				{
					Mat->SetVectorParameterValue(TEXT("Color"), Color);
					Comp->SetMaterial(0, Mat);
				}
			}
			else if (Mesh == CubeMesh && BaseMat)
			{
				if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, Comp))
				{
					Mat->SetVectorParameterValue(TEXT("Color"), Color);
					Comp->SetMaterial(0, Mat);
				}
			}
			return Comp;
		};

		// Real automotive body mesh (SM_SportsCar, +X forward, wheels resting strictly at Z=0!)
		if (BodyMesh)
		{
			UStaticMeshComponent* Body = AddMeshPart(TEXT("PoliceBody"), BodyMesh, FVector(0.0f, 0.0f, 0.0f),
				FRotator::ZeroRotator, FVector(1.0f), FLinearColor(0.04f, 0.06f, 0.12f, 1.0f), false, true);
			if (Body && BaseMat)
			{
				if (UMaterialInstanceDynamic* Paint = Body->CreateAndSetMaterialInstanceDynamic(0))
				{
					Paint->SetVectorParameterValue(TEXT("PaintColor"), FLinearColor(0.04f, 0.07f, 0.14f, 1.0f));
					Paint->SetVectorParameterValue(TEXT("BaseColorFactor"), FLinearColor(0.04f, 0.07f, 0.14f, 1.0f));
				}
			}
		}
		else
		{
			AddMeshPart(TEXT("ChassisFallback"), CubeMesh, FVector(0.0f, 0.0f, 55.0f), FRotator::ZeroRotator,
				FVector(4.4f, 1.85f, 0.72f), FLinearColor(0.05f, 0.09f, 0.16f, 1.0f), false, true);
		}

		// Four upright spinning wheels resting flush on the asphalt (no sideways or floating wheels!)
		const FVector WheelOffsets[] = {
			FVector(143.f, -84.f, CruiserWheelRadiusCm), FVector(143.f, 84.f, CruiserWheelRadiusCm),
			FVector(-127.f, -84.f, CruiserWheelRadiusCm), FVector(-127.f, 84.f, CruiserWheelRadiusCm)
		};
		for (int32 WIdx = 0; WIdx < 4; ++WIdx)
		{
			const FVector& WPos = WheelOffsets[WIdx];
			const FRotator UprightRot(0.0f, WPos.Y < 0.0f ? 180.0f : 0.0f, 0.0f);
			AddMeshPart(*FString::Printf(TEXT("CruiserWheel_%d"), WIdx), WheelMesh, WPos, UprightRot,
				FVector(1.0f), FLinearColor::White, false, false);
		}

		// Front push-bar bumper + roof-mounted low-profile police lightbar
		AddMeshPart(TEXT("PushBar"), CubeMesh, FVector(226.f, 0.f, 52.f), FRotator::ZeroRotator,
			FVector(0.14f, 1.15f, 0.34f), FLinearColor(0.06f, 0.06f, 0.07f, 1.0f), false, false);
		AddMeshPart(TEXT("LightbarBase"), CubeMesh, FVector(-18.f, 0.f, 134.f), FRotator::ZeroRotator,
			FVector(0.22f, 1.05f, 0.08f), FLinearColor(0.04f, 0.04f, 0.05f, 1.0f), false, false);
		AddMeshPart(TEXT("LightbarRed"), CubeMesh, FVector(-18.f, -30.f, 141.f), FRotator::ZeroRotator,
			FVector(0.20f, 0.42f, 0.09f), FLinearColor(16.0f, 0.6f, 0.6f, 1.0f), true, false);
		AddMeshPart(TEXT("LightbarBlue"), CubeMesh, FVector(-18.f, 30.f, 141.f), FRotator::ZeroRotator,
			FVector(0.20f, 0.42f, 0.09f), FLinearColor(0.6f, 2.5f, 18.0f, 1.0f), true, false);

		UPointLightComponent* RedLight = NewObject<UPointLightComponent>(Cruiser, TEXT("RedBeacon"));
		RedLight->SetupAttachment(Root);
		RedLight->SetRelativeLocation(FVector(-18.f, -45.f, 165.f));
		RedLight->SetLightColor(FLinearColor(1.0f, 0.08f, 0.08f));
		RedLight->SetIntensity(20000.0f);
		RedLight->SetAttenuationRadius(1500.0f);
		RedLight->SetCastShadows(false);
		RedLight->RegisterComponent();
		OutRedLights.Add(RedLight);

		UPointLightComponent* BlueLight = NewObject<UPointLightComponent>(Cruiser, TEXT("BlueBeacon"));
		BlueLight->SetupAttachment(Root);
		BlueLight->SetRelativeLocation(FVector(-18.f, 45.f, 165.f));
		BlueLight->SetLightColor(FLinearColor(0.10f, 0.35f, 1.0f));
		BlueLight->SetIntensity(0.0f);
		BlueLight->SetAttenuationRadius(1500.0f);
		BlueLight->SetCastShadows(false);
		BlueLight->RegisterComponent();
		OutBlueLights.Add(BlueLight);

		// Side-mounted Sheriff markings (readable from both sides)
		for (const float Side : {-1.f, 1.f})
		{
			UTextRenderComponent* Label = NewObject<UTextRenderComponent>(Cruiser, *FString::Printf(TEXT("SheriffSide_%s"), Side < 0 ? TEXT("L") : TEXT("R")));
			Label->SetupAttachment(Root);
			Label->SetRelativeLocationAndRotation(FVector(-10.f, Side * 98.f, 78.f), FRotator(0.f, Side < 0 ? -90.f : 90.f, 0.f));
			Label->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
			Label->SetWorldSize(18.0f);
			Label->SetTextRenderColor(FColor(242, 232, 185));
			Label->SetText(FText::FromString(TEXT("SHERIFF")));
			Label->RegisterComponent();
		}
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
		World->GetTimerManager().ClearTimer(CruiserDriveTimer);
		World->GetTimerManager().ClearTimer(TrafficMonitorTimer);
	}
	ActiveCruisers.Reset();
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
	const bool bFatal = IncidentEvent.Kind == TEXT("firearm_death");
	const APawn* VictimPawn = Cast<APawn>(IncidentEvent.Victim);
	const bool bPvPIncident = VictimPawn && VictimPawn->IsPlayerControlled()
		&& IsValid(Suspect) && Suspect != VictimPawn;
	const int32 DesiredBump = bFatal ? 2 : 1;
	WantedLevel = FMath::Clamp(FMath::Max(WantedLevel + DesiredBump, (bPvPIncident && bFatal) ? 2 : 1), 1, 3);
	BroadcastWantedState();

	int32 LivingOfficers = 0;
	for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Officer : DispatchedOfficers)
	{
		if (Officer.IsValid() && (!Officer->GetHealthComponent() || !Officer->GetHealthComponent()->IsDead()))
		{
			++LivingOfficers;
		}
	}
	int32 PendingInCruisers = 0;
	for (const FCountyActiveCruiser& Unit : ActiveCruisers)
	{
		if (Unit.Actor.IsValid() && !Unit.bArrived)
		{
			PendingInCruisers += Unit.PendingOfficers;
		}
	}
	const int32 DesiredOfficers = WantedLevel >= 2 ? 3 : 2;
	const int32 SpawnCount = FMath::Max(0, DesiredOfficers - (LivingOfficers + PendingInCruisers));
	if (SpawnCount > 0)
	{
		DispatchSquadAround(IncidentEvent.Location, Suspect, SpawnCount);
	}

	if (!World->GetTimerManager().IsTimerActive(DispatchMonitorTimer))
	{
		World->GetTimerManager().SetTimer(
			DispatchMonitorTimer, this, &UCountyPoliceDispatchSubsystem::TickDispatchMonitor, 0.28f, true);
	}
	if (!World->GetTimerManager().IsTimerActive(CruiserDriveTimer))
	{
		World->GetTimerManager().SetTimer(
			CruiserDriveTimer, this, &UCountyPoliceDispatchSubsystem::TickCruiserDriving, 0.033f, true);
	}
}

FVector UCountyPoliceDispatchSubsystem::FindGroundedRoadSpawn(
	const FVector& Anchor,
	const float MinDistCm,
	const float MaxDistCm,
	const FVector& PreferredDir) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return Anchor + PreferredDir.GetSafeNormal2D() * MinDistCm;
	}
	const FVector BaseDir = PreferredDir.IsNearlyZero() ? FVector::ForwardVector : PreferredDir.GetSafeNormal2D();
	FVector BestRoadPos = FVector::ZeroVector;
	bool bFoundRoad = false;
	FVector BestFlatPos = FVector::ZeroVector;
	bool bFoundFlat = false;
	float BestRoadScore = -MAX_flt;

	// Sample 12 bearings between 300-500 ft (9,000-15,000 cm), preferring real grounded roads with clear sky above.
	static const float AngleOffsetsDeg[] = { 0.f, 25.f, -25.f, 55.f, -55.f, 90.f, -90.f, 125.f, -125.f, 155.f, -155.f, 180.f };
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyPoliceRoadSpawn), true);
	for (const float OffsetDeg : AngleOffsetsDeg)
	{
		const FVector Dir = BaseDir.RotateAngleAxis(OffsetDeg, FVector::UpVector).GetSafeNormal2D();
		for (const float Dist : { FMath::Lerp(MinDistCm, MaxDistCm, 0.35f), FMath::Lerp(MinDistCm, MaxDistCm, 0.85f) })
		{
			const FVector ProbeXY = Anchor + Dir * Dist;
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, ProbeXY + FVector(0.f, 0.f, 6000.f), ProbeXY - FVector(0.f, 0.f, 6000.f), ECC_WorldStatic, Params))
			{
				continue;
			}
			if (Hit.ImpactNormal.Z < 0.85f)
			{
				continue;
			}
			// Ensure clear headroom above the spawn spot so we never spawn inside buildings or under roofs.
			FHitResult CeilingHit;
			if (World->LineTraceSingleByChannel(CeilingHit, Hit.ImpactPoint + FVector(0.f, 0.f, 45.f), Hit.ImpactPoint + FVector(0.f, 0.f, 420.f), ECC_WorldStatic, Params))
			{
				continue;
			}
			const FString ActorName = Hit.GetActor() ? Hit.GetActor()->GetName() : FString();
			const FString CompName = Hit.GetComponent() ? Hit.GetComponent()->GetName() : FString();
			const FString Combined = (ActorName + TEXT(" ") + CompName).ToLower();
			const bool bIsRoad = Combined.Contains(TEXT("road")) || Combined.Contains(TEXT("highway"))
				|| Combined.Contains(TEXT("street")) || Combined.Contains(TEXT("asphalt"))
				|| Combined.Contains(TEXT("avenue")) || Combined.Contains(TEXT("lane"))
				|| Combined.Contains(TEXT("pavement")) || Combined.Contains(TEXT("drive"));
			if (bIsRoad)
			{
				const float AlignmentBonus = 180.0f - FMath::Abs(OffsetDeg);
				if (AlignmentBonus > BestRoadScore)
				{
					BestRoadScore = AlignmentBonus;
					BestRoadPos = Hit.ImpactPoint;
					bFoundRoad = true;
				}
			}
			else if (!bFoundFlat)
			{
				BestFlatPos = Hit.ImpactPoint;
				bFoundFlat = true;
			}
		}
	}
	if (bFoundRoad)
	{
		return BestRoadPos;
	}
	if (bFoundFlat)
	{
		return BestFlatPos;
	}
	return ResolveGroundLocation(Anchor + BaseDir * MinDistCm);
}

void UCountyPoliceDispatchSubsystem::SpawnOfficersExitingCruiser(AActor* Cruiser, AActor* Suspect, const int32 OfficerCount)
{
	UWorld* World = GetWorld();
	UClass* OfficerClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr, SheriffCharClassPath);
	UCountyFirearmDefinition* HandgunDef = LoadObject<UCountyFirearmDefinition>(nullptr, SheriffHandgunPath);
	UCountyFirearmDefinition* RifleDef = LoadObject<UCountyFirearmDefinition>(nullptr, SheriffRiflePath);
	if (!World || !OfficerClass || !IsValid(Cruiser))
	{
		return;
	}

	const FVector Anchor = IsValid(Suspect) ? Suspect->GetActorLocation() : Cruiser->GetActorLocation();
	const FVector Right = Cruiser->GetActorRightVector().GetSafeNormal2D();
	const FVector Fwd = Cruiser->GetActorForwardVector().GetSafeNormal2D();
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	for (int32 Index = 0; Index < OfficerCount; ++Index)
	{
		const float SideSign = (Index % 2 == 0) ? -1.0f : 1.0f;
		const float Longitudinal = (Index >= 2) ? -135.0f : -15.0f;
		const FVector DoorPos = ResolveGroundLocation(
			Cruiser->GetActorLocation() + Right * (SideSign * 155.0f) + Fwd * Longitudinal) + FVector(0.0f, 0.0f, 95.0f);
		const FRotator SpawnRot(0.0f, (Anchor - DoorPos).Rotation().Yaw, 0.0f);

		ATP_ThirdPersonCharacter* Deputy = World->SpawnActor<ATP_ThirdPersonCharacter>(OfficerClass, DoorPos, SpawnRot, SpawnParams);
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

		ACountyPoliceController* AI = World->SpawnActor<ACountyPoliceController>(ACountyPoliceController::StaticClass(), DoorPos, SpawnRot);
		if (AI)
		{
			AI->Possess(Deputy);
			AI->SetTargetSuspect(Suspect);
		}

		UCountyFirearmDefinition* ChosenDef = (WantedLevel >= 2 && RifleDef) ? RifleDef : (HandgunDef ? HandgunDef : RifleDef);
		if (ChosenDef)
		{
			ACountyFirearm* Weapon = World->SpawnActor<ACountyFirearm>(ACountyFirearm::StaticClass(), DoorPos, SpawnRot, SpawnParams);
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
	UE_LOG(LogTemp, Display, TEXT("CountyPolice: %d Sheriff deputy/deputies exited cruiser at %s."), OfficerCount, *Cruiser->GetActorLocation().ToCompactString());
}

void UCountyPoliceDispatchSubsystem::DispatchSquadAround(const FVector& IncidentLocation, AActor* Suspect, const int32 OfficerCount)
{
	UWorld* World = GetWorld();
	if (!World || OfficerCount <= 0)
	{
		return;
	}

	// Spawn Sheriff patrol cruiser 300-500 ft (9,000-15,000 cm) away on a grounded road/clear spot!
	// Officers stay seated inside the cruiser until it drives up, brakes cleanly within 40-60 ft, and stops.
	const FVector Anchor = IsValid(Suspect) ? Suspect->GetActorLocation() : IncidentLocation;
	const float BaseAngleDeg = FMath::FRandRange(0.0f, 360.0f);
	const FVector PreferredDir(FMath::Cos(FMath::DegreesToRadians(BaseAngleDeg)), FMath::Sin(FMath::DegreesToRadians(BaseAngleDeg)), 0.0f);
	const FVector CruiserPos = FindGroundedRoadSpawn(Anchor, 9000.0f, 15000.0f, PreferredDir);
	const FRotator CruiserYaw(0.0f, (Anchor - CruiserPos).Rotation().Yaw, 0.0f);

	if (DispatchedCruisers.Num() < 2)
	{
		if (AActor* Cruiser = SpawnCruiserProp(World, CruiserPos, CruiserYaw, RedLights, BlueLights))
		{
			DispatchedCruisers.Add(Cruiser);
			FCountyActiveCruiser Unit;
			Unit.Actor = Cruiser;
			Unit.PendingOfficers = OfficerCount;
			Unit.bArrived = false;
			ActiveCruisers.Add(Unit);
			UE_LOG(LogTemp, Display, TEXT("CountyPolice: Dispatched Sheriff cruiser %.0f ft away (carrying %d officers)."),
				FVector::Dist2D(Anchor, CruiserPos) / 30.48f, OfficerCount);
			return;
		}
	}
	// If max cruisers are already deployed, reinforce from an existing cruiser's doors (or nearest road spot).
	for (const TWeakObjectPtr<AActor>& Existing : DispatchedCruisers)
	{
		if (Existing.IsValid())
		{
			SpawnOfficersExitingCruiser(Existing.Get(), Suspect, OfficerCount);
			return;
		}
	}
}

void UCountyPoliceDispatchSubsystem::TickCruiserDriving()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	AActor* Suspect = CurrentSuspect.Get();
	const bool bHasLivingSuspect = IsValid(Suspect)
		&& (!Suspect->FindComponentByClass<UCountyHealthComponent>() || !Suspect->FindComponentByClass<UCountyHealthComponent>()->IsDead());
	if (!bHasLivingSuspect)
	{
		World->GetTimerManager().ClearTimer(CruiserDriveTimer);
		return;
	}

	constexpr float DeltaSeconds = 0.033f;
	constexpr float StopDistanceCm = 1500.0f; // 49 ft (center of 40-60 ft standoff range)
	bool bAnyDriving = false;

	for (FCountyActiveCruiser& Unit : ActiveCruisers)
	{
		AActor* Cruiser = Unit.Actor.Get();
		if (!IsValid(Cruiser) || Unit.bArrived)
		{
			continue;
		}
		bAnyDriving = true;
		Unit.ElapsedSeconds += DeltaSeconds;

		const FVector CurrentPos = Cruiser->GetActorLocation();
		const FVector SuspectPos = Suspect->GetActorLocation();
		const float DistToSuspect = FVector::Dist2D(CurrentPos, SuspectPos);
		if (DistToSuspect <= 1800.0f || Unit.ElapsedSeconds >= 18.0f)
		{
			// Brake cleanly and have officers exit the cruiser onto the ground!
			Unit.bArrived = true;
			const int32 Exiting = FMath::Max(1, Unit.PendingOfficers);
			Unit.PendingOfficers = 0;
			SpawnOfficersExitingCruiser(Cruiser, Suspect, Exiting);
			continue;
		}

		FVector ToSuspect = (SuspectPos - CurrentPos).GetSafeNormal2D();
		// Light obstacle-avoidance whisker trace so the cruiser steers around buildings while approaching.
		FCollisionQueryParams ObstacleParams(SCENE_QUERY_STAT(CountyCruiserSteer), true, Cruiser);
		ObstacleParams.AddIgnoredActor(Suspect);
		FHitResult ForwardHit;
		const FVector BumperPos = CurrentPos + FVector(0.f, 0.f, 80.f) + ToSuspect * 260.f;
		if (World->LineTraceSingleByChannel(ForwardHit, BumperPos, BumperPos + ToSuspect * 700.f, ECC_WorldStatic, ObstacleParams)
			&& ForwardHit.ImpactNormal.Z < 0.7f)
		{
			const FVector Side = FVector::CrossProduct(FVector::UpVector, ToSuspect).GetSafeNormal2D();
			ToSuspect = (ToSuspect + Side * 0.9f).GetSafeNormal2D();
		}

		const FVector TargetPos = CurrentPos + ToSuspect * FMath::Max(0.0f, DistToSuspect - StopDistanceCm + 400.0f);
		const float ApproachSpeed = FMath::Clamp((DistToSuspect - 1200.0f) * 1.9f, 380.0f, 2150.0f);
		GroundAndOrientCruiser(Cruiser, TargetPos, DeltaSeconds, ApproachSpeed, Suspect);
	}

	if (!bAnyDriving)
	{
		World->GetTimerManager().ClearTimer(CruiserDriveTimer);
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
	if (TrafficStopOfficer.IsValid())
	{
		if (ACountyPoliceController* AI = Cast<ACountyPoliceController>(TrafficStopOfficer->GetController()))
		{
			AI->Destroy();
		}
		TrafficStopOfficer->Destroy();
	}
	TrafficStopCruiser.Reset();
	TrafficStopOfficer.Reset();
	TrafficStopState = ECountyTrafficStopState::None;
	TrafficStopStatusText = FText::GetEmpty();
	OverSpeedLimitSeconds = 0.0f;
	StoppedForStopSeconds = 0.0f;
	TrafficStopElapsedSeconds = 0.0f;
	OfficerExitWaitSeconds = 0.0f;
}

bool UCountyPoliceDispatchSubsystem::IsPlayerAimingAtPolice(const AActor* PlayerOrVehicle) const
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC) return false;
	const UCountyEquipmentComponent* Eq = PC->FindComponentByClass<UCountyEquipmentComponent>();
	if (!Eq || !Eq->IsAiming() || !Eq->GetCurrentWeapon()) return false;

	FVector EyeLoc;
	FRotator EyeRot;
	PC->GetPlayerViewPoint(EyeLoc, EyeRot);
	const FVector LookDir = EyeRot.Vector().GetSafeNormal();
	auto LookingAt = [&](const AActor* Target)
	{
		if (!IsValid(Target)) return false;
		const FVector ToTarget = Target->GetActorLocation() + FVector(0, 0, 75.f) - EyeLoc;
		const float Dist = ToTarget.Size();
		return Dist <= 4200.f && FVector::DotProduct(LookDir, ToTarget.GetSafeNormal()) > 0.88f;
	};
	if (LookingAt(TrafficStopOfficer.Get()) || LookingAt(TrafficStopCruiser.Get()))
	{
		return true;
	}
	for (const TWeakObjectPtr<ATP_ThirdPersonCharacter>& Off : DispatchedOfficers)
	{
		if (LookingAt(Off.Get())) return true;
	}
	return false;
}

void UCountyPoliceDispatchSubsystem::EscalateTrafficStopToShootout(AActor* Suspect, const FText& Reason)
{
	UWorld* World = GetWorld();
	if (!World || TrafficStopState == ECountyTrafficStopState::HostileShootout) return;
	TrafficStopState = ECountyTrafficStopState::HostileShootout;
	TrafficStopStatusText = Reason;
	AActor* Target = IsValid(Suspect) ? Suspect : UGameplayStatics::GetPlayerPawn(World, 0);
	if (ATP_ThirdPersonCharacter* Deputy = TrafficStopOfficer.Get())
	{
		ACountyPoliceController* AI = Cast<ACountyPoliceController>(Deputy->GetController());
		if (!AI)
		{
			AI = World->SpawnActor<ACountyPoliceController>(ACountyPoliceController::StaticClass(),
				Deputy->GetActorLocation(), Deputy->GetActorRotation());
			if (AI) AI->Possess(Deputy);
		}
		if (AI)
		{
			AI->SetTargetSuspect(Target);
			UCountyFirearmDefinition* HandgunDef = LoadObject<UCountyFirearmDefinition>(nullptr, SheriffHandgunPath);
			if (HandgunDef)
			{
				ACountyFirearm* Gun = World->SpawnActor<ACountyFirearm>(ACountyFirearm::StaticClass(),
					Deputy->GetActorLocation() + FVector(0, 0, 80.f), Deputy->GetActorRotation());
				if (Gun)
				{
					Gun->SetDefinition(HandgunDef);
					Gun->SetEquipped(Deputy, true);
					AI->SetAssignedWeapon(Gun);
				}
			}
		}
		DispatchedOfficers.AddUnique(Deputy);
	}
	TriggerDispatchAlert(Target ? Target->GetActorLocation() : FVector::ZeroVector, Target);
	UE_LOG(LogTemp, Warning, TEXT("CountyPolice: traffic stop escalated to SHOOTOUT! %s"), *Reason.ToString());
}

void UCountyPoliceDispatchSubsystem::GroundAndOrientCruiser(AActor* Cruiser, const FVector& TargetPos,
	const float DeltaSeconds, const float MaxSpeedCmS, const AActor* IgnoreActor)
{
	if (!IsValid(Cruiser) || !GetWorld()) return;
	const FVector Current = Cruiser->GetActorLocation();
	FVector ToTarget = TargetPos - Current;
	ToTarget.Z = 0.0f;
	const float Dist = ToTarget.Size();
	FVector NextXY = Current;
	float MoveDist = 0.0f;
	float DesiredYaw = Cruiser->GetActorRotation().Yaw;
	if (Dist > 40.0f)
	{
		const FVector Dir = ToTarget / Dist;
		DesiredYaw = Dir.Rotation().Yaw;
		const float Step = FMath::Min(Dist, MaxSpeedCmS * DeltaSeconds);
		NextXY = Current + Dir * Step;
		MoveDist = Step;
	}
	// Multi-point ground trace so the cruiser ALWAYS hugs the asphalt & slopes naturally (never flies!).
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyCruiserGround), true, Cruiser);
	if (IgnoreActor) Params.AddIgnoredActor(IgnoreActor);
	if (TrafficStopOfficer.IsValid()) Params.AddIgnoredActor(TrafficStopOfficer.Get());
	auto TraceZ = [&](const FVector& P) -> float
	{
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0, 0, 1200.f), P - FVector(0, 0, 2200.f), ECC_WorldStatic, Params))
		{
			return Hit.ImpactPoint.Z;
		}
		return P.Z;
	};
	const float NewYaw = FMath::FInterpTo(Cruiser->GetActorRotation().Yaw, DesiredYaw, DeltaSeconds, 3.8f);
	const FVector Fwd = FRotator(0.f, NewYaw, 0.f).Vector().GetSafeNormal2D();
	const float CenterZ = TraceZ(NextXY);
	const float FrontZ = TraceZ(NextXY + Fwd * 145.f);
	const float RearZ = TraceZ(NextXY - Fwd * 145.f);
	const float PitchDeg = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(FrontZ - RearZ, 290.f)), -18.f, 18.f);
	Cruiser->SetActorLocationAndRotation(FVector(NextXY.X, NextXY.Y, CenterZ + 2.0f), FRotator(PitchDeg, NewYaw, 0.0f));

	// Spin all four wheels strictly proportional to horizontal ground distance!
	if (MoveDist > 0.1f)
	{
		CruiserWheelSpinDeg = FMath::Fmod(CruiserWheelSpinDeg + (MoveDist / CruiserWheelRadiusCm) * 57.29578f, 360.0f);
		TArray<UStaticMeshComponent*> Comps;
		Cruiser->GetComponents<UStaticMeshComponent>(Comps);
		for (UStaticMeshComponent* C : Comps)
		{
			if (C && C->GetName().StartsWith(TEXT("CruiserWheel_")))
			{
				const bool bLeft = C->GetRelativeLocation().Y < 0.0f;
				C->SetRelativeRotation(FRotator(bLeft ? CruiserWheelSpinDeg : -CruiserWheelSpinDeg, bLeft ? 180.0f : 0.0f, 0.0f));
			}
		}
	}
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
		else if (TrafficStopState == ECountyTrafficStopState::PullOverOrdered || TrafficStopState == ECountyTrafficStopState::OfficerApproaching)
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
			const FVector CruiserLoc = FindGroundedRoadSpawn(VehicleActor->GetActorLocation(), 9000.0f, 12000.0f, BackDir);
			const FRotator CruiserYaw(0.0f, (VehicleActor->GetActorLocation() - CruiserLoc).Rotation().Yaw, 0.0f);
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

	// Check at ANY time during a stop if player aims a firearm at the officer or cruiser!
	if ((TrafficStopState == ECountyTrafficStopState::PullOverOrdered || TrafficStopState == ECountyTrafficStopState::OfficerApproaching)
		&& IsPlayerAimingAtPolice(VehicleActor))
	{
		EscalateTrafficStopToShootout(UGameplayStatics::GetPlayerPawn(World, 0),
			FText::FromString(TEXT("WEAPON DRAWN ON DEPUTY — LETHAL FORCE AUTHORIZED!")));
		return;
	}

	if (TrafficStopState == ECountyTrafficStopState::PullOverOrdered)
	{
		TrafficStopElapsedSeconds += DeltaSeconds;
		bBeaconPhaseRed = !bBeaconPhaseRed;
		for (const TWeakObjectPtr<UPointLightComponent>& Light : RedLights)
		{
			if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 20000.0f : 0.0f);
		}
		for (const TWeakObjectPtr<UPointLightComponent>& Light : BlueLights)
		{
			if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 0.0f : 20000.0f);
		}
		if (TrafficStopCruiser.IsValid())
		{
			// Ground-hug behind the player's bumper (never clip, never fly!)
			const FVector DesiredPos = VehicleActor->GetActorLocation() - VehicleActor->GetActorForwardVector().GetSafeNormal2D() * 820.0f;
			const float TargetSpeed = FMath::Clamp(SpeedMPH * 44.704f + 420.0f, 320.0f, 2600.0f);
			GroundAndOrientCruiser(TrafficStopCruiser.Get(), DesiredPos, DeltaSeconds, TargetSpeed, VehicleActor);
		}
		if (SpeedMPH <= 4.5f)
		{
			const float CruiserDist = TrafficStopCruiser.IsValid()
				? FVector::Dist2D(TrafficStopCruiser->GetActorLocation(), VehicleActor->GetActorLocation())
				: 0.0f;
			if (CruiserDist > 2100.0f)
			{
				TrafficStopStatusText = FText::FromString(TEXT("HOLD STILL — SHERIFF CRUISER APPROACHING..."));
			}
			else
			{
				StoppedForStopSeconds += DeltaSeconds;
				TrafficStopStatusText = FText::FromString(TEXT("HOLD STILL — DEPUTY STEPPING OUT OF CRUISER..."));
				if (StoppedForStopSeconds >= 0.9f && TrafficStopCruiser.IsValid())
				{
					UClass* OfficerClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr, SheriffCharClassPath);
					if (OfficerClass)
					{
						const FVector DoorPos = ResolveGroundLocation(
							TrafficStopCruiser->GetActorLocation() - TrafficStopCruiser->GetActorRightVector() * 145.0f) + FVector(0, 0, 95.f);
						const FRotator FaceCar(0.f, (VehicleActor->GetActorLocation() - DoorPos).Rotation().Yaw, 0.f);
						FActorSpawnParameters SP;
						SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
						if (ATP_ThirdPersonCharacter* Deputy = World->SpawnActor<ATP_ThirdPersonCharacter>(OfficerClass, DoorPos, FaceCar, SP))
						{
							if (UCountyCharacterAppearanceComponent* App = Deputy->GetAppearanceComponent())
							{
								App->ApplyCustomizationIndices(0, 0, 7, 3, 2, 1, 5, false, 0);
							}
							TrafficStopOfficer = Deputy;
						}
					}
					TrafficStopState = ECountyTrafficStopState::OfficerApproaching;
					OfficerExitWaitSeconds = 0.0f;
				}
			}
		}
		else
		{
			StoppedForStopSeconds = 0.0f;
			const float CruiserDist = TrafficStopCruiser.IsValid()
				? FVector::Dist2D(TrafficStopCruiser->GetActorLocation(), VehicleActor->GetActorLocation())
				: 0.0f;
			const bool bHighSpeedFlee = (SpeedMPH > Zone.SpeedLimitMPH + 25.0f && TrafficStopElapsedSeconds >= 2.2f);
			if ((CruiserDist <= 2600.0f && TrafficStopElapsedSeconds >= 12.0f) || bHighSpeedFlee)
			{
				EscalateTrafficStopToShootout(VehicleActor,
					FText::FromString(TEXT("EVADING TRAFFIC STOP — SHOTS FIRED / PURSUIT ACTIVE!")));
			}
		}
	}
	else if (TrafficStopState == ECountyTrafficStopState::OfficerApproaching)
	{
		OfficerExitWaitSeconds += DeltaSeconds;
		bBeaconPhaseRed = !bBeaconPhaseRed;
		for (const TWeakObjectPtr<UPointLightComponent>& Light : RedLights) { if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 20000.0f : 0.0f); }
		for (const TWeakObjectPtr<UPointLightComponent>& Light : BlueLights) { if (Light.IsValid()) Light->SetIntensity(bBeaconPhaseRed ? 0.0f : 20000.0f); }

		// If player drives away while deputy is walking up -> IMMEDIATE gunfire & pursuit!
		if (SpeedMPH > 12.0f || (TrafficStopOfficer.IsValid() && FVector::Dist2D(TrafficStopOfficer->GetActorLocation(), VehicleActor->GetActorLocation()) > 1600.0f))
		{
			EscalateTrafficStopToShootout(VehicleActor,
				FText::FromString(TEXT("FLEEING FROM OFFICER — DEPUTIES OPENING FIRE!")));
			return;
		}

		ATP_ThirdPersonCharacter* Deputy = TrafficStopOfficer.Get();
		if (IsValid(Deputy))
		{
			const FVector WindowPos = VehicleActor->GetActorLocation() - VehicleActor->GetActorRightVector().GetSafeNormal2D() * 195.0f;
			FVector ToWindow = WindowPos - Deputy->GetActorLocation();
			ToWindow.Z = 0.0f;
			const float Dist = ToWindow.Size();
			if (Dist > 120.0f && OfficerExitWaitSeconds < 5.5f)
			{
				const FVector StepDir = ToWindow / Dist;
				const FVector NextLoc = ResolveGroundLocation(Deputy->GetActorLocation() + StepDir * FMath::Min(Dist, 210.0f * DeltaSeconds)) + FVector(0, 0, 95.f);
				Deputy->SetActorLocationAndRotation(NextLoc, FRotator(0.f, StepDir.Rotation().Yaw, 0.f));
				TrafficStopStatusText = FText::FromString(TEXT("DEPUTY WALKING TO YOUR WINDOW... (DON'T DRIVE AWAY)"));
				return;
			}
		}
		// Deputy reached the window -> issue speeding ticket!
		const int32 OverMph = FMath::Max(1, FMath::RoundToInt(RecordedViolationMPH - TrafficStopLimitMPH));
		LastTicketCents = FMath::Clamp(15000 + OverMph * 1000, 15000, 50000);
		if (UCountyConstructionSubsystem* ConSys = World->GetSubsystem<UCountyConstructionSubsystem>())
		{
			ConSys->DebitPlayer(LastTicketCents, FString::Printf(TEXT("Speeding Citation (%d/%d MPH)"),
				FMath::RoundToInt(RecordedViolationMPH), FMath::RoundToInt(TrafficStopLimitMPH)));
		}
		TrafficStopState = ECountyTrafficStopState::CitationIssued;
		CitationDisplayRemainingSeconds = 4.0f;
		TrafficStopStatusText = FText::FromString(FString::Printf(
			TEXT("SPEEDING TICKET ISSUED ($%d) — DEPUTY RETURNING TO CRUISER"), LastTicketCents / 100));
		RecordedViolationMPH = 0.0f;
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
		World->GetTimerManager().ClearTimer(CruiserDriveTimer);
	}
	ActiveCruisers.Reset();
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
