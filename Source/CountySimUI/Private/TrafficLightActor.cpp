// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "CountySimUI/TrafficLightActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TimelineComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Net/UnrealNetwork.h"

ATrafficLightActor::ATrafficLightActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(false);

	// Create components
	PoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PoleMesh"));
	RootComponent = PoleMesh;

	LightHousingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightHousingMesh"));
	LightHousingMesh->SetupAttachment(PoleMesh);

	RedLightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RedLightMesh"));
	RedLightMesh->SetupAttachment(LightHousingMesh);

	YellowLightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("YellowLightMesh"));
	YellowLightMesh->SetupAttachment(LightHousingMesh);

	GreenLightMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreenLightMesh"));
	GreenLightMesh->SetupAttachment(LightHousingMesh);

	RedPointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RedPointLight"));
	RedPointLight->SetupAttachment(RedLightMesh);
	RedPointLight->SetLightColor(FLinearColor(1.0f, 0.0f, 0.0f));
	RedPointLight->Intensity = 0.0f;
	RedPointLight->AttenuationRadius = LightAttenuationRadius;
	RedPointLight->bUseInverseSquaredFalloff = false;
	RedPointLight->LightFalloffExponent = 2.0f;
	RedPointLight->CastShadows = false;

	YellowPointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("YellowPointLight"));
	YellowPointLight->SetupAttachment(YellowLightMesh);
	YellowPointLight->SetLightColor(FLinearColor(1.0f, 1.0f, 0.0f));
	YellowPointLight->Intensity = 0.0f;
	YellowPointLight->AttenuationRadius = LightAttenuationRadius;
	YellowPointLight->bUseInverseSquaredFalloff = false;
	YellowPointLight->LightFalloffExponent = 2.0f;
	YellowPointLight->CastShadows = false;

	GreenPointLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GreenPointLight"));
	GreenPointLight->SetupAttachment(GreenLightMesh);
	GreenPointLight->SetLightColor(FLinearColor(0.0f, 1.0f, 0.0f));
	GreenPointLight->Intensity = 0.0f;
	GreenPointLight->AttenuationRadius = LightAttenuationRadius;
	GreenPointLight->bUseInverseSquaredFalloff = false;
	GreenPointLight->LightFalloffExponent = 2.0f;
	GreenPointLight->CastShadows = false;

	// Default phase sequence: NS Green -> NS Yellow -> All Red -> EW Green -> EW Yellow -> All Red
	PhaseSequence = {
		ETrafficLightPhase::NorthSouth,
		ETrafficLightPhase::NorthSouth,  // Yellow phase
		ETrafficLightPhase::AllRed,
		ETrafficLightPhase::EastWest,
		ETrafficLightPhase::EastWest,  // Yellow phase
		ETrafficLightPhase::AllRed
	};

	// Create timeline component
	TransitionTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("TransitionTimeline"));
}

void ATrafficLightActor::BeginPlay()
{
	Super::BeginPlay();

	InitializeComponents();
	ValidatePhaseSequence();

	if (HasAuthority() && bAutoCycleEnabled)
	{
		PhaseTimer = GetCurrentPhaseDuration();
	}

	UpdateLightVisuals();
}

void ATrafficLightActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IntersectionManager)
	{
		UnregisterFromIntersectionManager();
	}

	Super::EndPlay(EndPlayReason);
}

void ATrafficLightActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority() || !bAutoCycleEnabled) return;

	PhaseTimer -= DeltaTime;
	if (PhaseTimer <= 0.0f)
	{
		CycleToNextPhase();
	}
}

void ATrafficLightActor::InitializeComponents()
{
	// Create dynamic material instances for emissive control
	if (RedLightMesh && RedLightMesh->GetMaterial(0))
	{
		RedLightMaterial = UMaterialInstanceDynamic::Create(RedLightMesh->GetMaterial(0), this);
		RedLightMesh->SetMaterial(0, RedLightMaterial);
	}
	if (YellowLightMesh && YellowLightMesh->GetMaterial(0))
	{
		YellowLightMaterial = UMaterialInstanceDynamic::Create(YellowLightMesh->GetMaterial(0), this);
		YellowLightMesh->SetMaterial(0, YellowLightMaterial);
	}
	if (GreenLightMesh && GreenLightMesh->GetMaterial(0))
	{
		GreenLightMaterial = UMaterialInstanceDynamic::Create(GreenLightMesh->GetMaterial(0), this);
		GreenLightMesh->SetMaterial(0, GreenLightMaterial);
	}

	// Setup transition timeline
	if (TransitionCurve && TransitionTimeline)
	{
		FOnTimelineFloatStatic TimelineProgress;
		TimelineProgress.BindWeakLambda(this, [this](float) { OnPhaseTransition(); });
		TransitionTimeline->AddInterpFloat(TransitionCurve, TimelineProgress);
		TransitionTimeline->SetTimelineLength(TransitionDuration);
		TransitionTimeline->SetLooping(false);
	}
}

void ATrafficLightActor::UpdateLightVisuals()
{
	// Reset all lights
	SetLightEmissive(RedLightMaterial, 0.0f);
	SetLightEmissive(YellowLightMaterial, 0.0f);
	SetLightEmissive(GreenLightMaterial, 0.0f);

	RedPointLight->SetIntensity(0.0f);
	YellowPointLight->SetIntensity(0.0f);
	GreenPointLight->SetIntensity(0.0f);

	// Apply current state
	switch (CurrentState)
	{
	case ETrafficLightState::Red:
		SetLightEmissive(RedLightMaterial, 1.0f);
		RedPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::Yellow:
		SetLightEmissive(YellowLightMaterial, 1.0f);
		YellowPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::Green:
		SetLightEmissive(GreenLightMaterial, 1.0f);
		GreenPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::RedYellow:
		SetLightEmissive(RedLightMaterial, 1.0f);
		SetLightEmissive(YellowLightMaterial, 1.0f);
		RedPointLight->SetIntensity(LightIntensity);
		YellowPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::FlashingRed:
		// Handled by blinking logic (could use timer)
		SetLightEmissive(RedLightMaterial, 1.0f);
		RedPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::FlashingYellow:
		SetLightEmissive(YellowLightMaterial, 1.0f);
		YellowPointLight->SetIntensity(LightIntensity);
		break;
	case ETrafficLightState::Off:
		// All lights off
		break;
	}
}

void ATrafficLightActor::SetLightState(ETrafficLightState NewState)
{
	if (CurrentState == NewState) return;

	CurrentState = NewState;
	UpdateLightVisuals();
	OnRep_CurrentState();
}

void ATrafficLightActor::SetPhase(ETrafficLightPhase NewPhase)
{
	if (CurrentPhase == NewPhase) return;

	CurrentPhase = NewPhase;
	
	// Update light state based on phase
	switch (CurrentPhase)
	{
	case ETrafficLightPhase::NorthSouth:
		SetLightState(ETrafficLightState::Green);
		break;
	case ETrafficLightPhase::EastWest:
		SetLightState(ETrafficLightState::Green);
		break;
	case ETrafficLightPhase::Pedestrian:
		SetLightState(ETrafficLightState::Red);
		break;
	case ETrafficLightPhase::AllRed:
		SetLightState(ETrafficLightState::Red);
		break;
	}

	OnRep_CurrentPhase();
}

void ATrafficLightActor::SetAutoCycleEnabled(bool bEnabled)
{
	bAutoCycleEnabled = bEnabled;
	if (bEnabled && HasAuthority())
	{
		PhaseTimer = GetCurrentPhaseDuration();
	}
}

void ATrafficLightActor::TriggerNextPhase()
{
	if (HasAuthority())
	{
		CycleToNextPhase();
	}
}

void ATrafficLightActor::RegisterWithIntersectionManager(AActor* Manager)
{
	IntersectionManager = Manager;
	// In a full implementation, the manager would coordinate phases across all lights
}

void ATrafficLightActor::UnregisterFromIntersectionManager()
{
	IntersectionManager = nullptr;
}

void ATrafficLightActor::OnPhaseTransition()
{
	// Timeline callback for smooth transitions
	// Could be used for fading between states
}

void ATrafficLightActor::CycleToNextPhase()
{
	CurrentPhaseIndex = (CurrentPhaseIndex + 1) % PhaseSequence.Num();
	ETrafficLightPhase NextPhase = PhaseSequence[CurrentPhaseIndex];
	
	// Handle yellow transition phases
	ETrafficLightState TargetState;
	switch (NextPhase)
	{
	case ETrafficLightPhase::NorthSouth:
	case ETrafficLightPhase::EastWest:
		TargetState = ETrafficLightState::Green;
		break;
	case ETrafficLightPhase::AllRed:
		TargetState = ETrafficLightState::Red;
		break;
	case ETrafficLightPhase::Pedestrian:
		TargetState = ETrafficLightState::Red;
		break;
	default:
		TargetState = ETrafficLightState::Red;
		break;
	}

	// Play transition timeline
	if (TransitionTimeline)
	{
		TransitionTimeline->PlayFromStart();
	}

	SetPhase(NextPhase);
	PhaseTimer = GetCurrentPhaseDuration();
}

void ATrafficLightActor::SetLightEmissive(TObjectPtr<UMaterialInstanceDynamic> Material, float Intensity)
{
	if (Material)
	{
		Material->SetScalarParameterValue(TEXT("EmissiveIntensity"), Intensity);
		Material->SetVectorParameterValue(TEXT("EmissiveColor"), 
			Material == RedLightMaterial ? RedColor : 
			Material == YellowLightMaterial ? YellowColor : GreenColor);
	}
}

void ATrafficLightActor::OnRep_CurrentState()
{
	UpdateLightVisuals();
}

void ATrafficLightActor::OnRep_CurrentPhase()
{
	// Phase change replicated, update visuals
	UpdateLightVisuals();
}

float ATrafficLightActor::GetCurrentPhaseDuration() const
{
	switch (CurrentPhase)
	{
	case ETrafficLightPhase::NorthSouth:
	case ETrafficLightPhase::EastWest:
		return GreenDuration;
	case ETrafficLightPhase::AllRed:
		return AllRedDuration;
	case ETrafficLightPhase::Pedestrian:
		return 10.0f; // Pedestrian crossing time
	default:
		return RedDuration;
	}
}

void ATrafficLightActor::ValidatePhaseSequence()
{
	if (PhaseSequence.Num() == 0)
	{
		// Default sequence
		PhaseSequence = {
			ETrafficLightPhase::NorthSouth,
			ETrafficLightPhase::NorthSouth,
			ETrafficLightPhase::AllRed,
			ETrafficLightPhase::EastWest,
			ETrafficLightPhase::EastWest,
			ETrafficLightPhase::AllRed
		};
	}

	// Ensure we have at least one green phase for each direction
	bool bHasNS = false, bHasEW = false;
	for (ETrafficLightPhase Phase : PhaseSequence)
	{
		if (Phase == ETrafficLightPhase::NorthSouth) bHasNS = true;
		if (Phase == ETrafficLightPhase::EastWest) bHasEW = true;
	}

	if (!bHasNS || !bHasEW)
	{
		UE_LOG(LogTemp, Warning, TEXT("Traffic light %s has incomplete phase sequence"), *GetName());
	}
}

void ATrafficLightActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATrafficLightActor, CurrentState);
	DOREPLIFETIME(ATrafficLightActor, CurrentPhase);
	DOREPLIFETIME(ATrafficLightActor, bAutoCycleEnabled);
}