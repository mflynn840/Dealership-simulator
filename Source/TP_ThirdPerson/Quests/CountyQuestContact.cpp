#include "Quests/CountyQuestContact.h"

#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Quests/CountyQuestSubsystem.h"
#include "UObject/ConstructorHelpers.h"

ACountyQuestContact::ACountyQuestContact()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> QuestMesh(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (QuestMesh.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(QuestMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	IdleAnimation = Idle.Object;
	WalkAnimation = Walk.Object;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bRunPhysicsWithNoController = true;
	GetCharacterMovement()->MaxWalkSpeed = 115.0f;
	GetMesh()->SetRelativeLocation(FVector(0, 0, -88));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	Nameplate = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ContactName"));
	Nameplate->SetupAttachment(GetRootComponent());
	Nameplate->SetRelativeLocation(FVector(0, 0, 115));
	Nameplate->SetHorizontalAlignment(EHTA_Center);
	Nameplate->SetWorldSize(21);
}

void ACountyQuestContact::BeginPlay()
{
	Super::BeginPlay();
	if (IdleAnimation)
	{
		GetMesh()->PlayAnimation(IdleAnimation, true);
	}
}

void ACountyQuestContact::SetWalkRoute(const FVector& Offset)
{
	WalkStart = GetActorLocation();
	WalkEnd = WalkStart + Offset;
	WalkAfter = GetWorld()->GetTimeSeconds() + 2.0;
	SetActorTickEnabled(true);
}

void ACountyQuestContact::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetWorld()->GetTimeSeconds() < WalkAfter)
	{
		return;
	}
	const FVector ToTarget = (bReturning ? WalkStart : WalkEnd) - GetActorLocation();
	if (ToTarget.SizeSquared2D() < FMath::Square(28.0f))
	{
		bReturning = !bReturning;
		bWalking = false;
		GetCharacterMovement()->StopMovementImmediately();
		if (IdleAnimation)
		{
			GetMesh()->PlayAnimation(IdleAnimation, true);
		}
		WalkAfter = GetWorld()->GetTimeSeconds() + 4.0;
		return;
	}

	const FVector Direction = ToTarget.GetSafeNormal2D();
	SetActorRotation(Direction.Rotation());
	AddMovementInput(Direction, 1.0f, true);
	if (!bWalking)
	{
		bWalking = true;
		if (WalkAnimation)
		{
			GetMesh()->PlayAnimation(WalkAnimation, true);
		}
	}
}

void ACountyQuestContact::Configure(FName InContactId, const FString& Name)
{
	ContactId = InContactId;
	DisplayName = Name;
	Nameplate->SetText(FText::FromString(Name));
}

FText ACountyQuestContact::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	return FText::FromString(FString::Printf(TEXT("[E] Talk to %s"), *DisplayName));
}

bool ACountyQuestContact::Interact_Implementation(AActor* Interactor)
{
	UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
	return Quests && Quests->Talk(*this, Interactor);
}
