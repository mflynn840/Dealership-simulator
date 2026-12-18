// Copyright Epic Games, Inc. All Rights Reserved.

#include "NPC/CountyPopulationSubsystem.h"

#include "AIController.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "NPC/CountyPopulationAnchor.h"
#include "NPC/CountyResidentCharacter.h"
#include "CountySimCore/CountyPopulation.h"
#include "CountySimCore/Types.h"

namespace
{
	constexpr uint32 MaxVisibleResidents = 24;
	constexpr double ResidentInterestRangeCm = 18000.0;

	county::sim::EntityId MakeSiteId(const FName StableSiteId)
	{
		const FString StableText = StableSiteId.ToString().ToLower();
		const uint32 A = FCrc::StrCrc32(*StableText);
		const uint32 B = FCrc::StrCrc32(*StableText, A ^ 0x6d2b79f5u);
		const uint32 C = FCrc::StrCrc32(*StableText, B ^ 0x1b873593u);
		const uint32 D = FCrc::StrCrc32(*StableText, C ^ 0x85ebca6bu);
		const FString Encoded = FString::Printf(TEXT("%08x-%04x-4%03x-8%03x-%08x%04x"), A,
			static_cast<uint16>(B >> 16), static_cast<uint16>(B & 0x0fffu),
			static_cast<uint16>(C & 0x0fffu), D, static_cast<uint16>(C >> 16));
		FTCHARToUTF8 Utf8(*Encoded);
		return county::sim::EntityId::parse(std::string_view(Utf8.Get(), Utf8.Length())).value_or(county::sim::EntityId{});
	}

	FString KeyFor(const county::sim::EntityId Id)
	{
		return UTF8_TO_TCHAR(Id.to_string().c_str());
	}
}

struct FCountyPopulationRuntime
{
	county::sim::CountyPopulation Model;
	TMap<FString, TWeakObjectPtr<ACountyPopulationAnchor>> Sites;
	TMap<FString, TWeakObjectPtr<ACountyResidentCharacter>> Residents;
	TMap<FString, FString> Destinations;
	bool bInitialized = false;
	double NextTickAt = 0.0;
	double NextReconcileAt = 0.0;
};

UCountyPopulationSubsystem::~UCountyPopulationSubsystem() = default;

void UCountyPopulationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Runtime = MakeShared<FCountyPopulationRuntime>();
}

void UCountyPopulationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	BuildPopulationFromWorld();
}

void UCountyPopulationSubsystem::Deinitialize()
{
	if (Runtime && GetWorld() && GetWorld()->GetNetMode() != NM_Client)
	{
		for (const TPair<FString, TWeakObjectPtr<ACountyResidentCharacter>>& Pair : Runtime->Residents)
		{
			if (ACountyResidentCharacter* Resident = Pair.Value.Get())
			{
				Resident->Destroy();
			}
		}
	}
	Runtime.Reset();
	Super::Deinitialize();
}

bool UCountyPopulationSubsystem::IsTickable() const
{
	const UWorld* World = GetWorld();
	return Runtime.IsValid() && Runtime->bInitialized && World && World->GetNetMode() != NM_Client;
}

TStatId UCountyPopulationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCountyPopulationSubsystem, STATGROUP_Tickables);
}

void UCountyPopulationSubsystem::Tick(const float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !Runtime || !Runtime->bInitialized || World->GetNetMode() == NM_Client)
	{
		return;
	}
	const double WorldSeconds = World->GetTimeSeconds();
	if (WorldSeconds < Runtime->NextTickAt)
	{
		return;
	}
	Runtime->NextTickAt = WorldSeconds + 1.0;

	int64 Minute = 0;
	if (const UCountyConstructionSubsystem* County = World->GetSubsystem<UCountyConstructionSubsystem>())
	{
		Minute = FMath::Max<int64>(0, FMath::TruncToInt64(County->GetSimulationSeconds() * 10.0 / 60.0));
	}
	Runtime->Model.advance_to(Minute);
	if (WorldSeconds >= Runtime->NextReconcileAt)
	{
		Runtime->NextReconcileAt = WorldSeconds + 5.0;
		ReconcileNearbyResidents();
	}
}

bool UCountyPopulationSubsystem::BuildPopulationFromWorld()
{
	UWorld* World = GetWorld();
	if (!World || !Runtime || World->GetNetMode() == NM_Client)
	{
		return false;
	}

	county::sim::PopulationConfig Config;
	Config.seed = 0x454e544552505249ULL;
	Config.limit = 200;
	TSet<FName> SeenSiteIds;
	for (TActorIterator<ACountyPopulationAnchor> It(World); It; ++It)
	{
		ACountyPopulationAnchor* Anchor = *It;
		if (!IsValid(Anchor) || Anchor->StableSiteId.IsNone() || SeenSiteIds.Contains(Anchor->StableSiteId))
		{
			continue;
		}
		const county::sim::EntityId SiteId = MakeSiteId(Anchor->StableSiteId);
		if (SiteId.is_nil())
		{
			continue;
		}
		SeenSiteIds.Add(Anchor->StableSiteId);
		Runtime->Sites.Add(KeyFor(SiteId), Anchor);
		if (Anchor->HomeCapacity > 0)
		{
			Config.homes.push_back({SiteId, static_cast<uint16>(FMath::Clamp(Anchor->HomeCapacity, 1, 64))});
		}
		if (Anchor->WorkPositions > 0)
		{
			Config.workplaces.push_back({SiteId, static_cast<uint16>(FMath::Clamp(Anchor->WorkPositions, 1, 64)),
				static_cast<uint16>(FMath::Clamp(Anchor->ShiftStartMinute, 0, 1439)),
				static_cast<uint16>(FMath::Clamp(Anchor->ShiftLengthMinutes, 15, 960)), 0x1f});
		}
		if (Anchor->bShoppingDestination)
		{
			Config.shopping_sites.push_back(SiteId);
		}
	}

	int64 InitialMinute = 0;
	if (const UCountyConstructionSubsystem* County = World->GetSubsystem<UCountyConstructionSubsystem>())
	{
		InitialMinute = FMath::Max<int64>(0, FMath::TruncToInt64(County->GetSimulationSeconds() * 10.0 / 60.0));
	}
	Runtime->bInitialized = Runtime->Model.generate(Config, InitialMinute);
	return Runtime->bInitialized;
}

void UCountyPopulationSubsystem::ReconcileNearbyResidents()
{
	UWorld* World = GetWorld();
	if (!World || !Runtime || World->GetNetMode() == NM_Client)
	{
		return;
	}
	TArray<APawn*> Players;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* Controller = It->Get())
		{
			if (APawn* Pawn = Controller->GetPawn())
			{
				Players.Add(Pawn);
			}
		}
	}
	if (Players.IsEmpty())
	{
		return;
	}

	struct FCandidate
	{
		const county::sim::ResidentState* State = nullptr;
		double DistanceSquared = TNumericLimits<double>::Max();
	};
	TArray<FCandidate> Candidates;
	TSet<FString> DesiredResidents;
	for (const county::sim::ResidentState& Resident : Runtime->Model.residents())
	{
		const FString ResidentKey = KeyFor(Resident.id);
		if (Resident.health == 0)
		{
			if (Runtime->Residents.Contains(ResidentKey))
			{
				DesiredResidents.Add(ResidentKey);
			}
			continue;
		}
		if (!Runtime->Sites.Contains(KeyFor(Resident.home)))
		{
			continue;
		}
		const ACountyPopulationAnchor* Home = Runtime->Sites.FindRef(KeyFor(Resident.home)).Get();
		if (!Home)
		{
			continue;
		}
		double DistanceSquared = TNumericLimits<double>::Max();
		for (const APawn* Player : Players)
		{
			DistanceSquared = FMath::Min(DistanceSquared,
				static_cast<double>(FVector::DistSquared2D(Player->GetActorLocation(), Home->GetActorLocation())));
		}
		if (DistanceSquared <= FMath::Square(ResidentInterestRangeCm))
		{
			Candidates.Add({&Resident, DistanceSquared});
		}
	}
	Candidates.Sort([](const FCandidate& A, const FCandidate& B)
	{
		return A.DistanceSquared < B.DistanceSquared;
	});
	if (Candidates.Num() > static_cast<int32>(MaxVisibleResidents))
	{
		Candidates.SetNum(MaxVisibleResidents);
	}

	for (const FCandidate& Candidate : Candidates)
	{
		const county::sim::ResidentState& State = *Candidate.State;
		const FString ResidentKey = KeyFor(State.id);
		DesiredResidents.Add(ResidentKey);
		ACountyResidentCharacter* ResidentActor = Runtime->Residents.FindRef(ResidentKey).Get();
		if (!ResidentActor)
		{
			const ACountyPopulationAnchor* Home = Runtime->Sites.FindRef(KeyFor(State.home)).Get();
			if (!Home)
			{
				continue;
			}
			const uint32 Jitter = FCrc::StrCrc32(*ResidentKey);
			const FVector Offset((static_cast<int32>(Jitter & 0xff) - 127) * 12.0f,
				(static_cast<int32>((Jitter >> 8) & 0xff) - 127) * 12.0f, 0.0f);
			FActorSpawnParameters Spawn;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			ResidentActor = World->SpawnActor<ACountyResidentCharacter>(
				ACountyResidentCharacter::StaticClass(), Home->GetActorLocation() + Offset, Home->GetActorRotation(), Spawn);
			if (!ResidentActor)
			{
				continue;
			}
			ResidentActor->ConfigureResident(FName(*ResidentKey), FString::Printf(TEXT("%s %s"),
				UTF8_TO_TCHAR(State.first_name.c_str()), UTF8_TO_TCHAR(State.last_name.c_str())),
				State.appearance_index, State.health);
			Runtime->Residents.Add(ResidentKey, ResidentActor);
		}

		const FString DestinationKey = KeyFor(State.destination);
		if (State.activity != county::sim::ResidentActivity::Dead
			&& Runtime->Destinations.FindRef(ResidentKey) != DestinationKey)
		{
			if (const ACountyPopulationAnchor* Destination = Runtime->Sites.FindRef(DestinationKey).Get())
			{
				if (AAIController* AI = Cast<AAIController>(ResidentActor->GetController()))
				{
					AI->MoveToLocation(Destination->GetActorLocation(), 90.0f, true);
					Runtime->Destinations.Add(ResidentKey, DestinationKey);
				}
			}
		}
	}

	for (auto It = Runtime->Residents.CreateIterator(); It; ++It)
	{
		if (!It.Value().IsValid())
		{
			Runtime->Destinations.Remove(It.Key());
			It.RemoveCurrent();
		}
		else if (!DesiredResidents.Contains(It.Key()))
		{
			It.Value()->Destroy();
			Runtime->Destinations.Remove(It.Key());
			It.RemoveCurrent();
		}
	}
}

void UCountyPopulationSubsystem::SetResidentHealth(const FName ResidentId, const int32 Health)
{
	if (!Runtime || ResidentId.IsNone())
	{
		return;
	}
	FTCHARToUTF8 Utf8(*ResidentId.ToString());
	const auto Id = county::sim::EntityId::parse(std::string_view(Utf8.Get(), Utf8.Length()));
	if (Id)
	{
		Runtime->Model.set_health(*Id, static_cast<uint8>(FMath::Clamp(Health, 0, 100)));
	}
}

void UCountyPopulationSubsystem::CaptureCheckpoint(TArray<uint8>& OutCheckpoint) const
{
	OutCheckpoint.Reset();
	if (Runtime && Runtime->bInitialized)
	{
		const std::vector<uint8> Bytes = Runtime->Model.encode_checkpoint();
		OutCheckpoint.Append(Bytes.data(), static_cast<int32>(Bytes.size()));
	}
}

bool UCountyPopulationSubsystem::RestoreCheckpoint(const TArray<uint8>& Checkpoint)
{
	if (!Runtime && GetWorld())
	{
		Runtime = MakeShared<FCountyPopulationRuntime>();
	}
	if (!Runtime || (!Runtime->bInitialized && !BuildPopulationFromWorld()))
	{
		return false;
	}
	const std::span<const uint8> Bytes(Checkpoint.GetData(), static_cast<size_t>(Checkpoint.Num()));
	return Runtime->Model.restore_checkpoint(Bytes);
}
