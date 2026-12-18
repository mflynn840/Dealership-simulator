// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tutorial/CountyArrivalAttendant.h"

#include "Animation/AnimSequence.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ACountyArrivalAttendant::ACountyArrivalAttendant()
{
	Tags.Remove(TEXT("Player"));
	SetReplicates(false);
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAsset(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PaperShape(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Body.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(Body.Object);
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	}
	Idle = IdleAsset.Object;
	Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ArrivalSign"));
	Sign->SetupAttachment(GetRootComponent());
	Sign->SetRelativeLocation(FVector(0.f, 0.f, 126.f));
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetWorldSize(15.f);
	Sign->SetText(NSLOCTEXT("CountyArrival", "Attendant", "ARRIVAL SERVICES"));

	Document = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CountyArrivalDocument"));
	Document->SetupAttachment(GetMesh(), TEXT("hand_r"));
	Document->SetStaticMesh(PaperShape.Object);
	Document->SetRelativeLocation(FVector(5.f, 0.f, -1.5f));
	Document->SetRelativeScale3D(FVector(0.18f, 0.09f, 0.002f));
	Document->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Document->SetCastShadow(false);
}

void ACountyArrivalAttendant::BeginPlay()
{
	Super::BeginPlay();
	if (Idle)
	{
		GetMesh()->PlayAnimation(Idle, true);
	}
	if (GetHealthComponent())
	{
		GetHealthComponent()->SetInvulnerable(true);
	}
	if (UCountyCharacterAppearanceComponent* Appearance = GetAppearanceComponent())
	{
		Appearance->ApplyCustomizationIndices(0, 2, 1, 1, 1, 0, 0, false);
		if (USkeletalMeshComponent* VisibleBody = Appearance->GetPresentationMesh())
		{
			Document->AttachToComponent(VisibleBody, FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_r"));
		}
	}
}

void ACountyArrivalAttendant::AssignVisitor(APawn* Visitor)
{
	ExpectedVisitor = Visitor;
}

FText ACountyArrivalAttendant::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return Interactor == ExpectedVisitor.Get() && !bDocumentIssued
		? NSLOCTEXT("CountyArrival", "CollectPrompt", "E  Collect your county ID")
		: FText::GetEmpty();
}

bool ACountyArrivalAttendant::Interact_Implementation(AActor* Interactor)
{
	ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(Interactor);
	if (!HasAuthority() || !Visitor || Visitor != ExpectedVisitor.Get() || bDocumentIssued ||
		!Visitor->GetHealthComponent() || Visitor->GetHealthComponent()->IsDead() ||
		FVector::DistSquared(GetActorLocation(), Visitor->GetActorLocation()) > FMath::Square(300.f))
	{
		return false;
	}

	bDocumentIssued = true;
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->SetArrivalDocumentState(true, true);
	}
	USkeletalMeshComponent* HandMesh = Visitor->GetMesh();
	if (const UCountyCharacterAppearanceComponent* Appearance = Visitor->GetAppearanceComponent())
	{
		if (USkeletalMeshComponent* VisibleBody = Appearance->GetPresentationMesh())
		{
			HandMesh = VisibleBody;
		}
	}
	Document->AttachToComponent(HandMesh, FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_r"));
	GetWorldTimerManager().SetTimer(PutAwayTimer,
		FTimerDelegate::CreateWeakLambda(this, [this] { Document->SetVisibility(false); }), 1.15f, false);
	UE_LOG(LogTemp, Display, TEXT("County arrival: visitor collected the ID before vehicle entry."));
	return true;
}
