// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CountyIntroSaveGame.generated.h"

/** Persistent save record for the Enterprise County opening radio broadcast and Town Hall registration. */
UCLASS()
class TP_THIRDPERSON_API UCountyIntroSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* DefaultSlotName = TEXT("CountyIntroProgress");
	static constexpr int32 DefaultUserIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category="EnterpriseCounty|Intro")
	bool bIntroBroadcastCompleted = false;

	UPROPERTY(BlueprintReadWrite, Category="EnterpriseCounty|Intro")
	bool bIntroBroadcastSkipped = false;

	UPROPERTY(BlueprintReadWrite, Category="EnterpriseCounty|Intro")
	bool bResidentRegistered = false;

	UPROPERTY(BlueprintReadWrite, Category="EnterpriseCounty|Intro")
	FString RegisteredResidentName = TEXT("New Resident");
};
