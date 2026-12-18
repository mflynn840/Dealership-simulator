#pragma once

#include "CoreMinimal.h"
#include "Construction/CountyConstructionTypes.h"
#include "Quests/CountyQuestCatalog.h"
#include "CountyCampaignCatalog.generated.h"

UENUM(BlueprintType)
enum class ECountyCampaignDomain : uint8
{
	BusinessCycle,
	FuelStation,
	Landlord,
	RealEstate,
	Contractor,
	Clinic,
	RepairShop,
	WarehouseFreight,
	BankLoan,
	AgencyPolice,
	AgencyFBI,
	AgencyIRS,
	ScenarioCrisis,
	ScenarioTheft,
	RestrictedBotanical,
	RestrictedLab,
	CivicPolicy
};

USTRUCT(BlueprintType)
struct FCountyCampaignChapterDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FName ChapterId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FName CampaignId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString CampaignTitle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString ChapterTitle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString ContactName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString Location;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString Objective;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString ChoiceA;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString ChoiceB;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	FString ConsequenceSummary;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	ECountyCampaignDomain Domain = ECountyCampaignDomain::BusinessCycle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	ECountyBusinessType BusinessType = ECountyBusinessType::RetailStore;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	int32 RequiredLoops = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FCountyQuestLine> Dialogue;
};

/** Chapter order within each campaign determines its prerequisite. */
UCLASS(BlueprintType)
class TP_THIRDPERSON_API UCountyCampaignCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Campaign")
	TArray<FCountyCampaignChapterDef> Chapters;

	TArray<FText> Validate() const;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
