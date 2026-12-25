// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CountyInteractable.h"
#include "Construction/CountyDurableStore.h"
#include "GameFramework/Actor.h"
#include "CountyMotelAndJobs.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ECountyMotelRole : uint8
{
	Owner,
	FrontDesk,
	Bellhop,
	Cleaner
};

UENUM(BlueprintType)
enum class ECountyDealershipJobRole : uint8
{
	Owner,
	Mechanic,
	CarSalesman
};

/**
 * Physical, modular Sunset Pines Motel actor.
 * Supports expanding 2 -> 12 connected rooms, customizing themes via Phone,
 * cleaning dirty rooms with supplies, luggage delivery (Bellhop), and key handoff (Front Desk).
 */
UCLASS()
class TP_THIRDPERSON_API ACountyMotelBuilding : public AActor, public ICountyInteractable
{
	GENERATED_BODY()

public:
	ACountyMotelBuilding();
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool ExpandAddRoom();

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool CustomizeRoomTheme(int32 RoomNumber, const FString& NewTheme);

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool BuyCleaningSupplies(int32 BundleCount = 5);

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool CheckInGuestAndHandKey();

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool DeliverPendingLuggage();

	UFUNCTION(BlueprintCallable, Category="Motel")
	bool CleanNextDirtyRoom();

	UFUNCTION(BlueprintCallable, Category="Motel")
	void SetActiveRole(ECountyMotelRole NewRole);

	UFUNCTION(BlueprintPure, Category="Motel")
	int32 GetRoomCount() const { return Rooms.Num(); }

	UFUNCTION(BlueprintPure, Category="Motel")
	int32 GetSuppliesCount() const { return CleaningSupplies; }

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool Interact_Implementation(AActor* Interactor) override;

	static constexpr int32 MaxRooms = 12;
	static constexpr int64 RoomBuildCostCents = 1200000;
	static constexpr int64 SupplyCrateCostCents = 8500;

private:
	void RebuildVisualModules();
	void PersistRoom(const FCountyMotelRoomRecord& Room);
	FLinearColor ThemeToAccentColor(const FString& Theme) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> DeskInteract;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> SignText;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> DynamicParts;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> RoomLabels;

	TArray<FCountyMotelRoomRecord> Rooms;
	int32 CleaningSupplies = 6;
	ECountyMotelRole ActiveRole = ECountyMotelRole::Owner;
	int32 NextActionCycle = 0;
};
