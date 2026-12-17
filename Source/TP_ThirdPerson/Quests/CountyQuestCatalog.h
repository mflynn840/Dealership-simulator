#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CountyQuestCatalog.generated.h"

UENUM(BlueprintType)
enum class ECountyQuestBusinessGate : uint8
{
	Talk, OwnLot, Wholesale, Inspect, TestDrive, FirstSale, Open, Price, Staff, Campaign,
	Bay, PauseStock, ThirdSale, TierTwo, ResumeStock, Profit, TierThree
};

USTRUCT(BlueprintType)
struct FCountyQuestLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FName VoiceId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FName Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue", meta=(MultiLine=true))
	FString Text;
};

USTRUCT(BlueprintType)
struct FCountyQuestChapter
{
	GENERATED_BODY()

	FCountyQuestChapter() = default;
	FCountyQuestChapter(FName InId, FString InTitle, FName InSpeaker, ECountyQuestBusinessGate InGate,
		FString InObjective, FString InLine)
		: Id(InId), Title(MoveTemp(InTitle)), Speaker(InSpeaker), Gate(InGate),
		  Objective(MoveTemp(InObjective)), Line(MoveTemp(InLine))
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chapter")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chapter")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chapter")
	FName Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chapter")
	ECountyQuestBusinessGate Gate = ECountyQuestBusinessGate::Talk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chapter")
	FString Objective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue", meta=(MultiLine=true))
	FString Line;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FCountyQuestLine> FollowUp;
};

USTRUCT(BlueprintType)
struct FCountySideQuest
{
	GENERATED_BODY()

	FCountySideQuest() = default;
	FCountySideQuest(FName InId, FString InTitle, FName InStart, FName InMiddle, FName InEnd,
		FString InStartLine, FString InMiddleLine, FString InEndLine)
		: Id(InId), Title(MoveTemp(InTitle)), Start(InStart), Middle(InMiddle), End(InEnd),
		  StartLine(MoveTemp(InStartLine)), MiddleLine(MoveTemp(InMiddleLine)), EndLine(MoveTemp(InEndLine))
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Contacts")
	FName Start;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Contacts")
	FName Middle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Contacts")
	FName End;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FString StartLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FString MiddleLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	FString EndLine;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FCountyQuestLine> StartFollowUp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FCountyQuestLine> MiddleFollowUp;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FCountyQuestLine> EndFollowUp;
};

/** Ordered quest chains used by the standalone County sandbox. */
UCLASS(BlueprintType)
class TP_THIRDPERSON_API UCountyQuestCatalog : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quests")
	TArray<FCountyQuestChapter> Dealership;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quests")
	TArray<FCountyQuestChapter> Underworld;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quests")
	TArray<FCountySideQuest> SideStories;

	TArray<FText> Validate(const TSet<FName>& Contacts) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
