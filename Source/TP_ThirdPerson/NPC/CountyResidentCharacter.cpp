// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPC/CountyResidentCharacter.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/CountyPopulationSubsystem.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "UObject/ConstructorHelpers.h"

ACountyResidentCharacter::ACountyResidentCharacter()
{
	Tags.Remove(TEXT("Player"));
	Tags.AddUnique(TEXT("CountyResident"));
	bReplicates = true;
	bAlwaysRelevant = false;
	SetReplicateMovement(true);
	SetNetCullDistanceSquared(FMath::Square(16000.f));
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	GetCharacterMovement()->MaxWalkSpeed = 148.f;
	GetCharacterMovement()->bUseRVOAvoidance = true;
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> ResidentMeshAsset(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FObjectFinder<UPhysicsAsset> Physics(
		TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Locomotion(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	if (ResidentMeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(ResidentMeshAsset.Object);
	}
	if (Physics.Succeeded())
	{
		GetMesh()->SetPhysicsAsset(Physics.Object);
	}
	if (Locomotion.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(Locomotion.Class);
	}
}

void ACountyResidentCharacter::ConfigureResident(FName InResidentId, const FString& InDisplayName, int32 InAppearanceIndex, int32 InHealth)
{
	check(HasAuthority());
	ResidentId = InResidentId;
	ResidentDisplayName = InDisplayName;
	AppearanceIndex = InAppearanceIndex;
	InitialHealth = FMath::Clamp(InHealth, 1, 100);
	if (UCountyCombatLifeComponent* Life = FindComponentByClass<UCountyCombatLifeComponent>())
	{
		Life->SetPersistentNpcId(ResidentId);
	}
}

void ACountyResidentCharacter::BeginPlay()
{
	Super::BeginPlay();
	OnRep_AppearanceIndex();
	if (HasAuthority())
	{
		if (UCountyHealthComponent* Health = GetHealthComponent())
		{
			Health->RestoreSavedHealth(InitialHealth);
			Health->OnHealthChanged.AddUniqueDynamic(this, &ACountyResidentCharacter::OnResidentHealthChanged);
		}
	}
}

void ACountyResidentCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACountyResidentCharacter, ResidentId);
	DOREPLIFETIME(ACountyResidentCharacter, ResidentDisplayName);
	DOREPLIFETIME(ACountyResidentCharacter, AppearanceIndex);
}

void ACountyResidentCharacter::OnRep_AppearanceIndex()
{
	if (AppearanceIndex < 0 || !HasActorBegunPlay())
	{
		return;
	}
	if (UCountyCharacterAppearanceComponent* Appearance = GetAppearanceComponent())
	{
		const uint32 Variant = static_cast<uint32>(AppearanceIndex);
		Appearance->ApplyCustomizationIndices(
			Variant % UCountyCharacterAppearanceComponent::BodyPresetCount,
			(Variant / 2) % UCountyCharacterAppearanceComponent::FacePresetCount,
			(Variant / 7) % UCountyCharacterAppearanceComponent::HairStyleCount,
			(Variant / 5) % UCountyCharacterAppearanceComponent::ShirtStyleCount,
			(Variant / 11) % UCountyCharacterAppearanceComponent::PantsStyleCount,
			(Variant / 13) % UCountyCharacterAppearanceComponent::ShoesStyleCount,
			0, false);
	}
}

void ACountyResidentCharacter::OnResidentHealthChanged(const FCountyHealthChange& Change)
{
	if (HasAuthority())
	{
		if (UCountyPopulationSubsystem* Subsystem = GetWorld()->GetSubsystem<UCountyPopulationSubsystem>())
		{
			Subsystem->SetResidentHealth(ResidentId, Change.CurrentHealth);
		}
	}
}
