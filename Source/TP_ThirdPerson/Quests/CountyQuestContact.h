#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "GameFramework/Character.h"
#include "CountyQuestContact.generated.h"

class UAnimSequence;
class UCountyCharacterAppearanceComponent;
class UCountyHealthComponent;
class UCountyCombatLifeComponent;
class UTextRenderComponent;
struct FCountyDamageEvent;

UCLASS()
class ACountyQuestContact : public ACharacter, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyQuestContact();
	void Configure(FName InContactId, const FString& Name);
	FName GetContactId() const { return ContactId; }
	void SetWalkRoute(const FVector& Offset);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Appearance")
	TObjectPtr<UCountyCharacterAppearanceComponent> AppearanceComponent;

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, Category="Health")
	TObjectPtr<UCountyCombatLifeComponent> CombatLifeComponent;

	UFUNCTION()
	void HandleDeath(const FCountyDamageEvent& FatalDamageEvent);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Nameplate;
	UPROPERTY()
	TObjectPtr<UAnimSequence> IdleAnimation;
	UPROPERTY()
	TObjectPtr<UAnimSequence> WalkAnimation;

	FVector WalkStart = FVector::ZeroVector;
	FVector WalkEnd = FVector::ZeroVector;
	double WalkAfter = 0.0;
	bool bReturning = false;
	bool bWalking = false;
	FName ContactId;
	FString DisplayName;
};
