// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Combat/CountyInteractable.h"
#include "TP_ThirdPersonCharacter.h"
#include "CountyArrivalAttendant.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UAnimSequence;

/** Issues the fictional county arrival document to the player assigned to the intro. */
UCLASS()
class ACountyArrivalAttendant : public ATP_ThirdPersonCharacter, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyArrivalAttendant();
	void AssignVisitor(APawn* Visitor);
	bool HasIssuedDocument() const { return bDocumentIssued; }

protected:
	virtual void BeginPlay() override;
	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Document;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTextRenderComponent> Sign;

	UPROPERTY()
	TObjectPtr<UAnimSequence> Idle;

	TWeakObjectPtr<APawn> ExpectedVisitor;
	FTimerHandle PutAwayTimer;
	bool bDocumentIssued = false;
};
