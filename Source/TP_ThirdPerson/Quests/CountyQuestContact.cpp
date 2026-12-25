#include "Quests/CountyQuestContact.h"

#include "Animation/AnimSequence.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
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
	static ConstructorHelpers::FObjectFinder<UPhysicsAsset> QuestPhysics(
		TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin"));
	if (QuestPhysics.Succeeded())
	{
		GetMesh()->SetPhysicsAsset(QuestPhysics.Object);
	}
	AppearanceComponent = CreateDefaultSubobject<UCountyCharacterAppearanceComponent>(TEXT("ContactAppearance"));
	HealthComponent = CreateDefaultSubobject<UCountyHealthComponent>(TEXT("ContactHealth"));
	CombatLifeComponent = CreateDefaultSubobject<UCountyCombatLifeComponent>(TEXT("CombatLife"));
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
	// Named campaign contacts remain available until their quests can reroute to a successor.
	HealthComponent->SetInvulnerable(!IsActorTickEnabled());
	HealthComponent->OnDeath.AddUniqueDynamic(this, &ACountyQuestContact::HandleDeath);
	if (IdleAnimation)
	{
		GetMesh()->PlayAnimation(IdleAnimation, true);
	}
}

void ACountyQuestContact::SetWalkRoute(const FVector& Offset)
{
	if (HealthComponent->IsDead())
	{
		return;
	}
	WalkStart = GetActorLocation();
	WalkEnd = WalkStart + Offset;
	WalkAfter = GetWorld()->GetTimeSeconds() + 2.0;
	HealthComponent->SetInvulnerable(false);
	SetActorTickEnabled(true);
}

void ACountyQuestContact::HandleDeath(const FCountyDamageEvent& FatalDamageEvent)
{
	SetActorTickEnabled(false);
	Nameplate->SetVisibility(false);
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
	if (!ContactId.IsNone())
	{
		CombatLifeComponent->SetPersistentNpcId(FName(*FString::Printf(TEXT("contact.%s"), *ContactId.ToString())));
	}
	if (AppearanceComponent)
	{
		struct FContactSkin { const TCHAR* Id; int32 Body; int32 Face; int32 Hair; int32 Shirt; int32 Pants; int32 Shoes; int32 Hat; };
		static const FContactSkin Skins[] = {
			{TEXT("mayor"),      0, 0, 5, 1, 3, 0, 0},
			{TEXT("clerk"),      0, 1, 2, 4, 3, 0, 0},
			{TEXT("mara"),       0, 3, 6, 3, 0, 1, 0},
			{TEXT("ellis"),      1, 0, 7, 2, 2, 1, 1},
			{TEXT("jo"),         0, 4, 3, 4, 2, 1, 0},
			{TEXT("dana"),       0, 5, 1, 0, 0, 0, 0},
			{TEXT("tess"),       0, 6, 4, 2, 1, 0, 2},
			{TEXT("len"),        1, 7, 9, 3, 0, 0, 3},
			{TEXT("imani"),      0, 8, 0, 1, 3, 0, 0},
			{TEXT("ruth"),       0, 9, 2, 0, 1, 0, 4},
			{TEXT("ada"),        0, 2, 5, 4, 3, 0, 0},
			{TEXT("pat"),        1, 2, 8, 1, 2, 1, 0},
			{TEXT("vale"),       1, 5, 10, 2, 0, 1, 3},
			{TEXT("reed"),       1, 3, 6, 3, 2, 1, 0},
			{TEXT("warden"),     1, 6, 7, 1, 2, 1, 5},
			{TEXT("commuter"),   1, 1, 9, 4, 0, 0, 0},
			{TEXT("shopkeeper"), 0, 7, 3, 1, 0, 0, 0},
			{TEXT("courier"),    1, 9, 8, 0, 1, 1, 2},
			{TEXT("visitor"),    0, 4, 1, 3, 0, 0, 4},
		};
		bool bApplied = false;
		for (const FContactSkin& Skin : Skins)
		{
			if (ContactId == Skin.Id)
			{
				AppearanceComponent->ApplyCustomizationIndices(Skin.Body, Skin.Face, Skin.Hair, Skin.Shirt, Skin.Pants, Skin.Shoes, Skin.Hat, false,
					static_cast<int32>(ECountyCharacterOutfitPreset::Custom));
				bApplied = true;
				break;
			}
		}
		if (!bApplied)
		{
			const uint32 Hash = GetTypeHash(ContactId);
			AppearanceComponent->ApplyCustomizationIndices(
				Hash % 2, (Hash / 2) % 10, (Hash / 5) % 11, (Hash / 7) % 5, (Hash / 11) % 5, (Hash / 13) % 5, (Hash / 17) % 6, false,
				static_cast<int32>(ECountyCharacterOutfitPreset::Custom));
		}
		// Apply distinct fabric tint colors so every contact (including Mayor Ward) is instantly recognizable.
		if (USkeletalMeshComponent* BodyMesh = AppearanceComponent->GetPresentationMesh())
		{
			const bool bMayor = (ContactId == TEXT("mayor"));
			const uint32 Hash = GetTypeHash(ContactId);
			const FLinearColor ShirtColor = bMayor
				? FLinearColor(0.36f, 0.08f, 0.16f)
				: FLinearColor::MakeFromHSV8(static_cast<uint8>((Hash * 53u) % 256u), 155, 165);
			const FLinearColor PantsColor = bMayor
				? FLinearColor(0.08f, 0.09f, 0.14f)
				: FLinearColor(0.10f + 0.06f * (Hash % 4u), 0.11f + 0.05f * ((Hash / 3u) % 3u), 0.15f + 0.05f * ((Hash / 7u) % 3u));
			TArray<USceneComponent*> Attached;
			BodyMesh->GetChildrenComponents(false, Attached);
			for (USceneComponent* Child : Attached)
			{
				if (USkeletalMeshComponent* Cloth = Cast<USkeletalMeshComponent>(Child))
				{
					const FString ClothName = Cloth->GetName();
					if (ClothName.Contains(TEXT("Shirt")) || ClothName.Contains(TEXT("Top")) || ClothName.Contains(TEXT("Clothing_0")))
					{
						if (UMaterialInstanceDynamic* Mat = Cloth->CreateAndSetMaterialInstanceDynamic(0))
						{
							Mat->SetVectorParameterValue(TEXT("BaseColorFactor"), ShirtColor);
						}
					}
					else if (ClothName.Contains(TEXT("Pants")) || ClothName.Contains(TEXT("Clothing_1")))
					{
						if (UMaterialInstanceDynamic* Mat = Cloth->CreateAndSetMaterialInstanceDynamic(0))
						{
							Mat->SetVectorParameterValue(TEXT("BaseColorFactor"), PantsColor);
						}
					}
				}
			}
		}
	}
}

FText ACountyQuestContact::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	if (HealthComponent->IsDead())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("[E] Talk to %s"), *DisplayName));
}

bool ACountyQuestContact::Interact_Implementation(AActor* Interactor)
{
	if (!HasAuthority() || HealthComponent->IsDead())
	{
		return false;
	}
	UCountyQuestSubsystem* Quests = GetWorld()->GetSubsystem<UCountyQuestSubsystem>();
	return Quests && Quests->Talk(*this, Interactor);
}
