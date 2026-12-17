// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyLanSessionSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "Lifecycle/CountyGameMenu.h"
#include "String/LexFromString.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "SocketSubsystem.h"

#define LOCTEXT_NAMESPACE "CountyLanSession"

namespace
{
	const FName CountySessionName(TEXT("GameSession"));
	const FName CountyNameKey(TEXT("COUNTY_DISPLAY_NAME"));
	const FName CountyProtocolKey(TEXT("COUNTY_LAN_PROTOCOL"));
	constexpr int32 CountyProtocol = 1;

	IOnlineSessionPtr CountySessions()
	{
		IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get(TEXT("NULL"));
		return Subsystem ? Subsystem->GetSessionInterface() : nullptr;
	}
}

void UCountyLanSessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UCountyLanSessionSubsystem::HandleNetworkFailure);
		TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &UCountyLanSessionSubsystem::HandleTravelFailure);
	}
}

void UCountyLanSessionSubsystem::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
		GEngine->OnTravelFailure().Remove(TravelFailureHandle);
	}
	LeaveSession();
	Super::Deinitialize();
}

void UCountyLanSessionSubsystem::SetStatus(const FText& Text)
{
	Status = Text;
	OnChanged.Broadcast();
}

bool UCountyLanSessionSubsystem::HostLobby(const FString& Name, int32 MaxPlayers)
{
	if (!GetWorld() || GetWorld()->GetNetMode() != NM_Standalone || IsBusy() || !CountySessions())
	{
		return false;
	}
	PendingName = Name.TrimStartAndEnd().Left(48);
	if (PendingName.IsEmpty())
	{
		PendingName = TEXT("Enterprise County");
	}
	PendingMaxPlayers = FMath::Clamp(MaxPlayers, 2, 30);
	bHosting = true;
	SetStatus(LOCTEXT("Opening", "Opening LAN lobby…"));
	UGameplayStatics::OpenLevel(GetWorld(), UCountyGameMenu::GetCountyMap(), true,
		FString::Printf(TEXT("listen?CountyLobby=1?MaxPlayers=%d"), PendingMaxPlayers));
	return true;
}

void UCountyLanSessionSubsystem::AdvertiseLobby()
{
	const IOnlineSessionPtr Sessions = CountySessions();
	if (!bHosting || !GetWorld() || GetWorld()->GetNetMode() != NM_ListenServer || !Sessions)
	{
		bHosting = false;
		SetStatus(LOCTEXT("HostUnavailable", "Could not advertise the LAN lobby."));
		return;
	}
	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = true;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.NumPublicConnections = PendingMaxPlayers;
	Settings.BuildUniqueId = GetBuildUniqueId();
	Settings.Set(CountyNameKey, PendingName, EOnlineDataAdvertisementType::ViaOnlineService);
	Settings.Set(CountyProtocolKey, CountyProtocol, EOnlineDataAdvertisementType::ViaOnlineService);
	HostHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateWeakLambda(this, [this](FName Name, bool bSuccess)
		{
			if (Name != CountySessionName)
			{
				return;
			}
			if (const IOnlineSessionPtr CurrentSessions = CountySessions())
			{
				CurrentSessions->ClearOnCreateSessionCompleteDelegate_Handle(HostHandle);
			}
			HostHandle.Reset();
			bHosting = false;
			SetStatus(bSuccess ? LOCTEXT("Advertised", "LAN lobby is discoverable.") :
				LOCTEXT("HostUnavailable", "Could not advertise the LAN lobby."));
		}));
	if (!Sessions->CreateSession(0, CountySessionName, Settings) && HostHandle.IsValid())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(HostHandle);
		HostHandle.Reset();
		bHosting = false;
		SetStatus(LOCTEXT("HostUnavailable", "Could not advertise the LAN lobby."));
	}
}

void UCountyLanSessionSubsystem::MarkSessionStarted()
{
	if (const IOnlineSessionPtr Sessions = CountySessions(); Sessions && Sessions->GetNamedSession(CountySessionName))
	{
		Sessions->StartSession(CountySessionName);
	}
}

void UCountyLanSessionSubsystem::FindGames()
{
	const IOnlineSessionPtr Sessions = CountySessions();
	if (!Sessions || !GetWorld() || GetWorld()->GetNetMode() != NM_Standalone || IsBusy())
	{
		return;
	}
	Search = MakeShared<FOnlineSessionSearch>();
	Search->bIsLanQuery = true;
	Search->MaxSearchResults = 32;
	bSearching = true;
	SetStatus(LOCTEXT("Searching", "Searching the local network…"));
	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateWeakLambda(this, [this](bool bSuccess)
		{
			if (const IOnlineSessionPtr CurrentSessions = CountySessions())
			{
				CurrentSessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
			}
			FindHandle.Reset();
			bSearching = false;
			if (Search.IsValid())
			{
				Search->SearchResults.RemoveAll([](const FOnlineSessionSearchResult& Result)
				{
					int32 Protocol = 0;
					return !Result.IsValid() || !Result.Session.SessionSettings.Get(CountyProtocolKey, Protocol) ||
						Protocol != CountyProtocol || Result.Session.SessionSettings.BuildUniqueId != GetBuildUniqueId();
				});
			}
			SetStatus(!bSuccess ? LOCTEXT("FindFailed", "LAN search failed.") :
				(GetResultLabels().IsEmpty() ? LOCTEXT("None", "No compatible LAN games found.") :
					LOCTEXT("Select", "Choose a LAN game to join.")));
		}));
	if (!Sessions->FindSessions(0, Search.ToSharedRef()) && FindHandle.IsValid())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		FindHandle.Reset();
		bSearching = false;
		Search.Reset();
		SetStatus(LOCTEXT("FindFailed", "LAN search failed."));
	}
}

TArray<FString> UCountyLanSessionSubsystem::GetResultLabels() const
{
	TArray<FString> Labels;
	if (Search.IsValid() && !bSearching && Search->SearchState == EOnlineAsyncTaskState::Done)
	{
		for (const FOnlineSessionSearchResult& Result : Search->SearchResults)
		{
			FString Name;
			Result.Session.SessionSettings.Get(CountyNameKey, Name);
			const int32 Capacity = Result.Session.SessionSettings.NumPublicConnections;
			Labels.Add(FString::Printf(TEXT("%s  ·  %d/%d  ·  %d ms"), *Name,
				FMath::Clamp(Capacity - Result.Session.NumOpenPublicConnections, 0, Capacity), Capacity, Result.PingInMs));
		}
	}
	return Labels;
}

bool UCountyLanSessionSubsystem::JoinResult(int32 Index, APlayerController& Player)
{
	const IOnlineSessionPtr Sessions = CountySessions();
	if (!Sessions || IsBusy() || !Search.IsValid() || !Search->SearchResults.IsValidIndex(Index) ||
		!Player.IsLocalController() || Player.GetNetMode() != NM_Standalone)
	{
		return false;
	}
	JoiningPlayer = &Player;
	bConnecting = true;
	SetStatus(LOCTEXT("Connecting", "Connecting to the LAN host…"));
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateWeakLambda(this,
		[this](FName Name, EOnJoinSessionCompleteResult::Type Result)
		{
			if (Name != CountySessionName)
			{
				return;
			}
			const IOnlineSessionPtr CurrentSessions = CountySessions();
			if (CurrentSessions)
			{
				CurrentSessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
			}
			JoinHandle.Reset();
			FString Address;
			APlayerController* LocalPlayer = JoiningPlayer.Get();
			if (Result == EOnJoinSessionCompleteResult::Success && CurrentSessions && LocalPlayer &&
				CurrentSessions->GetResolvedConnectString(Name, Address))
			{
				LocalPlayer->ClientTravel(Address, TRAVEL_Absolute);
				return;
			}
			LeaveSession();
			SetStatus(LOCTEXT("JoinFailed", "Could not join the selected LAN game."));
		}));
	if (!Sessions->JoinSession(0, CountySessionName, Search->SearchResults[Index]) && JoinHandle.IsValid())
	{
		LeaveSession();
		SetStatus(LOCTEXT("JoinFailed", "Could not join the selected LAN game."));
		return false;
	}
	return true;
}

bool UCountyLanSessionSubsystem::ParseDirectAddress(const FString& Input, FString& OutAddress)
{
	const FString Trimmed = Input.TrimStartAndEnd();
	FString Host = Trimmed;
	FString PortString;
	int32 Port = 7777;
	if (Trimmed.Split(TEXT(":"), &Host, &PortString) &&
		(!LexTryParseString(Port, *PortString) || Port <= 0 || Port > 65535))
	{
		return false;
	}
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!Sockets || Host.IsEmpty() || Host.Contains(TEXT("[")) || Host.Contains(TEXT(":")))
	{
		return false;
	}
	bool bValid = false;
	const TSharedRef<FInternetAddr> Address = Sockets->CreateInternetAddr();
	Address->SetIp(*Host, bValid);
	if (!bValid)
	{
		return false;
	}
	Address->SetPort(Port);
	OutAddress = Address->ToString(true);
	return true;
}

bool UCountyLanSessionSubsystem::JoinDirect(const FString& Address, APlayerController& Player)
{
	FString Destination;
	if (IsBusy() || !Player.IsLocalController() || Player.GetNetMode() != NM_Standalone || !ParseDirectAddress(Address, Destination))
	{
		SetStatus(LOCTEXT("BadAddress", "Enter a host IPv4 address with an optional port."));
		return false;
	}
	JoiningPlayer = &Player;
	bConnecting = true;
	SetStatus(LOCTEXT("Connecting", "Connecting to the LAN host…"));
	Player.ClientTravel(Destination, TRAVEL_Absolute);
	return true;
}

void UCountyLanSessionSubsystem::LeaveSession()
{
	if (const IOnlineSessionPtr Sessions = CountySessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(HostHandle);
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		if (bSearching)
		{
			Sessions->CancelFindSessions();
		}
		if (Sessions->GetNamedSession(CountySessionName))
		{
			Sessions->DestroySession(CountySessionName);
		}
	}
	HostHandle.Reset();
	FindHandle.Reset();
	JoinHandle.Reset();
	Search.Reset();
	JoiningPlayer.Reset();
	bConnecting = false;
	bSearching = false;
	bHosting = false;
}

void UCountyLanSessionSubsystem::HandleNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error)
{
	if (World && World->GetGameInstance() == GetGameInstance())
	{
		LeaveSession();
		SetStatus(FText::Format(LOCTEXT("NetworkFailure", "LAN connection ended. {0}"), FText::FromString(Error)));
	}
}

void UCountyLanSessionSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
	if (World && World->GetGameInstance() == GetGameInstance())
	{
		if (UCountySaveSubsystem* Saves = GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
		{
			Saves->CancelPendingTravel();
		}
		LeaveSession();
		SetStatus(FText::Format(LOCTEXT("TravelFailure", "Could not open the game. {0}"), FText::FromString(Error)));
	}
}

#undef LOCTEXT_NAMESPACE
