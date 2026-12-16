// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatSubsystem.h"

#include "Combat/CountyCombatTarget.h"
#include "Combat/CountyTrainingRange.h"

#include "Perception/AISense_Hearing.h"
#include "Components/DecalComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Attenuation.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

namespace
{
	FLinearColor GetImpactMarkColor(const EPhysicalSurface Surface)
	{
		switch (Surface)
		{
		case SurfaceType1: return FLinearColor(0.20f, 0.22f, 0.24f, 1.0f);
		case SurfaceType2: return FLinearColor(0.18f, 0.17f, 0.15f, 1.0f);
		case SurfaceType3: return FLinearColor(0.24f, 0.15f, 0.09f, 1.0f);
		case SurfaceType4: return FLinearColor(0.23f, 0.16f, 0.11f, 1.0f);
		case SurfaceType5: return FLinearColor(0.12f, 0.17f, 0.10f, 1.0f);
		case SurfaceType6: return FLinearColor(0.14f, 0.23f, 0.27f, 1.0f);
		case SurfaceType8: return FLinearColor(0.68f, 0.54f, 0.34f, 1.0f);
		default: return FLinearColor(0.045f, 0.045f, 0.05f, 1.0f);
		}
	}
}

void UCountyCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CombatSoundAttenuation = NewObject<USoundAttenuation>(this, TEXT("CountyCombatSpatialAttenuation"));
	if (CombatSoundAttenuation)
	{
		FSoundAttenuationSettings& Settings = CombatSoundAttenuation->Attenuation;
		Settings.bAttenuate = true;
		Settings.bSpatialize = true;
		Settings.bAttenuateWithLPF = true;
		Settings.AttenuationShape = EAttenuationShape::Sphere;
		Settings.AttenuationShapeExtents = FVector(6500.0f, 0.0f, 0.0f);
		Settings.FalloffDistance = 9500.0f;
	}
}

void UCountyCombatSubsystem::SpawnImpactEffects(const FHitResult& Hit, const UCountyFirearmDefinition* Definition)
{
	const EPhysicalSurface Surface = Hit.PhysMaterial.IsValid()
		? UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get())
		: SurfaceType_Default;
	SpawnImpactEffectsForSurface(Hit, Definition, Surface);
}

void UCountyCombatSubsystem::SpawnImpactEffectsForSurface(
	const FHitResult& Hit,
	const UCountyFirearmDefinition* Definition,
	const EPhysicalSurface Surface)
{
	if (!GetWorld() || !Hit.bBlockingHit)
	{
		return;
	}
	const FCountySurfaceImpactEffect* Effect = Definition ? Definition->FindImpactEffect(Surface) : nullptr;
	if (Effect && Effect->Particle)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Effect->Particle, Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
	}
	if (Effect && Effect->Sound)
	{
		PlaySpatialSound(Effect->Sound, Hit.ImpactPoint, 0.8f);
	}

	if (!Hit.GetComponent() || !Hit.GetActor())
	{
		return;
	}
	while (ImpactMarks.Num() >= MaximumImpactMarks)
	{
		FActiveImpactMark Oldest = ImpactMarks[0];
		if (Oldest.Component.IsValid())
		{
			Oldest.Component->DestroyComponent();
		}
		GetWorld()->GetTimerManager().ClearTimer(Oldest.ExpiryTimer);
		ImpactMarks.RemoveAt(0, 1, EAllowShrinking::No);
	}

	USceneComponent* MarkComponent = nullptr;
	if (Effect && Effect->ImpactMarkMaterial)
	{
		const float Size = FMath::Clamp(Effect->ImpactMarkSizeCm, 1.0f, 24.0f);
		MarkComponent = UGameplayStatics::SpawnDecalAttached(
			Effect->ImpactMarkMaterial,
			FVector(Size, Size, 3.0f),
			Hit.GetComponent(),
			Hit.BoneName,
			Hit.ImpactPoint + Hit.ImpactNormal * 0.5f,
			Hit.ImpactNormal.Rotation(),
			EAttachLocation::KeepWorldPosition,
			DefaultImpactMarkLifetimeSeconds);
	}
	else
	{
		static UStaticMesh* MarkMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		static UMaterialInterface* MarkBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		UStaticMeshComponent* MeshMark = NewObject<UStaticMeshComponent>(Hit.GetActor());
		if (MeshMark && MarkMesh)
		{
			MeshMark->SetMobility(EComponentMobility::Movable);
			MeshMark->SetStaticMesh(MarkMesh);
			MeshMark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MeshMark->SetCastShadow(false);
			MeshMark->SetReceivesDecals(false);
			MeshMark->SetRelativeScale3D(FVector(0.018f, 0.018f, 0.005f));
			MeshMark->SetupAttachment(Hit.GetComponent(), Hit.BoneName);
			MeshMark->RegisterComponent();
			const FTransform MarkTransform(
				FRotationMatrix::MakeFromZ(Hit.ImpactNormal).Rotator(), Hit.ImpactPoint + Hit.ImpactNormal * 0.4f);
			MeshMark->SetWorldTransform(MarkTransform);
			if (MarkBaseMaterial)
			{
				if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(MarkBaseMaterial, MeshMark))
				{
					Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.01f, 0.01f, 0.01f, 1.0f));
					MeshMark->SetMaterial(0, Material);
				}
			}
			MarkComponent = MeshMark;
		}
	}

	if (MarkComponent)
	{
		RegisterTransientVisual(MarkComponent, DefaultImpactMarkLifetimeSeconds);
	}

	if (!Effect || !Effect->Particle)
	{
		static UStaticMesh* SparkMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		static UMaterialInterface* SparkBaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
		if (SparkMesh && SparkBaseMaterial && GetWorld()->GetWorldSettings())
		{
			UStaticMeshComponent* SparkComponent = NewObject<UStaticMeshComponent>(GetWorld()->GetWorldSettings());
			if (SparkComponent)
			{
				SparkComponent->SetMobility(EComponentMobility::Movable);
				SparkComponent->SetStaticMesh(SparkMesh);
				SparkComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SparkComponent->SetCastShadow(false);
				SparkComponent->SetReceivesDecals(false);
				SparkComponent->RegisterComponent();
				SparkComponent->SetWorldLocation(Hit.ImpactPoint + Hit.ImpactNormal * 1.2f);
				SparkComponent->SetWorldScale3D(FVector(0.025f));
				if (UMaterialInstanceDynamic* SparkMaterial = UMaterialInstanceDynamic::Create(SparkBaseMaterial, SparkComponent))
				{
					SparkMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(12.0f, 8.0f, 2.5f, 1.0f));
					SparkComponent->SetMaterial(0, SparkMaterial);
				}
				RegisterTransientVisual(SparkComponent, 0.05f);
			}
		}
	}
}

void UCountyCombatSubsystem::SpawnBulletTracerTrail(
	const FVector& StartLocation,
	const FVector& EndLocation,
	const FLinearColor& Color,
	const float LifetimeSeconds)
{
	if (!GetWorld() || !GetWorld()->GetWorldSettings())
	{
		return;
	}
	const FVector Delta = EndLocation - StartLocation;
	const float Length = Delta.Size();
	if (Length < 10.0f)
	{
		return;
	}

	static UStaticMesh* TracerCylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static UMaterialInterface* EmissiveMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
	if (!TracerCylinderMesh || !EmissiveMaterial)
	{
		return;
	}

	UStaticMeshComponent* TracerComponent = NewObject<UStaticMeshComponent>(GetWorld()->GetWorldSettings());
	if (!TracerComponent)
	{
		return;
	}
	TracerComponent->SetMobility(EComponentMobility::Movable);
	TracerComponent->SetStaticMesh(TracerCylinderMesh);
	TracerComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TracerComponent->SetCastShadow(false);
	TracerComponent->SetReceivesDecals(false);
	TracerComponent->RegisterComponent();
	const FVector Midpoint = (StartLocation + EndLocation) * 0.5f;
	const FRotator TracerRotation = FRotationMatrix::MakeFromZ(Delta / Length).Rotator();
	TracerComponent->SetWorldTransform(FTransform(
		TracerRotation, Midpoint, FVector(0.007f, 0.007f, Length / 100.0f)));
	if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(EmissiveMaterial, TracerComponent))
	{
		const FLinearColor HDRColor(Color.R * 10.0f, Color.G * 10.0f, Color.B * 10.0f, 1.0f);
		Material->SetVectorParameterValue(TEXT("Color"), HDRColor);
		TracerComponent->SetMaterial(0, Material);
	}
	RegisterTransientVisual(TracerComponent, FMath::Max(0.03f, FMath::Min(LifetimeSeconds, 0.09f)));
}

void UCountyCombatSubsystem::BroadcastHitFeedback(AActor* Instigator, const int32 AppliedDamage, const bool bKilled)
{
	if (AppliedDamage > 0)
	{
		OnHitFeedback.Broadcast(Instigator, AppliedDamage, bKilled);
	}
}

void UCountyCombatSubsystem::RegisterTransientVisual(USceneComponent* Component, const float LifetimeSeconds)
{
	if (!Component || !GetWorld())
	{
		return;
	}
	while (ImpactMarks.Num() >= MaximumImpactMarks)
	{
		FActiveImpactMark Oldest = ImpactMarks[0];
		if (Oldest.Component.IsValid())
		{
			Oldest.Component->DestroyComponent();
		}
		GetWorld()->GetTimerManager().ClearTimer(Oldest.ExpiryTimer);
		ImpactMarks.RemoveAt(0, 1, EAllowShrinking::No);
	}
	FActiveImpactMark Entry;
	Entry.Component = Component;
	GetWorld()->GetTimerManager().SetTimer(
		Entry.ExpiryTimer,
		FTimerDelegate::CreateUObject(this, &UCountyCombatSubsystem::ExpireImpactMark, Entry.Component),
		LifetimeSeconds,
		false);
	ImpactMarks.Add(Entry);
}

void UCountyCombatSubsystem::PlaySpatialSound(
	USoundBase* Sound,
	const FVector& Location,
	const float Volume,
	const float Pitch) const
{
	if (GetWorld() && Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(), Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.0f, CombatSoundAttenuation);
	}
}

void UCountyCombatSubsystem::ClearImpactMarks()
{
	if (GetWorld())
	{
		for (FActiveImpactMark& Mark : ImpactMarks)
		{
			GetWorld()->GetTimerManager().ClearTimer(Mark.ExpiryTimer);
			if (Mark.Component.IsValid())
			{
				Mark.Component->DestroyComponent();
			}
		}
	}
	ImpactMarks.Reset();
}

void UCountyCombatSubsystem::ReportNoise(
	AActor* Instigator,
	const FVector& Location,
	const float Loudness,
	const float MaxRangeCm,
	const FName NoiseType)
{
	if (!GetWorld())
	{
		return;
	}

	FCountyNoiseEvent Event;
	Event.Location = Location;
	Event.Loudness = FMath::Max(0.0f, Loudness);
	Event.MaxRangeCm = FMath::Max(0.0f, MaxRangeCm);
	Event.NoiseType = NoiseType;
	Event.Instigator = Instigator;
	OnNoiseEmitted.Broadcast(Event);
	UAISense_Hearing::ReportNoiseEvent(GetWorld(), Location, Event.Loudness, Instigator, Event.MaxRangeCm, NoiseType);
}

void UCountyCombatSubsystem::ReportInjuryIncident(
	AActor* Victim,
	AActor* Instigator,
	const FVector& Location,
	const FString& SourceEventId)
{
	UWorld* World = GetWorld();
	if (!World || !Victim)
	{
		return;
	}

	// Training-range exclusion: combat targets and anything owned by a
	// training range actor never produce incidents. This seam is the only
	// place range exclusion is decided, so tests can target it directly.
	if (Cast<ACountyCombatTarget>(Victim))
	{
		return;
	}
	for (TActorIterator<ACountyTrainingRange> RangeIt(World); RangeIt; ++RangeIt)
	{
		if (RangeIt->IsRangeOwned(Victim))
		{
			return;
		}
	}

	// Dedup key: victim identity + source event id. Repeated reports of the
	// same source event within this world collapse to one broadcast.
	const FString VictimId = Victim->GetPathName();
	const FString IncidentKey = VictimId + TEXT("|") + SourceEventId;
	if (ReportedIncidentKeys.Contains(IncidentKey))
	{
		return;
	}
	ReportedIncidentKeys.Add(IncidentKey);

	FCountyIncidentEvent Incident;
	Incident.IncidentKey = IncidentKey;
	Incident.Victim = Victim;
	Incident.Instigator = Instigator;
	Incident.Location = Location;
	Incident.Kind = TEXT("firearm_injury");
	OnIncidentReported.Broadcast(Incident);
}

void UCountyCombatSubsystem::Deinitialize()
{
	ClearImpactMarks();
	Super::Deinitialize();
}

void UCountyCombatSubsystem::ExpireImpactMark(TWeakObjectPtr<USceneComponent> Component)
{
	if (Component.IsValid())
	{
		Component->DestroyComponent();
	}
	ImpactMarks.RemoveAll([Component](const FActiveImpactMark& Entry)
	{
		return !Entry.Component.IsValid() || Entry.Component == Component;
	});
}

