// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CountyLanSessionSubsystem.generated.h"

class APlayerController;
class FOnlineSessionSearch;

/** Process-local coordinator for private LAN sessions using Unreal's Null provider. */
UCLASS()
class TP_THIRDPERSON_API UCountyLanSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool HostLobby(const FString& Name, int32 MaxPlayers);
	void AdvertiseLobby();
	void MarkSessionStarted();
	void FindGames();
	TArray<FString> GetResultLabels() const;
	bool JoinResult(int32 Index, APlayerController& Player);
	bool JoinDirect(const FString& Address, APlayerController& Player);
	void LeaveSession();

	const FText& GetStatus() const { return Status; }
	bool IsBusy() const { return bHosting || bSearching || bConnecting; }
	static bool ParseDirectAddress(const FString& Input, FString& OutAddress);
	FSimpleMulticastDelegate OnChanged;

private:
	void HandleNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
	void SetStatus(const FText& Text);

	TSharedPtr<FOnlineSessionSearch> Search;
	TWeakObjectPtr<APlayerController> JoiningPlayer;
	FDelegateHandle HostHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
	FDelegateHandle NetworkFailureHandle;
	FDelegateHandle TravelFailureHandle;
	FString PendingName;
	int32 PendingMaxPlayers = 8;
	FText Status;
	bool bHosting = false;
	bool bSearching = false;
	bool bConnecting = false;
};
