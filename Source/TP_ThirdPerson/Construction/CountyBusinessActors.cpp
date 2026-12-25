// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyBusinessActors.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "CountyGameplayContracts/DealershipVehicleAssets.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "UObject/ConstructorHelpers.h"
#include "Sound/SoundWave.h"

namespace
{
	UMaterialInterface* MakeBizColor(UObject* Outer, const FName Name, const FLinearColor Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Mat = Base ? UMaterialInstanceDynamic::Create(Base, Outer, Name) : nullptr)
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			return Mat;
		}
		return Base;
	}

	void ConfigureBusinessBody(USkeletalMeshComponent* Mesh, USceneComponent* Root,
		TObjectPtr<UAnimSequence>& Idle, TObjectPtr<UAnimSequence>& Walk)
	{
		static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyAsset(
			TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
		static ConstructorHelpers::FObjectFinder<UPhysicsAsset> PhysicsAsset(
			TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin"));
		static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAsset(
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
		static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAsset(
			TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
		Idle = IdleAsset.Object;
		Walk = WalkAsset.Object;
		Mesh->SetupAttachment(Root);
		Mesh->SetSkeletalMesh(BodyAsset.Object);
		Mesh->SetPhysicsAsset(PhysicsAsset.Object);
		Mesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
	}

	void UpdateBusinessBody(USkeletalMeshComponent* Mesh, UAnimSequence* NewSequence)
	{
		if (!Mesh || !NewSequence || Mesh->bPauseAnims)
		{
			return;
		}
		const UAnimSingleNodeInstance* Anim = Mesh->GetSingleNodeInstance();
		if (!Anim || Anim->GetAnimationAsset() != NewSequence)
		{
			Mesh->PlayAnimation(NewSequence, true);
		}
	}
	FString GetBusinessVoiceAssetPath(const ECountyBusinessType Type)
	{
		switch (Type)
		{
		case ECountyBusinessType::CarDealership: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_CarDealership.Ment_Bus_CarDealership");
		case ECountyBusinessType::RetailStore: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_RetailStore.Ment_Bus_RetailStore");
		case ECountyBusinessType::Restaurant: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Restaurant.Ment_Bus_Restaurant");
		case ECountyBusinessType::GasStation: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_GasStation.Ment_Bus_GasStation");
		case ECountyBusinessType::Landlord: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Landlord.Ment_Bus_Landlord");
		case ECountyBusinessType::ContractorBuilder: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Contractor.Ment_Bus_Contractor");
		case ECountyBusinessType::Factory: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Factory.Ment_Bus_Factory");
		case ECountyBusinessType::Farm: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Farm.Ment_Bus_Farm");
		case ECountyBusinessType::BotanicalCoop: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_BotanicalCoop.Ment_Bus_BotanicalCoop");
		case ECountyBusinessType::SynthesisLab: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_SynthesisLab.Ment_Bus_SynthesisLab");
		case ECountyBusinessType::Laundromat: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Laundromat.Ment_Bus_Laundromat");
		case ECountyBusinessType::Arcade: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_Arcade.Ment_Bus_Arcade");
		case ECountyBusinessType::RealEstateBrokerage: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_RealEstate.Ment_Bus_RealEstate");
		case ECountyBusinessType::DoctorsOffice: return TEXT("/Game/County/Audio/Tutorial/Ment_Bus_DoctorsOffice.Ment_Bus_DoctorsOffice");
		default: return TEXT("/Game/County/Audio/Tutorial/Ment_Counter.Ment_Counter");
		}
	}
}

// ============================================================
// ACountyBusinessCounter
// ============================================================
ACountyBusinessCounter::ACountyBusinessCounter()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("CounterRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CounterInteractBox"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(120.0f, 110.0f, 120.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	CounterText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CounterText"));
	CounterText->SetupAttachment(Root);
	CounterText->SetRelativeLocation(FVector(0.0f, 0.0f, 175.0f));
	CounterText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	CounterText->SetWorldSize(22.0f);
	CounterText->SetTextRenderColor(FColor(120, 235, 255));
}

void ACountyBusinessCounter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildVisuals();
}

void ACountyBusinessCounter::BuildVisuals()
{
	if (Parts.Num() > 0) return;
	AddPart(FVector(0.0f, 0.0f, 48.0f), FVector(0.85f, 1.80f, 0.96f), FLinearColor(0.28f, 0.19f, 0.12f, 1.0f)); // Timber Desk
	AddPart(FVector(0.0f, 0.0f, 99.0f), FVector(0.95f, 1.92f, 0.08f), FLinearColor(0.75f, 0.77f, 0.80f, 1.0f)); // Counter Top
	AddPart(FVector(-12.0f, -35.0f, 124.0f), FVector(0.18f, 0.44f, 0.34f), FLinearColor(0.12f, 0.16f, 0.22f, 1.0f), false); // Register / Monitor
	AddPart(FVector(4.0f, -35.0f, 126.0f), FVector(0.05f, 0.36f, 0.26f), FLinearColor(0.18f, 0.75f, 0.95f, 1.0f), false); // Screen Glow
}

UStaticMeshComponent* ACountyBusinessCounter::AddPart(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, const bool bBlock)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
	Mesh->SetupAttachment(Root);
	Mesh->RegisterComponent();
	if (Cube) Mesh->SetStaticMesh(Cube);
	Mesh->SetRelativeLocation(RelLoc);
	Mesh->SetRelativeScale3D(Scale);
	Mesh->SetCollisionProfileName(bBlock ? TEXT("BlockAll") : TEXT("NoCollision"));
	Mesh->SetMaterial(0, MakeBizColor(Mesh, TEXT("CounterMat"), Color));
	Parts.Add(Mesh);
	return Mesh;
}

void ACountyBusinessCounter::ConfigureCounter(const FString& InPlotId, const ECountyBusinessType InBusinessType)
{
	PlotId = InPlotId;
	BusinessType = InBusinessType;
	BuildVisuals();
}

void ACountyBusinessCounter::RefreshDisplay(const FCountyBusinessOperationState& OpState, const FString& StepPrompt)
{
	BusinessType = OpState.BusinessType;
	CurrentPrompt = FString::Printf(TEXT("E  %s (%s)"), *StepPrompt, OpState.bIsOpen ? TEXT("OPEN") : TEXT("Open on Phone [P]"));
	if (CounterText)
	{
		CounterText->SetTextRenderColor(OpState.bIsOpen ? FColor(110, 255, 165) : FColor(255, 200, 95));
		CounterText->SetText(FText::FromString(FString::Printf(
			TEXT("%s\n[%s] · Queue: %d · Loops: %d · Rev: $%lld\n[E] %s"),
			*UCountyConstructionSubsystem::GetBusinessDisplayName(OpState.BusinessType),
			OpState.bIsOpen ? TEXT("OPEN FOR CUSTOMERS") : TEXT("CLOSED — Open via [P]"),
			OpState.CustomerQueueCount,
			OpState.LoopsCompleted,
			OpState.TotalRevenueCents / 100,
			*StepPrompt)));
	}
}

FText ACountyBusinessCounter::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	return FText::FromString(CurrentPrompt);
}

bool ACountyBusinessCounter::Interact_Implementation(AActor* /*Interactor*/)
{
	if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		return Sys->AdvanceBusinessLoopStep(PlotId, true);
	}
	return false;
}

// ============================================================
// ACountyEmployeeCharacter
// ============================================================
ACountyEmployeeCharacter::ACountyEmployeeCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("EmpRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("EmpInteract"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(55.0f, 55.0f, 100.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractBox->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);

	OverheadLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("EmpLabel"));
	OverheadLabel->SetupAttachment(Root);
	OverheadLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 205.0f));
	OverheadLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	OverheadLabel->SetWorldSize(18.0f);
	OverheadLabel->SetTextRenderColor(FColor(240, 240, 255));

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	ConfigureBusinessBody(BodyMesh, Root, BodyIdle, BodyWalk);
	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("EmployeeHealth"));
	CombatLifeComponent = CreateDefaultSubobject<UCountyCombatLifeComponent>(TEXT("CombatLife"));
}

void ACountyEmployeeCharacter::BeginPlay()
{
	Super::BeginPlay();
	PreviousAnimatedLocation = GetActorLocation();
	UpdateBusinessBody(BodyMesh, BodyIdle);
	if (HealthComponent)
	{
		HealthComponent->OnDamageReceived.AddUniqueDynamic(this, &ACountyEmployeeCharacter::HandleShotDamage);
		HealthComponent->OnDeath.AddUniqueDynamic(this, &ACountyEmployeeCharacter::HandleDeath);
	}
}

void ACountyEmployeeCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyEmployeeCharacter, CachedPrompt);
	DOREPLIFETIME(ACountyEmployeeCharacter, LabelText);
}

void ACountyEmployeeCharacter::OnRep_Presentation()
{
	if (!bDeceased && OverheadLabel)
	{
		OverheadLabel->SetText(LabelText);
	}
}

void ACountyEmployeeCharacter::UpdateLocomotion()
{
	const FVector Location = GetActorLocation();
	UpdateBusinessBody(BodyMesh, FVector::DistSquared2D(Location, PreviousAnimatedLocation) > 0.25 ? BodyWalk : BodyIdle);
	PreviousAnimatedLocation = Location;
}

void ACountyEmployeeCharacter::HandleShotDamage(const FCountyDamageEvent& DamageEvent)
{
	if (HasAuthority() && !HealthComponent->IsDead() && DamageEvent.Category == ECountyDamageCategory::Projectile)
	{
		ShowSpeechReaction(TEXT("Call the sheriff!"), 4.5f);
		WaitTimer = 0.0f;
	}
}

void ACountyEmployeeCharacter::HandleDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	bDeceased = true;
	SetActorTickEnabled(false);
	InteractBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OverheadLabel->SetVisibility(false);
	if (HasAuthority())
	{
		SetLifeSpan(45.0f);
	}
}

void ACountyEmployeeCharacter::ConfigureEmployee(
	const FCountyEmployeeRecord& Record, const FVector& PlotCenterWorld, const FVector& CounterWorld)
{
	EmployeeId = Record.EmployeeId;
	AssignedPlotId = Record.AssignedPlotId;
	if (!EmployeeId.IsEmpty())
	{
		CombatLifeComponent->SetPersistentNpcId(FName(*FString::Printf(TEXT("employee.%s"), *EmployeeId)));
	}
	PatrolCenter = CounterWorld.IsNearlyZero() ? PlotCenterWorld : FMath::Lerp(PlotCenterWorld, CounterWorld, 0.55f);
	TargetPoint = PatrolCenter + FVector(FMath::FRandRange(-280.0f, 280.0f), FMath::FRandRange(-280.0f, 280.0f), 0.0f);
	UpdateFromRecord(Record);
}

void ACountyEmployeeCharacter::UpdateFromRecord(const FCountyEmployeeRecord& Record)
{
	if (bDeceased)
	{
		return;
	}
	CachedPrompt = FString::Printf(TEXT("E  Praise %s (%s)"),
		*Record.FullName, *UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(Record.Role));
	if (OverheadLabel)
	{
		const FColor MoodCol = (Record.Happiness >= 70) ? FColor(115, 250, 145)
			: (Record.Happiness >= 35 ? FColor(255, 215, 95) : FColor(255, 95, 95));
		OverheadLabel->SetTextRenderColor(MoodCol);
		const FString SayLine = (SpeechTimer > 0.0f && !SpeechLine.IsEmpty())
			? (FString(TEXT("\n\"")) + SpeechLine + TEXT("\"")) : FString();
		LabelText = FText::FromString(FString::Printf(
			TEXT("%s [%s %s]\nPay: $%lld/hr · Mood: %d%% · Skill: %d%s"),
			*Record.FullName,
			*UCountyConstructionSubsystem::GetEmployeeRankDisplayName(Record.Rank),
			*UCountyConstructionSubsystem::GetEmployeeRoleDisplayName(Record.Role),
			Record.HourlyWageCents / 100,
			Record.Happiness,
			Record.Skill,
			*SayLine));
		OnRep_Presentation();
	}
}

void ACountyEmployeeCharacter::ShowSpeechReaction(const FString& Line, const float DurationSec)
{
	SpeechLine = Line;
	SpeechTimer = DurationSec;
}

void ACountyEmployeeCharacter::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDeceased)
	{
		return;
	}
	UpdateLocomotion();
	if (!HasAuthority())
	{
		return;
	}
	if (SpeechTimer > 0.0f)
	{
		SpeechTimer -= DeltaTime;
	}

	if (WaitTimer > 0.0f)
	{
		WaitTimer -= DeltaTime;
		if (WaitTimer <= 0.0f)
		{
			TargetPoint = PatrolCenter + FVector(FMath::FRandRange(-360.0f, 360.0f), FMath::FRandRange(-360.0f, 360.0f), 0.0f);
			TargetPoint.Z = GetActorLocation().Z;
		}
		return;
	}

	const FVector Cur = GetActorLocation();
	FVector ToTarget = TargetPoint - Cur;
	ToTarget.Z = 0.0f;
	const float Dist = ToTarget.Size();
	if (Dist < 30.0f)
	{
		WaitTimer = FMath::FRandRange(2.0f, 4.5f);
		return;
	}

	const FVector Dir = ToTarget / Dist;
	const float Step = FMath::Min(Dist, 145.0f * DeltaTime);
	FVector NextLoc = Cur + Dir * Step;
	NextLoc.Z = Cur.Z;
	SetActorLocation(NextLoc);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaTime, 6.0f));
}

FText ACountyEmployeeCharacter::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	return bDeceased ? FText::GetEmpty() : FText::FromString(CachedPrompt);
}

bool ACountyEmployeeCharacter::Interact_Implementation(AActor* /*Interactor*/)
{
	if (!HasAuthority() || HealthComponent->IsDead())
	{
		return false;
	}
	if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		return Sys->PraiseEmployee(EmployeeId);
	}
	return false;
}

// ============================================================
// ACountyBusinessMentorNPC
// ============================================================
ACountyBusinessMentorNPC::ACountyBusinessMentorNPC()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("MentorRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("MentorInteract"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(75.0f, 75.0f, 110.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	NameplateText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MentorNameplate"));
	NameplateText->SetupAttachment(Root);
	NameplateText->SetRelativeLocation(FVector(0.0f, 0.0f, 212.0f));
	NameplateText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	NameplateText->SetWorldSize(20.0f);
	NameplateText->SetTextRenderColor(FColor(255, 225, 105));

	VoiceAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MentorVoice"));
	VoiceAudio->SetupAttachment(Root);
	VoiceAudio->bAutoActivate = false;
	VoiceAudio->bIsUISound = true; // crisp voice audibility near player while moving
}

void ACountyBusinessMentorNPC::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildMentorVisuals();
}

void ACountyBusinessMentorNPC::BuildMentorVisuals()
{
	if (Parts.Num() > 0) return;
	// Distinguishable Teal Blazer + Khaki Business Mentor ("Coach Jordan")
	AddMentorPart(FVector(0.0f, -12.0f, 44.0f), FVector(0.19f, 0.19f, 0.86f), FLinearColor(0.45f, 0.39f, 0.30f, 1.0f));
	AddMentorPart(FVector(0.0f,  12.0f, 44.0f), FVector(0.19f, 0.19f, 0.86f), FLinearColor(0.45f, 0.39f, 0.30f, 1.0f));
	AddMentorPart(FVector(0.0f,   0.0f, 114.0f), FVector(0.30f, 0.48f, 0.64f), FLinearColor(0.10f, 0.56f, 0.58f, 1.0f));
	AddMentorPart(FVector(0.0f, -30.0f, 112.0f), FVector(0.14f, 0.14f, 0.56f), FLinearColor(0.86f, 0.70f, 0.58f, 1.0f));
	AddMentorPart(FVector(0.0f,  30.0f, 112.0f), FVector(0.14f, 0.14f, 0.56f), FLinearColor(0.86f, 0.70f, 0.58f, 1.0f));
	AddMentorPart(FVector(0.0f,   0.0f, 160.0f), FVector(0.25f, 0.25f, 0.26f), FLinearColor(0.86f, 0.70f, 0.58f, 1.0f));
	AddMentorPart(FVector(0.0f,   0.0f, 177.0f), FVector(0.28f, 0.26f, 0.08f), FLinearColor(0.28f, 0.18f, 0.10f, 1.0f));
}

UStaticMeshComponent* ACountyBusinessMentorNPC::AddMentorPart(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (Cube) Comp->SetStaticMesh(Cube);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetMaterial(0, MakeBizColor(Comp, TEXT("MentorMat"), Color));
	Parts.Add(Comp);
	return Comp;
}

void ACountyBusinessMentorNPC::ConfigureForPlot(
	const FString& InPlotId,
	const ECountyBusinessType InBusinessType,
	const FVector& PlotCenterWorld,
	const FVector& DeliveryBayWorld,
	const FVector& CounterWorld)
{
	PlotId = InPlotId;
	BusinessType = InBusinessType;
	BuildMentorVisuals();

	const float GroundZ = PlotCenterWorld.Z;
	TourStops.Reset();
	TourStops.Add(FVector(CounterWorld.X + 180.0f, CounterWorld.Y - 120.0f, GroundZ));   // Stop 0: Welcome near entrance
	TourStops.Add(FVector(DeliveryBayWorld.X, DeliveryBayWorld.Y + 180.0f, GroundZ));   // Stop 1: Curbside Delivery Bay
	TourStops.Add(FVector(CounterWorld.X, CounterWorld.Y + 130.0f, GroundZ));           // Stop 2: Business Operations Counter
	TourStops.Add(FVector(PlotCenterWorld.X + 260.0f, PlotCenterWorld.Y - 220.0f, GroundZ)); // Stop 3: Workforce & Machines Zone
	TourStops.Add(FVector(CounterWorld.X - 150.0f, CounterWorld.Y - 110.0f, GroundZ));  // Stop 4: Wrap & Open for Business

	if (NameplateText)
	{
		NameplateText->SetText(FText::FromString(FString::Printf(
			TEXT("Coach Jordan · %s Mentor\nPress [E] to Walk & Learn Business Loop"),
			*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType))));
	}
}

void ACountyBusinessMentorNPC::StartGuidedWalkthrough(const bool bWithVoice)
{
	bTourActive = true;
	TourStep = 0;
	bReachedCurrentStop = false;
	StepDwellTimer = 7.5f;
	TriggerStepSpeechAndMove(0, bWithVoice);
}

void ACountyBusinessMentorNPC::AdvanceWalkthroughStep(const bool bWithVoice)
{
	if (!bTourActive)
	{
		StartGuidedWalkthrough(bWithVoice);
		return;
	}
	++TourStep;
	if (TourStep >= TourStops.Num())
	{
		bTourActive = false;
		ActiveSubtitle = FString::Printf(
			TEXT("Coach Jordan: Walkthrough complete! Press [E] on me anytime to tour %s again."),
			*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType));
		SubtitleTimer = 6.0f;
		if (NameplateText)
		{
			NameplateText->SetText(FText::FromString(FString::Printf(
				TEXT("Coach Jordan · %s Mentor\nTour Complete · [E] Replay Walkthrough"),
				*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType))));
		}
		return;
	}
	bReachedCurrentStop = false;
	StepDwellTimer = 8.0f;
	TriggerStepSpeechAndMove(TourStep, bWithVoice);
}

void ACountyBusinessMentorNPC::TriggerStepSpeechAndMove(const int32 StepIndex, const bool bWithVoice)
{
	FString VoicePath;
	switch (StepIndex)
	{
	case 0:
		ActiveSubtitle = FString::Printf(
			TEXT("Coach Jordan: Welcome! Follow me around your %s — I'll show you the full business loop."),
			*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType));
		VoicePath = TEXT("/Game/County/Audio/Tutorial/Ment_Intro.Ment_Intro");
		break;
	case 1:
		ActiveSubtitle = TEXT("Coach Jordan: Step 1 — Delivery Bay. Materials & BuildMart equipment trucks unload right here.");
		VoicePath = TEXT("/Game/County/Audio/Tutorial/Ment_DeliveryBay.Ment_DeliveryBay");
		break;
	case 2:
		ActiveSubtitle = UCountyConstructionSubsystem::GetBusinessMentorOverview(BusinessType);
		VoicePath = GetBusinessVoiceAssetPath(BusinessType);
		break;
	case 3:
		ActiveSubtitle = TEXT("Coach Jordan: Step 3 — Phone [P] -> Employees & Businesses lets you hire all roles, praise/promote/pay staff & manage prices.");
		VoicePath = TEXT("/Game/County/Audio/Tutorial/Ment_Staff.Ment_Staff");
		break;
	default:
		ActiveSubtitle = TEXT("Coach Jordan: You're set! Open your Business on [P] and press [E] at the Counter to run a cycle.");
		VoicePath = TEXT("/Game/County/Audio/Tutorial/Ment_Wrap.Ment_Wrap");
		break;
	}
	SubtitleTimer = 9.0f;

	if (NameplateText)
	{
		NameplateText->SetText(FText::FromString(FString::Printf(
			TEXT("Coach Jordan · %s Guide (Step %d/5)\n\"%s\""),
			*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType),
			StepIndex + 1,
			*ActiveSubtitle.Left(72))));
	}

	if (bWithVoice && !GIsAutomationTesting && VoiceAudio && GetWorld() && !IsRunningDedicatedServer())
	{
		if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, *VoicePath))
		{
			VoiceAudio->Stop();
			VoiceAudio->SetSound(Wave);
			VoiceAudio->Play();
		}
	}
}

void ACountyBusinessMentorNPC::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (SubtitleTimer > 0.0f)
	{
		SubtitleTimer = FMath::Max(0.0f, SubtitleTimer - DeltaTime);
	}
	if (!bTourActive || !TourStops.IsValidIndex(TourStep))
	{
		return;
	}

	const FVector Goal = TourStops[TourStep];
	const FVector Cur = GetActorLocation();
	FVector Delta = Goal - Cur;
	Delta.Z = 0.0f;
	const float Dist = Delta.Size();

	if (Dist > 38.0f)
	{
		bReachedCurrentStop = false;
		const FVector Dir = Delta / Dist;
		const float Move = FMath::Min(Dist, 235.0f * DeltaTime);
		WalkBobAccum += DeltaTime * 8.0f;
		FVector Next = Cur + Dir * Move;
		Next.Z = Goal.Z + FMath::Abs(FMath::Sin(WalkBobAccum)) * 4.0f;
		SetActorLocation(Next);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaTime, 7.0f));
	}
	else
	{
		bReachedCurrentStop = true;
		StepDwellTimer -= DeltaTime;
		if (StepDwellTimer <= 0.0f)
		{
			AdvanceWalkthroughStep(true);
		}
	}
}

FText ACountyBusinessMentorNPC::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (bTourActive)
	{
		return FText::FromString(FString::Printf(TEXT("E  Next Business Guide Stop (%d/5)"), TourStep + 1));
	}
	return FText::FromString(FString::Printf(TEXT("E  Start %s Guided Walkthrough (Coach Jordan)"),
		*UCountyConstructionSubsystem::GetBusinessDisplayName(BusinessType)));
}

bool ACountyBusinessMentorNPC::Interact_Implementation(AActor* /*Interactor*/)
{
	if (!bTourActive)
	{
		StartGuidedWalkthrough(true);
	}
	else
	{
		AdvanceWalkthroughStep(true);
	}
	return true;
}

// ============================================================
// ACountyDealershipShowroom (10 Display Cars + Interactive Kiosk)
// ============================================================
ACountyDealershipShowroom::ACountyDealershipShowroom()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("ShowroomRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ShowroomKioskInteract"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetRelativeLocation(FVector(0.0f, -950.0f, 85.0f));
	InteractBox->SetBoxExtent(FVector(150.0f, 150.0f, 120.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	KioskText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ShowroomKioskText"));
	KioskText->SetupAttachment(Root);
	KioskText->SetRelativeLocation(FVector(0.0f, -950.0f, 220.0f));
	KioskText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	KioskText->SetWorldSize(26.0f);
	KioskText->SetTextRenderColor(FColor(125, 255, 175));
}

void ACountyDealershipShowroom::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
}

UStaticMeshComponent* ACountyDealershipShowroom::AddPart(
	const FVector& RelLoc, const FRotator& RelRot, const FVector& Scale, const FLinearColor& Color, const bool bBlock, UStaticMesh* OverrideMesh)
{
	UStaticMesh* MeshAsset = OverrideMesh ? OverrideMesh : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (MeshAsset) Comp->SetStaticMesh(MeshAsset);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeRotation(RelRot);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionProfileName(bBlock ? TEXT("BlockAll") : TEXT("NoCollision"));
	if (!OverrideMesh)
	{
		Comp->SetMaterial(0, MakeBizColor(Comp, TEXT("ShowroomMat"), Color));
	}
	else if (UMaterialInstanceDynamic* Dyn = Comp->CreateDynamicMaterialInstance(0))
	{
		Dyn->SetVectorParameterValue(TEXT("BaseColor"), Color);
		Dyn->SetVectorParameterValue(TEXT("PaintColor"), Color);
	}
	Parts.Add(Comp);
	return Comp;
}

void ACountyDealershipShowroom::BuildShowroom(const TArray<FCountyDealershipCarSpec>& Cars)
{
	CachedCars.Reset();
	for (const FCountyDealershipCarSpec& Car : Cars)
	{
		if (!Car.bSpecialOrder)
		{
			CachedCars.Add(Car);
		}
	}
	SpecialOrderCount = Cars.Num() - CachedCars.Num();
	for (UStaticMeshComponent* P : Parts) if (P) P->DestroyComponent();
	Parts.Reset();
	for (USkeletalMeshComponent* P : SkeletalDisplayParts) if (P) P->DestroyComponent();
	SkeletalDisplayParts.Reset();

	UStaticMesh* SportsMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
	UStaticMesh* VanMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ThirdParty/Tevy_HighRoofDeliveryVan/enterprise-county-delivery-van-v1-geometry/StaticMeshes/body.body"));
	// Paved Dealership Display Apron (28m x 22m) + Sales Kiosk Canopy
	AddPart(FVector(0.0f, 0.0f, -6.0f), FRotator::ZeroRotator, FVector(28.0f, 30.0f, 0.12f), FLinearColor(0.14f, 0.15f, 0.17f, 1.0f), false);
	AddPart(FVector(0.0f, -950.0f, 55.0f), FRotator::ZeroRotator, FVector(2.2f, 0.9f, 1.1f), FLinearColor(0.16f, 0.24f, 0.34f, 1.0f), true);
	AddPart(FVector(0.0f, -950.0f, 290.0f), FRotator::ZeroRotator, FVector(6.5f, 2.2f, 0.22f), FLinearColor(0.12f, 0.45f, 0.32f, 1.0f), false);

	constexpr int32 Columns = 4;
	// Four wider bays keep each body and its side placard inside the entrance view.
	constexpr float ColumnSpacing = 400.0f;
	constexpr float RowSpacing = 560.0f;
	int32 SportCount = 0;
	int32 UtilityCount = 0;
	for (const FCountyDealershipCarSpec& Car : CachedCars)
	{
		if (Car.Category.Equals(TEXT("Sport"), ESearchCase::IgnoreCase))
		{
			++SportCount;
		}
		else
		{
			++UtilityCount;
		}
	}
	const int32 SportRowCount = FMath::DivideAndRoundUp(SportCount, Columns);
	const int32 UtilityRowCount = FMath::DivideAndRoundUp(UtilityCount, Columns);
	const int32 RowCount = FMath::Max(1, SportRowCount + UtilityRowCount);
	const float FirstRowY = 0.5f * (RowCount - 1) * RowSpacing;

	const auto AddSectionHeader = [this](const float FirstRowRelativeY, const FString& Text)
	{
		const FVector SignCenter(-1100.0f, FirstRowRelativeY + 300.0f, 390.0f);
		// Put category wayfinding ahead of the first vehicle row and above the tallest
		// retail bodies so the section title stays in view without covering a car.
		AddPart(SignCenter, FRotator::ZeroRotator, FVector(4.2f, 0.18f, 0.8f),
			FLinearColor(0.012f, 0.045f, 0.033f, 1.0f), false);
		AddPart(SignCenter + FVector(-170.0f, 0.0f, -195.0f), FRotator::ZeroRotator, FVector(0.14f, 0.18f, 3.9f),
			FLinearColor(0.12f, 0.14f, 0.13f, 1.0f), false);
		AddPart(SignCenter + FVector(170.0f, 0.0f, -195.0f), FRotator::ZeroRotator, FVector(0.14f, 0.18f, 3.9f),
			FLinearColor(0.12f, 0.14f, 0.13f, 1.0f), false);
		UTextRenderComponent* Header = NewObject<UTextRenderComponent>(this);
		if (!Header)
		{
			return;
		}
		Header->SetupAttachment(Root);
		Header->RegisterComponent();
		Header->SetRelativeLocation(SignCenter + FVector(0.0f, 12.0f, 0.0f));
		// The customer approaches from +Y; face the text toward that entry side.
		Header->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		Header->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
		Header->SetWorldSize(20.0f);
		Header->SetTextRenderColor(FColor(255, 226, 140));
		Header->SetText(FText::FromString(Text));
	};
	if (SportCount > 0)
	{
		AddSectionHeader(FirstRowY, FString::Printf(TEXT("SPORTS  ·  %d MODELS"), SportCount));
	}
	if (UtilityCount > 0)
	{
		const float UtilityFirstRowY = FirstRowY - SportRowCount * RowSpacing;
		AddSectionHeader(UtilityFirstRowY, FString::Printf(TEXT("UTILITY  ·  %d MODELS"), UtilityCount));
	}

	// Keep the lot layout data-driven as the retail catalog grows.
	int32 SportSlot = 0;
	int32 UtilitySlot = 0;
	for (int32 i = 0; i < CachedCars.Num(); ++i)
	{
		const FCountyDealershipCarSpec& Car = CachedCars[i];
		const bool bSport = Car.Category.Equals(TEXT("Sport"), ESearchCase::IgnoreCase);
		const int32 CategorySlot = bSport ? SportSlot++ : UtilitySlot++;
		const int32 Col = CategorySlot % Columns;
		const int32 Row = (bSport ? 0 : SportRowCount) + CategorySlot / Columns;
		const FVector PadLoc(-920.0f + Col * ColumnSpacing, FirstRowY - Row * RowSpacing, 0.0f);

		// Concrete Display Pedestal Pad
		AddPart(PadLoc + FVector(0.0f, 0.0f, 3.0f), FRotator::ZeroRotator, FVector(2.4f, 4.4f, 0.08f), FLinearColor(0.28f, 0.30f, 0.34f, 1.0f), false);

		// Asset-backed models use their full source skeletal mesh so wheels stay
		// aligned with the body. Their separate static body meshes are for the
		// runtime vehicle animation path and intentionally are not used as display shells.
		if (const FCountyDealershipVehicleAssetDefinition* Definition = FindCountyDealershipVehicleAssetDefinition(FName(*Car.ChassisHint)))
		{
			USkeletalMesh* PhysicsMesh = Cast<USkeletalMesh>(Definition->SkeletalMesh.TryLoad());
			if (PhysicsMesh)
			{
				USkeletalMeshComponent* DisplayRig = NewObject<USkeletalMeshComponent>(this);
				DisplayRig->SetupAttachment(Root);
				DisplayRig->RegisterComponent();
				DisplayRig->SetRelativeLocation(PadLoc + FVector(0.0f, 0.0f, 12.0f));
				// Face the vehicle noses toward the +Y customer entrance.
				DisplayRig->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
				DisplayRig->SetSkeletalMesh(PhysicsMesh);
				// Showroom vehicles are parked references, not Chaos pawns. Render the
				// intact source mesh in its reference pose so authored wheel/body alignment
				// remains exact. Runtime pawns keep their configured body and wheel visuals.
				DisplayRig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				DisplayRig->SetSimulatePhysics(false);
				DisplayRig->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				DisplayRig->SetAnimation(nullptr);
				DisplayRig->SetAnimInstanceClass(nullptr);
				DisplayRig->SetVisibility(true, false);
				DisplayRig->SetHiddenInGame(false, false);
				SkeletalDisplayParts.Add(DisplayRig);
			}
		}
		else if ((Car.ChassisHint == TEXT("SportsCar") || Car.ChassisHint == TEXT("Cruiser")) && SportsMesh)
		{
			AddPart(PadLoc + FVector(0.0f, 0.0f, 12.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(1.0f), Car.PaintColor, false, SportsMesh);
			if (Car.ChassisHint == TEXT("Cruiser"))
			{
				AddPart(PadLoc + FVector(0.0f, 0.0f, 145.0f), FRotator::ZeroRotator, FVector(0.9f, 0.25f, 0.14f), FLinearColor(0.10f, 0.45f, 1.0f, 1.0f), false);
			}
		}
		else if (Car.ChassisHint == TEXT("CargoVan") && VanMesh)
		{
			AddPart(PadLoc + FVector(0.0f, 0.0f, 12.0f), FRotator(0.0f, 90.0f, 0.0f), FVector(0.92f), Car.PaintColor, false, VanMesh);
		}
		else
		{
			// Sculpted Showcase Body (Sedan / SUV / Pickup / Offroad Buggy) + 4 tires
			const float CabinLen = (Car.ChassisHint == TEXT("SUV") || Car.ChassisHint == TEXT("CargoVan")) ? 2.65f
				: (Car.ChassisHint == TEXT("Pickup") ? 1.55f : 1.95f);
			const float BodyHeight = (Car.ChassisHint == TEXT("OffroadBuggy")) ? 0.55f : 0.72f;
			AddPart(PadLoc + FVector(0.0f, 0.0f, 58.0f), FRotator::ZeroRotator, FVector(1.85f, 4.10f, BodyHeight), Car.PaintColor, false);
			AddPart(PadLoc + FVector(0.0f, -15.0f, 118.0f), FRotator::ZeroRotator, FVector(1.55f, CabinLen, 0.62f),
				(Car.ChassisHint == TEXT("OffroadBuggy")) ? FLinearColor(0.16f, 0.18f, 0.20f, 1.0f) : FLinearColor(0.18f, 0.26f, 0.34f, 1.0f), false);
			if (Car.ChassisHint == TEXT("Pickup"))
			{
				AddPart(PadLoc + FVector(0.0f, 125.0f, 88.0f), FRotator::ZeroRotator, FVector(1.75f, 1.35f, 0.42f), Car.PaintColor * 0.85f, false);
			}
			for (const float TX : {-88.0f, 88.0f})
			{
				for (const float TY : {-130.0f, 130.0f})
				{
					AddPart(PadLoc + FVector(TX, TY, 32.0f), FRotator::ZeroRotator, FVector(0.28f, 0.66f, 0.66f), FLinearColor(0.08f, 0.08f, 0.09f, 1.0f), false);
				}
			}
		}

		// Per-vehicle spec placards identify the body without floating over the lot.
		if (UTextRenderComponent* Tag = NewObject<UTextRenderComponent>(this))
		{
			Tag->SetupAttachment(Root);
			Tag->RegisterComponent();
			// Keep a low profile nameplate beside the wheel line so it stays legible
			// without cutting across a vehicle's body or roof in the entrance view.
			const FVector TagCenter = PadLoc + FVector(-170.0f, 0.0f, 24.0f);
			AddPart(TagCenter, FRotator::ZeroRotator, FVector(1.1f, 0.16f, 0.3f),
				FLinearColor(0.012f, 0.035f, 0.045f, 1.0f), false);
			AddPart(TagCenter + FVector(-40.0f, 0.0f, -10.0f), FRotator::ZeroRotator, FVector(0.08f, 0.10f, 0.32f),
				FLinearColor(0.16f, 0.18f, 0.2f, 1.0f), false);
			AddPart(TagCenter + FVector(40.0f, 0.0f, -10.0f), FRotator::ZeroRotator, FVector(0.08f, 0.10f, 0.32f),
				FLinearColor(0.16f, 0.18f, 0.2f, 1.0f), false);
			Tag->SetRelativeLocation(TagCenter + FVector(0.0f, 8.0f, 0.0f));
			// Face the vehicle labels toward the +Y showroom entrance so they are readable on approach.
			Tag->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
			Tag->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
			Tag->SetWorldSize(6.5f);
			Tag->SetTextRenderColor(FColor(255, 225, 110));
			Tag->SetText(FText::FromString(FString::Printf(TEXT("%s\n$%lld · %d HP"),
				*Car.DisplayName, Car.PriceCents / 100, Car.Horsepower)));
		}
	}

	if (KioskText)
	{
		if (Tags.Contains(TEXT("HeartlandFirstCarLot")))
		{
			KioskText->SetTextRenderColor(FColor(255, 226, 120));
			KioskText->SetText(FText::FromString(TEXT(
				"HEARTLAND AUTO MALL · FIRST CAR LOT\nCounty Civic Compact ($6,500) · Press [E] to Buy Your First Car")));
		}
		else
		{
			KioskText->SetText(FText::FromString(FString::Printf(
				TEXT("ENTERPRISE AUTO · %d SPORT & UTILITY MODELS\n%d COUNTY FLEET SPECIAL ORDERS · Press [E] or Phone [P] -> Dealership"),
				CachedCars.Num(), SpecialOrderCount)));
		}
	}
}

FText ACountyDealershipShowroom::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (CachedCars.IsValidIndex(SelectedIndex))
	{
		const FCountyDealershipCarSpec& C = CachedCars[SelectedIndex];
		if (Tags.Contains(TEXT("HeartlandFirstCarLot")))
		{
			return FText::FromString(FString::Printf(
				TEXT("E  Buy First Car at Heartland Auto Mall: %s ($%lld)"),
				*C.DisplayName, C.PriceCents / 100));
		}
		return FText::FromString(FString::Printf(
			TEXT("E  Buy %s ($%lld) · Or open Phone [P] -> Dealership"),
			*C.DisplayName, C.PriceCents / 100));
	}
	return FText::FromString(TEXT("E  Buy Showroom Vehicle (Open Phone [P] -> Dealership to browse all models)"));
}

bool ACountyDealershipShowroom::Interact_Implementation(AActor* /*Interactor*/)
{
	if (CachedCars.Num() == 0) return false;
	const FString CarId = CachedCars[SelectedIndex % CachedCars.Num()].CarId;
	bool bOk = false;
	if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		bOk = Sys->PurchaseDealershipVehicle(CarId);
	}
	SelectedIndex = (SelectedIndex + 1) % CachedCars.Num();
	if (KioskText && CachedCars.IsValidIndex(SelectedIndex))
	{
		const FCountyDealershipCarSpec& Next = CachedCars[SelectedIndex];
		const TCHAR* LotTitle = Tags.Contains(TEXT("HeartlandFirstCarLot"))
			? TEXT("HEARTLAND AUTO MALL · FIRST CAR LOT")
			: TEXT("ENTERPRISE AUTO DEALERSHIP");
		const FString StatusPrefix = bOk ? TEXT("SOLD! Delivered to handover pad. ") : TEXT("");
		KioskText->SetText(FText::FromString(FString::Printf(
			TEXT("%s%s · NEXT:\n%s ($%lld · %d HP)\nPress [E] to Purchase or Phone [P] -> Dealership"),
			*StatusPrefix, LotTitle, *Next.DisplayName, Next.PriceCents / 100, Next.Horsepower)));
	}
	return bOk;
}

// ============================================================
// ACountyCustomerNPC
// ============================================================
ACountyCustomerNPC::ACountyCustomerNPC()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("CustRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CustInteract"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(55.0f, 55.0f, 100.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractBox->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);

	StatusLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CustLabel"));
	StatusLabel->SetupAttachment(Root);
	StatusLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 200.0f));
	StatusLabel->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	StatusLabel->SetWorldSize(18.0f);
	StatusLabel->SetTextRenderColor(FColor(180, 235, 255));

	BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
	ConfigureBusinessBody(BodyMesh, Root, BodyIdle, BodyWalk);
	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("CustomerHealth"));
	CombatLifeComponent = CreateDefaultSubobject<UCountyCombatLifeComponent>(TEXT("CombatLife"));
}

void ACountyCustomerNPC::BeginPlay()
{
	Super::BeginPlay();
	PreviousAnimatedLocation = GetActorLocation();
	UpdateBusinessBody(BodyMesh, BodyIdle);
	if (HealthComponent)
	{
		HealthComponent->OnDamageReceived.AddUniqueDynamic(this, &ACountyCustomerNPC::HandleShotDamage);
		HealthComponent->OnDeath.AddUniqueDynamic(this, &ACountyCustomerNPC::HandleDeath);
	}
}

void ACountyCustomerNPC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyCustomerNPC, CustomerName);
	DOREPLIFETIME(ACountyCustomerNPC, BudgetCents);
	DOREPLIFETIME(ACountyCustomerNPC, bAtQueue);
	DOREPLIFETIME(ACountyCustomerNPC, bLeaving);
}

void ACountyCustomerNPC::OnRep_Presentation()
{
	if (!bDeceased && StatusLabel)
	{
		const FString Status = bLeaving ? TEXT("Leaving") : (bAtQueue ? TEXT("Waiting for service [E]") : TEXT("Visiting"));
		StatusLabel->SetText(FText::FromString(CustomerName + TEXT("\n") + Status));
	}
}

void ACountyCustomerNPC::UpdateLocomotion()
{
	const FVector Location = GetActorLocation();
	UpdateBusinessBody(BodyMesh, FVector::DistSquared2D(Location, PreviousAnimatedLocation) > 0.25 ? BodyWalk : BodyIdle);
	PreviousAnimatedLocation = Location;
}

void ACountyCustomerNPC::HandleShotDamage(const FCountyDamageEvent& DamageEvent)
{
	if (HasAuthority() && !HealthComponent->IsDead() && DamageEvent.Category == ECountyDamageCategory::Projectile)
	{
		MarkFrustrated(TEXT("Shots fired! Run!"));
	}
}

void ACountyCustomerNPC::HandleDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	bDeceased = true;
	bLeaving = true;
	SetActorTickEnabled(false);
	InteractBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StatusLabel->SetVisibility(false);
	if (HasAuthority())
	{
		SetLifeSpan(45.0f);
	}
}

void ACountyCustomerNPC::ConfigureCustomer(const FString& InCustomerName, const FString& InPlotId,
	const FVector& InEntryPoint, const FVector& InQueuePoint, const int32 InBudgetCents)
{
	CustomerName = InCustomerName;
	TargetPlotId = InPlotId;
	EntryPoint = InEntryPoint;
	QueuePoint = InQueuePoint;
	BudgetCents = InBudgetCents;
	if (StatusLabel)
	{
		StatusLabel->SetText(FText::FromString(FString::Printf(
			TEXT("%s\nVisiting ($%d budget)"), *CustomerName, BudgetCents / 100)));
	}
}

void ACountyCustomerNPC::MarkServed(const FString& FeedbackLine)
{
	bServed = true;
	bLeaving = true;
	LeaveDestroyTimer = 3.5f;
	if (StatusLabel)
	{
		StatusLabel->SetTextRenderColor(FColor(115, 255, 145));
		StatusLabel->SetText(FText::FromString(FString::Printf(TEXT("%s\n\"%s\""), *CustomerName, *FeedbackLine)));
	}
}

void ACountyCustomerNPC::MarkFrustrated(const FString& ReasonLine)
{
	bServed = false;
	bLeaving = true;
	LeaveDestroyTimer = 3.5f;
	if (StatusLabel)
	{
		StatusLabel->SetTextRenderColor(FColor(255, 100, 90));
		StatusLabel->SetText(FText::FromString(FString::Printf(TEXT("%s\n\"%s\""), *CustomerName, *ReasonLine)));
	}
}

void ACountyCustomerNPC::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDeceased)
	{
		return;
	}
	UpdateLocomotion();
	if (!HasAuthority())
	{
		return;
	}
	if (bLeaving)
	{
		LeaveDestroyTimer -= DeltaTime;
		const FVector Cur = GetActorLocation();
		FVector ToExit = EntryPoint - Cur;
		ToExit.Z = 0.0f;
		const float Dist = ToExit.Size();
		if (Dist > 25.0f)
		{
			const FVector Dir = ToExit / Dist;
			SetActorLocation(Cur + Dir * FMath::Min(Dist, 145.0f * DeltaTime));
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaTime, 6.0f));
		}
		if (LeaveDestroyTimer <= 0.0f)
		{
			Destroy();
		}
		return;
	}

	if (!bAtQueue)
	{
		const FVector Cur = GetActorLocation();
		FVector ToQueue = QueuePoint - Cur;
		ToQueue.Z = 0.0f;
		const float Dist = ToQueue.Size();
		if (Dist <= 30.0f)
		{
			bAtQueue = true;
			if (StatusLabel)
			{
				StatusLabel->SetTextRenderColor(FColor(255, 225, 110));
				StatusLabel->SetText(FText::FromString(FString::Printf(TEXT("%s\nWaiting for service [E]"), *CustomerName)));
			}
		}
		else
		{
			const FVector Dir = ToQueue / Dist;
			FVector NextLoc = Cur + Dir * FMath::Min(Dist, 130.0f * DeltaTime);
			NextLoc.Z = Cur.Z;
			SetActorLocation(NextLoc);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaTime, 6.0f));
		}
		return;
	}

	PatienceRemaining -= DeltaTime;
	if (PatienceRemaining <= 0.0f)
	{
		if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
		{
			Sys->NotifyCustomerAbandoned(TargetPlotId);
		}
		MarkFrustrated(TEXT("Wait is too long — leaving!"));
	}
}

FText ACountyCustomerNPC::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (bDeceased)
	{
		return FText::GetEmpty();
	}
	if (bLeaving)
	{
		return FText::FromString(FString::Printf(TEXT("%s (Leaving)"), *CustomerName));
	}
	return FText::FromString(FString::Printf(TEXT("E  Serve Customer %s ($%d budget)"), *CustomerName, BudgetCents / 100));
}

bool ACountyCustomerNPC::Interact_Implementation(AActor* /*Interactor*/)
{
	if (!HasAuthority() || bLeaving || HealthComponent->IsDead()) return false;
	if (UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr)
	{
		if (Sys->AdvanceBusinessLoopStep(TargetPlotId, true))
		{
			MarkServed(TEXT("Great service! Thank you!"));
			return true;
		}
		MarkFrustrated(TEXT("Out of stock or closed!"));
	}
	return false;
}

// ============================================================
// ACountyGasStationPump
// ============================================================
ACountyGasStationPump::ACountyGasStationPump()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("GasStationRoot"));
	SetRootComponent(Root);

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("GasInteractBox"));
	InteractBox->SetupAttachment(Root);
	InteractBox->SetBoxExtent(FVector(240.0f, 160.0f, 120.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionObjectType(ECC_WorldDynamic);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	StationSignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StationSignText"));
	StationSignText->SetupAttachment(Root);
	StationSignText->SetRelativeLocation(FVector(0.0f, 0.0f, 385.0f));
	StationSignText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	StationSignText->SetWorldSize(42.0f);
	StationSignText->SetTextRenderColor(FColor(255, 210, 75));
	StationSignText->SetText(FText::FromString(TEXT("COUNTY FUEL · $1.60 / L")));

	PumpStatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PumpStatusText"));
	PumpStatusText->SetupAttachment(Root);
	PumpStatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 225.0f));
	PumpStatusText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
	PumpStatusText->SetWorldSize(20.0f);
	PumpStatusText->SetTextRenderColor(FColor(145, 245, 200));
	PumpStatusText->SetText(FText::FromString(TEXT("Pull in & stop OR [E] to Fill Tank")));
}

void ACountyGasStationPump::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	BuildStationVisuals();
}

void ACountyGasStationPump::ConfigureStation(const FString& InPlotId)
{
	LinkedPlotId = InPlotId;
	BuildStationVisuals();
}

UStaticMeshComponent* ACountyGasStationPump::AddStationPart(
	const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, const bool bBlock)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this);
	Comp->SetupAttachment(Root);
	Comp->RegisterComponent();
	if (Cube) Comp->SetStaticMesh(Cube);
	Comp->SetRelativeLocation(RelLoc);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(bBlock ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->SetMaterial(0, MakeBizColor(Comp, TEXT("GasStationMat"), Color));
	Parts.Add(Comp);
	return Comp;
}

void ACountyGasStationPump::BuildStationVisuals()
{
	if (Parts.Num() > 0) return;

	// Concrete fuel island
	AddStationPart(FVector(0.0f, 0.0f, 8.0f), FVector(5.2f, 1.3f, 0.16f), FLinearColor(0.32f, 0.34f, 0.36f, 1.0f), true);
	// Canopy columns & roof
	AddStationPart(FVector(-210.0f, 0.0f, 190.0f), FVector(0.28f, 0.28f, 3.60f), FLinearColor(0.86f, 0.88f, 0.90f, 1.0f), true);
	AddStationPart(FVector( 210.0f, 0.0f, 190.0f), FVector(0.28f, 0.28f, 3.60f), FLinearColor(0.86f, 0.88f, 0.90f, 1.0f), true);
	AddStationPart(FVector(0.0f, 0.0f, 360.0f), FVector(7.2f, 4.8f, 0.40f), FLinearColor(0.76f, 0.12f, 0.12f, 1.0f), false);
	AddStationPart(FVector(0.0f, 0.0f, 342.0f), FVector(7.3f, 4.9f, 0.12f), FLinearColor(0.95f, 0.95f, 0.96f, 1.0f), false);

	// Dual fuel dispensers
	for (const float XOff : {-95.0f, 95.0f})
	{
		AddStationPart(FVector(XOff, 0.0f, 88.0f), FVector(0.82f, 0.56f, 1.50f), FLinearColor(0.82f, 0.16f, 0.14f, 1.0f), true);
		AddStationPart(FVector(XOff, 0.0f, 128.0f), FVector(0.68f, 0.62f, 0.42f), FLinearColor(0.14f, 0.18f, 0.22f, 1.0f), false);
		AddStationPart(FVector(XOff, 32.0f, 130.0f), FVector(0.45f, 0.05f, 0.22f), FLinearColor(0.22f, 0.92f, 0.48f, 1.0f), false);
	}

	// Station Attendant NPC figure standing on the island (Dale Kowalski)
	const FVector AttPos(0.0f, -45.0f, 16.0f);
	AddStationPart(AttPos + FVector(-11.0f, 0.0f, 44.0f), FVector(0.17f, 0.17f, 0.86f), FLinearColor(0.12f, 0.16f, 0.24f, 1.0f), false);
	AddStationPart(AttPos + FVector( 11.0f, 0.0f, 44.0f), FVector(0.17f, 0.17f, 0.86f), FLinearColor(0.12f, 0.16f, 0.24f, 1.0f), false);
	AddStationPart(AttPos + FVector(  0.0f, 0.0f, 114.0f), FVector(0.28f, 0.45f, 0.62f), FLinearColor(0.85f, 0.26f, 0.12f, 1.0f), false);
	AddStationPart(AttPos + FVector(  0.0f, 0.0f, 158.0f), FVector(0.24f, 0.24f, 0.26f), FLinearColor(0.84f, 0.68f, 0.56f, 1.0f), false);
}

AActor* ACountyGasStationPump::FindNearestVehicle(const float MaxRadiusCm) const
{
	UWorld* World = GetWorld();
	if (!World) return nullptr;
	AActor* Best = nullptr;
	float BestDistSq = FMath::Square(MaxRadiusCm);
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		if (!It->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass())) continue;
		const float DistSq = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = *It;
		}
	}
	return Best;
}

bool ACountyGasStationPump::RefuelVehicleImmediate(AActor* VehicleActor, const float RequestedLiters)
{
	if (!IsValid(VehicleActor) || !VehicleActor->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass()))
	{
		return false;
	}
	const float Current = CountyGameplayContracts::Vehicle::GetFuelLiters(VehicleActor);
	const float Cap = CountyGameplayContracts::Vehicle::GetFuelCapacityLiters(VehicleActor);
	const float Needed = FMath::Clamp(Cap - Current, 0.0f, RequestedLiters);
	if (Needed <= 0.1f)
	{
		if (PumpStatusText)
		{
			PumpStatusText->SetText(FText::FromString(TEXT("Tank is already FULL (100%)")));
		}
		return false;
	}

	const int64 CostCents = FMath::Max<int64>(160, FMath::RoundToInt64(Needed * 160.0f));
	UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	const FCountyPlotState* Plot = Sys ? Sys->FindPlotById(LinkedPlotId) : nullptr;
	const bool bPlayerOwnedStation = (Plot && Plot->bOwned && Plot->Business.BusinessType == ECountyBusinessType::GasStation);

	float Added = 0.0f;
	if (bPlayerOwnedStation && Sys)
	{
		const int32 WholeLiters = FMath::Max(1, FMath::CeilToInt(Needed));
		if (Sys->DispenseFuelToVehicle(LinkedPlotId, WholeLiters, false))
		{
			Added = Needed;
		}
		else
		{
			if (PumpStatusText)
			{
				PumpStatusText->SetText(FText::FromString(TEXT("STATION OUT OF FUEL — ORDER TANKER!")));
			}
			return false;
		}
	}
	else
	{
		if (Sys)
		{
			Sys->DebitPlayer(CostCents, FString::Printf(TEXT("Fuel Fill (%.1f L @ $1.60/L)"), Needed));
		}
		Added = CountyGameplayContracts::Vehicle::RefuelLiters(VehicleActor, Needed);
	}

	if (Added > 0.0f && PumpStatusText)
	{
		const float NewPct = CountyGameplayContracts::Vehicle::GetFuelFraction(VehicleActor) * 100.0f;
		PumpStatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Filled +%.1f L ($%.2f) · Tank %.0f%%"), Added, CostCents / 100.0, NewPct)));
	}
	return Added > 0.0f;
}

void ACountyGasStationPump::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
	PumpCheckAccumulator += DeltaTime;
	if (PumpCheckAccumulator < 0.25f) return;
	const float StepDt = PumpCheckAccumulator;
	PumpCheckAccumulator = 0.0f;

	AActor* NearestVeh = FindNearestVehicle(620.0f);
	if (!IsValid(NearestVeh)) return;

	const float SpeedCmS = FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(NearestVeh));
	const float FuelFrac = CountyGameplayContracts::Vehicle::GetFuelFraction(NearestVeh);
	if (SpeedCmS <= 85.0f && FuelFrac < 0.985f)
	{
		UCountyConstructionSubsystem* Sys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
		const FCountyPlotState* Plot = Sys ? Sys->FindPlotById(LinkedPlotId) : nullptr;
		const bool bPlayerOwnedStation = (Plot && Plot->bOwned && Plot->Business.BusinessType == ECountyBusinessType::GasStation);
		if (bPlayerOwnedStation && Plot->Business.FuelTankStockMl < 1000)
		{
			if (PumpStatusText)
			{
				PumpStatusText->SetText(FText::FromString(TEXT("STATION OUT OF FUEL — ORDER TANKER!")));
			}
			return;
		}

		const float DispenseLiters = 8.0f * StepDt;
		const float Added = CountyGameplayContracts::Vehicle::RefuelLiters(NearestVeh, DispenseLiters);
		if (Added > 0.0f)
		{
			ActiveBillRemainderLiters += Added;
			if (ActiveBillRemainderLiters >= 1.0f)
			{
				const int32 WholeLiters = FMath::FloorToInt(ActiveBillRemainderLiters);
				ActiveBillRemainderLiters -= static_cast<float>(WholeLiters);
				if (Sys)
				{
					if (bPlayerOwnedStation)
					{
						Sys->DispenseFuelToVehicle(LinkedPlotId, WholeLiters, false);
					}
					else
					{
						Sys->DebitPlayer(WholeLiters * 160LL, TEXT("Mile Marker Gas Pump"));
					}
				}
			}
			if (PumpStatusText)
			{
				const float Pct = CountyGameplayContracts::Vehicle::GetFuelFraction(NearestVeh) * 100.0f;
				PumpStatusText->SetText(FText::FromString(FString::Printf(
					TEXT("Attendant Pumping Fuel... %.0f%%"), Pct)));
			}
		}
	}
}

FText ACountyGasStationPump::GetInteractionPrompt_Implementation(AActor* /*Interactor*/) const
{
	if (AActor* Nearest = FindNearestVehicle(950.0f))
	{
		const float Pct = CountyGameplayContracts::Vehicle::GetFuelFraction(Nearest) * 100.0f;
		return FText::FromString(FString::Printf(TEXT("E  Fill Vehicle Tank (Currently %.0f%%) · $1.60/L"), Pct));
	}
	return FText::FromString(TEXT("County Fuel Pump (Park vehicle in bay to fill tank)"));
}

bool ACountyGasStationPump::Interact_Implementation(AActor* /*Interactor*/)
{
	AActor* Nearest = FindNearestVehicle(950.0f);
	return RefuelVehicleImmediate(Nearest, 200.0f);
}
