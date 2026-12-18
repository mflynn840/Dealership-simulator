// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "TP_ThirdPersonCharacter.h"
#include "CountyResidentCharacter.generated.h"

struct FCountyHealthChange;

/** Nearby character projection of one persistent resident. Population state belongs to the world subsystem. */
UCLASS()
class ACountyResidentCharacter final : public ATP_ThirdPersonCharacter
{
	GENERATED_BODY()

public:
	ACountyResidentCharacter();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void ConfigureResident(FName InResidentId, const FString& InDisplayName, int32 InAppearanceIndex, int32 InHealth);
	FName GetResidentId() const { return ResidentId; }
	const FString& GetResidentDisplayName() const { return ResidentDisplayName; }

private:
	UFUNCTION()
	void OnRep_AppearanceIndex();

	UFUNCTION()
	void OnResidentHealthChanged(const FCountyHealthChange& Change);

	UPROPERTY(Replicated)
	FName ResidentId;

	UPROPERTY(Replicated)
	FString ResidentDisplayName;

	UPROPERTY(ReplicatedUsing=OnRep_AppearanceIndex)
	int32 AppearanceIndex = INDEX_NONE;

	int32 InitialHealth = 100;
};
