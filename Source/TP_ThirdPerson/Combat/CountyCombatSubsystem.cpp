// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatSubsystem.h"

#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatTarget.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyProjectile.h"
#include "Combat/CountyTrainingRange.h"
#include "Construction/CountyBusinessActors.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"

#include "Perception/AISense_Hearing.h"
#include "Components/BillboardComponent.h"
#include "Components/DecalComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Attenuation.h"
#include "Camera/CameraActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UnrealClient.h"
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
	TAutoConsoleVariable<float> CVarImpactMarkLifetime(
		TEXT("County.Combat.ImpactMarkSeconds"), 12.0f, TEXT("Lifetime of small world surface marks."));
	TAutoConsoleVariable<float> CVarImpactSpriteLifetime(
		TEXT("County.Combat.ImpactSpriteSeconds"), 0.10f, TEXT("Lifetime of the small impact sprite burst."));

	FColor GetImpactSpriteColor(const EPhysicalSurface Surface)
	{
		switch (Surface)
		{
		case SurfaceType1: return FColor(255, 195, 116);
		case SurfaceType2: return FColor(180, 171, 157);
		case SurfaceType3: return FColor(154, 119, 83);
		case SurfaceType4: return FColor(122, 88, 56);
		case SurfaceType5: return FColor(122, 120, 66);
		case SurfaceType6: return FColor(189, 227, 240);
		case SurfaceType8: return FColor(187, 32, 34);
		case SurfaceType9: return FColor(245, 222, 163);
		default: return FColor(175, 164, 153);
		}
	}

	UTexture2D* MakeImpactSprite(const FColor InColor)
	{
		constexpr int32 Size = 16;
		uint8 Pixels[Size * Size * 4];
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const FVector2D Offset((2.0 * X + 1.0) / Size - 1.0, (2.0 * Y + 1.0) / Size - 1.0);
				const float Opacity = FMath::Clamp((1.0 - Offset.Size()) * 2.75, 0.0, 1.0);
				const int32 Index = (Y * Size + X) * 4;
				Pixels[Index] = InColor.B;
				Pixels[Index + 1] = InColor.G;
				Pixels[Index + 2] = InColor.R;
				Pixels[Index + 3] = static_cast<uint8>(Opacity * 255.0f);
			}
		}
		UTexture2D* Texture = UTexture2D::CreateTransient(
			Size, Size, PF_B8G8R8A8, NAME_None, TConstArrayView64<uint8>(Pixels, UE_ARRAY_COUNT(Pixels)));
		if (Texture)
		{
			Texture->NeverStream = true;
			Texture->UpdateResource();
		}
		return Texture;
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
	UWorld* World = GetWorld();
	if (!World || !Hit.bBlockingHit || World->GetNetMode() == NM_DedicatedServer
		|| Hit.ImpactPoint.ContainsNaN() || Hit.ImpactNormal.IsNearlyZero())
	{
		return;
	}

	const bool bCharacter = Surface == SurfaceType8;
	UPrimitiveComponent* HitComponent = Hit.GetComponent();
	if (bCharacter && (!Cast<USkeletalMeshComponent>(HitComponent) || Hit.BoneName.IsNone()))
	{
		return;
	}

	const FCountySurfaceImpactEffect* Effect = Definition ? Definition->FindImpactEffect(Surface) : nullptr;
	// An unspecified character or vehicle profile may use its local surface
	// defaults. A generic concrete asset must not override them.
	if (Effect && Effect->Surface.GetValue() != Surface)
	{
		Effect = nullptr;
	}
	if (Effect && Effect->Particle)
	{
		const FRotator Orientation = Hit.ImpactNormal.Rotation();
		if (bCharacter)
		{
			UNiagaraFunctionLibrary::SpawnSystemAttached(Effect->Particle, HitComponent, Hit.BoneName,
				Hit.ImpactPoint, Orientation, EAttachLocation::KeepWorldPosition, true, true, ENCPoolMethod::AutoRelease);
		}
		else
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Effect->Particle, Hit.ImpactPoint,
				Orientation, FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
		}
	}
	else
	{
		SpawnImpactSprites(Hit, Surface);
	}

	USoundBase* Sound = Effect && Effect->Sound ? Effect->Sound.Get() : GetDefaultImpactSound(Surface);
	if (Sound)
	{
		const float Pitch = Surface == SurfaceType4 ? 0.73f : (Surface == SurfaceType9 ? 0.87f : 1.0f);
		PlaySpatialSound(Sound, Hit.ImpactPoint, bCharacter ? 0.35f : 0.65f, Pitch);
	}

	UMaterialInterface* DecalMaterial = Effect ? Effect->ImpactMarkMaterial.Get() : nullptr;
	if (!DecalMaterial && !bCharacter && HitComponent && Surface != SurfaceType5 && Surface != SurfaceType6)
	{
		if (!DefaultImpactDecal)
		{
			DefaultImpactDecal = LoadObject<UMaterialInterface>(
				nullptr, TEXT("/Game/ModularSubwayTunnels/Materials/Decals/MI_Dirt_2.MI_Dirt_2"));
		}
		DecalMaterial = DefaultImpactDecal;
	}
	if (DecalMaterial && HitComponent && HitComponent->bReceivesDecals)
	{
		const float Radius = Effect && Effect->ImpactMarkMaterial
			? FMath::Clamp(0.5f * Effect->ImpactMarkSizeCm, 0.3f, 1.5f) : 0.8f;
		const float Life = FMath::Clamp(CVarImpactMarkLifetime.GetValueOnGameThread(), 0.1f, 60.0f);
		UDecalComponent* Mark = UGameplayStatics::SpawnDecalAttached(DecalMaterial, FVector(0.35f, Radius, Radius),
			HitComponent, Hit.BoneName, Hit.ImpactPoint, (-Hit.ImpactNormal).Rotation(),
			EAttachLocation::KeepWorldPosition, 0.0f);
		if (Mark)
		{
			Mark->SetUsingAbsoluteScale(true);
			Mark->SetWorldScale3D(FVector::OneVector);
			RegisterTransientVisual(Mark, Life);
		}
	}
}

void UCountyCombatSubsystem::SpawnImpactSprites(const FHitResult& Hit, const EPhysicalSurface Surface)
{
	// Keep the fallback to a small burst of cards with no collision. Characters
	// use bone attachment and world surfaces use their hit component if present.
	UWorld* World = GetWorld();
	if (!World || !World->GetWorldSettings())
	{
		return;
	}
	TObjectPtr<UTexture2D>& Texture = ImpactSpriteTextures.FindOrAdd(static_cast<uint8>(Surface));
	if (!Texture)
	{
		Texture = MakeImpactSprite(GetImpactSpriteColor(Surface));
	}
	if (!Texture)
	{
		return;
	}

	const float Life = FMath::Clamp(CVarImpactSpriteLifetime.GetValueOnGameThread(), 0.03f, 0.3f);
	const bool bCharacter = Surface == SurfaceType8;
	const FVector Normal = Hit.ImpactNormal.GetSafeNormal();
	FVector Tangent, Bitangent;
	Normal.FindBestAxisVectors(Tangent, Bitangent);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UBillboardComponent* Sprite = NewObject<UBillboardComponent>(World->GetWorldSettings());
		Sprite->SetMobility(EComponentMobility::Movable);
		Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sprite->SetGenerateOverlapEvents(false);
		Sprite->SetCanEverAffectNavigation(false);
		Sprite->SetCastShadow(false);
		Sprite->SetHiddenInGame(false);
		Sprite->bIsScreenSizeScaled = false;
		Sprite->SetSprite(Texture);
		if (UPrimitiveComponent* Component = Hit.GetComponent())
		{
			Sprite->SetupAttachment(Component, Hit.BoneName);
		}
		Sprite->RegisterComponent();
		const double Angle = (Index + 0.25) * 2.0 * UE_DOUBLE_PI / 3.0;
		const FVector Lateral = Tangent * FMath::Cos(Angle) + Bitangent * FMath::Sin(Angle);
		const FVector Point = Hit.ImpactPoint + Normal * (0.3 + Index * 0.31) + Lateral * (0.28 + Index * 0.35);
		Sprite->SetWorldTransform(FTransform(FQuat::Identity, Point, FVector(bCharacter ? 0.042 : 0.055)));
		RegisterTransientVisual(Sprite, Life * (0.75f + Index * 0.125f));
	}
}

USoundBase* UCountyCombatSubsystem::GetDefaultImpactSound(const EPhysicalSurface Surface)
{
	const TCHAR* AssetName = nullptr;
	switch (Surface)
	{
	case SurfaceType1:
	case SurfaceType9: AssetName = TEXT("County_Impact_Metal"); break;
	case SurfaceType3: AssetName = TEXT("County_Impact_Wood"); break;
	case SurfaceType6: AssetName = TEXT("County_Impact_Glass"); break;
	case SurfaceType7:
	case SurfaceType8: AssetName = TEXT("County_Impact_Paper"); break;
	default: AssetName = TEXT("County_Impact_Concrete"); break;
	}
	TObjectPtr<USoundBase>* Cached = ImpactSounds.Find(static_cast<uint8>(Surface));
	if (!Cached)
	{
		const FString Path = FString::Printf(TEXT("/Game/County/Combat/Audio/%s.%s"), AssetName, AssetName);
		Cached = &ImpactSounds.Add(static_cast<uint8>(Surface), LoadObject<USoundBase>(nullptr, *Path));
	}
	return Cached->Get();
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
	const FString& SourceEventId,
	const bool bFatal)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(Victim) || !Victim->HasAuthority() || World->GetNetMode() == NM_Client)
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
	Incident.Kind = bFatal ? TEXT("firearm_death") : TEXT("firearm_injury");
	OnIncidentReported.Broadcast(Incident);
}

void UCountyCombatSubsystem::RegisterPersistentNpc(const FName Id, UCountyCombatLifeComponent& Life)
{
	if (Id.IsNone() || !Life.GetOwner() || !Life.GetOwner()->HasAuthority())
	{
		return;
	}
	PersistentNpcs.Add(Id, &Life);
	if (DeceasedNpcIds.Contains(Id))
	{
		Life.RestorePersistentNpcDeath();
	}
}

void UCountyCombatSubsystem::RecordNpcDeath(const FName Id)
{
	if (!Id.IsNone() && GetWorld() && GetWorld()->GetNetMode() != NM_Client)
	{
		DeceasedNpcIds.Add(Id);
	}
}

void UCountyCombatSubsystem::CaptureDeceasedNpcIds(TArray<FName>& OutIds) const
{
	OutIds = DeceasedNpcIds.Array();
	OutIds.Sort(FNameLexicalLess());
}

void UCountyCombatSubsystem::RestoreDeceasedNpcIds(const TArray<FName>& Ids)
{
	if (!GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	DeceasedNpcIds.Reset();
	for (const FName Id : Ids)
	{
		if (!Id.IsNone())
		{
			DeceasedNpcIds.Add(Id);
			if (const TWeakObjectPtr<UCountyCombatLifeComponent>* Life = PersistentNpcs.Find(Id); Life && Life->IsValid())
			{
				Life->Get()->RestorePersistentNpcDeath();
			}
		}
	}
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

#if !UE_BUILD_SHIPPING
namespace
{
	static FAutoConsoleCommandWithWorld GCountyPreviewBulletImpactCmd(
		TEXT("County.PreviewBulletImpact"),
		TEXT("Spawns a clean test wall in front of the active camera, fires real projectiles, and captures a rendered HighResShot."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (!World) return;
			FTimerHandle DelayH;
			World->GetTimerManager().SetTimer(DelayH, [World]()
			{
				APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
				if (!PC) return;

				const FVector CamLoc(-24200.0f, -2200.0f, 1050.0f);
				const FRotator CamRot(0.0f, 0.0f, 0.0f);
				FActorSpawnParameters SP;
				SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				if (ACameraActor* Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CamLoc, CamRot, SP))
				{
					PC->SetViewTarget(Cam);
				}

				const FVector WallLoc = CamLoc + FVector(165.0f, 0.0f, 0.0f);
				if (AActor* TargetWall = World->SpawnActor<AActor>(AActor::StaticClass(), WallLoc, FRotator::ZeroRotator, SP))
				{
					UStaticMeshComponent* WallMesh = NewObject<UStaticMeshComponent>(TargetWall, TEXT("PreviewWallMesh"));
					TargetWall->SetRootComponent(WallMesh);
					if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
					{
						WallMesh->SetStaticMesh(Cube);
					}
					if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
					{
						if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, WallMesh))
						{
							Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.82f, 0.80f, 0.76f, 1.0f));
							WallMesh->SetMaterial(0, Mat);
						}
					}
					WallMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					WallMesh->SetCollisionResponseToAllChannels(ECR_Block);
					WallMesh->RegisterComponent();
					TargetWall->SetActorLocationAndRotation(WallLoc, FRotator::ZeroRotator);
					WallMesh->SetWorldScale3D(FVector(0.25f, 3.0f, 2.0f));
				}

				if (UCountyFirearmDefinition* RifleDef = UCountyFirearmDefinition::CreateArsenalDefinition(GetTransientPackage(), TEXT("carbine_m4_556")))
				{
					for (int32 i = -2; i <= 2; ++i)
					{
						const FVector ShotOrigin = CamLoc + FVector(28.0f, i * 16.0f, (i % 2) * 10.0f);
						if (ACountyProjectile* Proj = World->SpawnActor<ACountyProjectile>(ACountyProjectile::StaticClass(), ShotOrigin, CamRot, SP))
						{
							Proj->InitializeProjectile(PC->GetPawn(), nullptr, RifleDef, 27, 8800.0f, 0.35f, 0.0f, 3.0f, 30000.0f, FVector::ForwardVector);
						}
					}
				}

				FTimerHandle ShotH;
				World->GetTimerManager().SetTimer(ShotH, [World]()
				{
					FScreenshotRequest::RequestScreenshot(
						TEXT("C:/EnterpriseCountyBuild/Saved/BusinessVerification/BulletImpactPreview.png"), false, false);
					FTimerHandle QuitH;
					World->GetTimerManager().SetTimer(QuitH, [World]()
					{
						if (GEngine)
						{
							GEngine->Exec(World, TEXT("Quit"));
						}
					}, 1.0f, false);
				}, 0.8f, false);
			}, 4.5f, false);
		}));

	static FAutoConsoleCommandWithWorld GCountyPreviewGasStationCmd(
		TEXT("County.PreviewGasStation"),
		TEXT("Teleports the player car to the Mile Marker Gas Station and captures a rendered HighResShot with HUD."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (!World) return;
			FTimerHandle DelayH;
			World->GetTimerManager().SetTimer(DelayH, [World]()
			{
				APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
				APawn* Pawn = PC ? PC->GetPawn() : nullptr;
				APawn* VehiclePawn = (Pawn && Pawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
					? Pawn
					: nullptr;
				if (!VehiclePawn)
				{
					for (TActorIterator<APawn> It(World); It; ++It)
					{
						if (It->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
						{
							VehiclePawn = *It;
							break;
						}
					}
					if (VehiclePawn && PC)
					{
						if (ACharacter* Char = Cast<ACharacter>(Pawn))
						{
							CountyGameplayContracts::Vehicle::TryEnter(VehiclePawn, Char);
						}
						PC->Possess(VehiclePawn);
					}
				}
				if (VehiclePawn)
				{
					CountyGameplayContracts::Vehicle::RequestSafeDriverExitStop(VehiclePawn);
					VehiclePawn->SetActorLocationAndRotation(FVector(-7720.0f, 2260.0f, 640.0f), FRotator(0.0f, 162.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
					if (PC)
					{
						PC->SetControlRotation(FRotator(-4.0f, 162.0f, 0.0f));
					}
				}
				FTimerHandle ShotH;
				World->GetTimerManager().SetTimer(ShotH, [World]()
				{
					FScreenshotRequest::RequestScreenshot(
						TEXT("C:/EnterpriseCountyBuild/Saved/BusinessVerification/GasStationHudPreview.png"), true, false);
					FTimerHandle QuitH;
					World->GetTimerManager().SetTimer(QuitH, [World]()
					{
						if (GEngine)
						{
							GEngine->Exec(World, TEXT("Quit"));
						}
					}, 1.0f, false);
				}, 1.0f, false);
			}, 5.5f, false);
		}));
}
#endif

