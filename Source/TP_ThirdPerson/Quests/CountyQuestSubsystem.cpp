#include "Quests/CountyQuestSubsystem.h"

#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Quests/CountyQuestContact.h"

namespace
{
	enum class EGate
	{
		Talk, OwnLot, Wholesale, Inspect, TestDrive, FirstSale, Open, Price, Staff, Campaign,
		Bay, PauseStock, ThirdSale, TierTwo, ResumeStock, Profit, TierThree
	};

	struct FMainBeat
	{
		FName Id;
		const TCHAR* Title;
		FName Speaker;
		EGate Gate;
		const TCHAR* Objective;
		const TCHAR* Line;
	};

	struct FSideStory
	{
		FName Id;
		const TCHAR* Title;
		FName Start;
		FName Middle;
		FName End;
		const TCHAR* StartLine;
		const TCHAR* MiddleLine;
		const TCHAR* EndLine;
	};

#include "CountyQuestStory.inl"

	static_assert(UE_ARRAY_COUNT(Dealership) == 26);
	static_assert(UE_ARRAY_COUNT(SideStories) == 10);
	const FString StarterLotId(TEXT("Plot_MainStreetShop"));

	struct FContactSite
	{
		FName Id;
		const TCHAR* Name;
		FVector Location;
	};

	const FContactSite Sites[] = {
		{TEXT("clerk"), TEXT("Nora, business clerk"), FVector(-24150, 2100, 585)},
		{TEXT("mara"), TEXT("Mara, lot mentor"), FVector(-14250, 1340, 585)},
		{TEXT("ellis"), TEXT("Ellis, mechanic"), FVector(-13400, 1340, 585)},
		{TEXT("jo"), TEXT("Jo, hospital porter"), FVector(-15200, 1900, 585)},
		{TEXT("dana"), TEXT("Dana, radio host"), FVector(-17800, 2300, 585)},
		{TEXT("tess"), TEXT("Tess, apprentice"), FVector(-19100, 10300, 585)},
		{TEXT("len"), TEXT("Len, retired driver"), FVector(-22000, 2700, 585)},
		{TEXT("imani"), TEXT("Imani, archivist"), FVector(-25000, 3100, 585)},
		{TEXT("ruth"), TEXT("Ruth, garden volunteer"), FVector(-26300, 3700, 585)},
		{TEXT("ada"), TEXT("Ada, town hall volunteer"), FVector(-27300, 1300, 585)},
		{TEXT("pat"), TEXT("Pat, parade organizer"), FVector(-17400, 920, 585)},
		{TEXT("vale"), TEXT("Vale"), FVector(-16100, -13200, 585)},
		{TEXT("reed"), TEXT("Reed, former worker"), FVector(-13500, -13200, 585)},
		{TEXT("warden"), TEXT("County jail intake officer"), FVector(-18100, 2500, 585)},
	};

	const TCHAR* GetContactDisplayName(FName Id)
	{
		for (const FContactSite& Site : Sites)
		{
			if (Site.Id == Id)
			{
				return Site.Name;
			}
		}
		return TEXT("Mayor Calder");
	}

	bool MeetsGate(const UCountyConstructionSubsystem* Business, EGate Gate)
	{
		if (Gate == EGate::Talk)
		{
			return true;
		}
		const FCountyPlotState* Plot = Business ? Business->FindPlotById(StarterLotId) : nullptr;
		if (!Plot || !Plot->bOwned || Plot->Business.BusinessType != ECountyBusinessType::CarDealership)
		{
			return false;
		}
		const FCountyBusinessOperationState& State = Plot->Business;
		switch (Gate)
		{
		case EGate::OwnLot: return true;
		case EGate::Wholesale: return State.LoopStepIndex >= 1 || State.LoopsCompleted > 0;
		case EGate::Inspect: return State.LoopStepIndex >= 2 || State.LoopsCompleted > 0;
		case EGate::TestDrive: return State.LoopStepIndex >= 3 || State.LoopsCompleted > 0;
		case EGate::FirstSale: return State.LoopsCompleted >= 1;
		case EGate::Open: return State.bIsOpen;
		case EGate::Price: return !FMath::IsNearlyEqual(State.PriceMultiplier, 1.0f);
		case EGate::Staff:
			return Business->GetHiredEmployees().ContainsByPredicate([](const FCountyEmployeeRecord& Worker)
			{
				return Worker.AssignedPlotId == StarterLotId;
			});
		case EGate::Campaign: return State.MarketingBoostTicks > 0;
		case EGate::Bay: return Plot->bDeliveryBayUpgraded;
		case EGate::PauseStock: return !State.bAutoRestock;
		case EGate::ThirdSale: return State.LoopsCompleted >= 3;
		case EGate::TierTwo: return State.UpgradeTier >= 2;
		case EGate::ResumeStock: return State.bAutoRestock;
		case EGate::Profit:
			return State.LoopsCompleted >= 5 && State.TotalRevenueCents > State.OperatingExpensesCents
				&& State.TotalRevenueCents - State.OperatingExpensesCents > State.TotalPayrollCents;
		case EGate::TierThree: return State.UpgradeTier >= 3;
		default: return false;
		}
	}
}

bool UCountyQuestSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCountyQuestSubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	// Construction currently owns one shared local business portfolio.
	if (World.GetNetMode() != NM_Standalone || !World.GetMapName().Contains(TEXT("Lvl_CountyDrivingSandbox")))
	{
		return;
	}

	Tracked = Dealership[0].Id;
	auto SpawnContact = [&World, this](FName Id, const TCHAR* Name, FVector Site, bool bFindGround) -> ACountyQuestContact*
	{
		const FName AnchorTag(*FString::Printf(TEXT("CountyQuestContact_%s"), *Id.ToString()));
		for (TActorIterator<ATargetPoint> It(&World); It; ++It)
		{
			if (It->ActorHasTag(AnchorTag))
			{
				Site = It->GetActorLocation();
				bFindGround = false;
				break;
			}
		}
		if (bFindGround)
		{
			FHitResult Hit;
			if (World.LineTraceSingleByChannel(Hit, Site + FVector(0, 0, 600), Site - FVector(0, 0, 1500), ECC_WorldStatic))
			{
				Site.Z = Hit.ImpactPoint.Z;
			}
			Site.Z += 90.0;
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
		if (ACountyQuestContact* Contact = World.SpawnActor<ACountyQuestContact>(Site, FRotator(0, -90, 0), Params))
		{
			Contact->Configure(Id, Name);
			Contacts.Add(Contact);
			++Revision;
			return Contact;
		}
		return nullptr;
	};

	for (const FContactSite& Site : Sites)
	{
		SpawnContact(Site.Id, Site.Name, Site.Location, true);
	}
	SpawnContact(TEXT("mayor"), GetContactDisplayName(FName(TEXT("mayor"))),
		UCountyRadioBroadcastSubsystem::GetTownHallDeskLocation() + FVector(0, 250, 0), false);

	// Short, curbside walks along the existing intro route.
	const FContactSite Pedestrians[] = {
		{TEXT("commuter"), TEXT("Commuter"), FVector(-5150, 10100, 585)},
		{TEXT("shopkeeper"), TEXT("Shopkeeper"), FVector(-14200, 13100, 585)},
		{TEXT("courier"), TEXT("Courier"), FVector(-18900, 920, 585)},
		{TEXT("visitor"), TEXT("Town Hall visitor"), FVector(-23100, 2500, 585)},
	};
	for (const FContactSite& Site : Pedestrians)
	{
		if (ACountyQuestContact* Pedestrian = SpawnContact(Site.Id, Site.Name, Site.Location, true))
		{
			Pedestrian->SetWalkRoute(FVector(-470.0, 0.0, 0.0));
		}
	}
}

ACountyQuestContact* UCountyQuestSubsystem::FindContact(FName Id) const
{
	for (const TWeakObjectPtr<ACountyQuestContact>& Contact : Contacts)
	{
		if (Contact.IsValid() && Contact->GetContactId() == Id)
		{
			return Contact.Get();
		}
	}
	return nullptr;
}

TArray<FCountyQuestEntry> UCountyQuestSubsystem::GetJournal() const
{
	TArray<FCountyQuestEntry> Entries;
	if (Contacts.IsEmpty())
	{
		return Entries;
	}

	auto AddChapter = [&Entries](const FMainBeat& Beat, bool bComplete)
	{
		Entries.Add({Beat.Id, Beat.Title, Beat.Objective, false, bComplete, true});
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Dealership) && Index <= MainStep; ++Index)
	{
		AddChapter(Dealership[Index], Index < MainStep);
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Underworld) && Index <= UnderworldStep; ++Index)
	{
		AddChapter(Underworld[Index], Index < UnderworldStep);
	}
	for (const FSideStory& Side : SideStories)
	{
		const int32 Progress = SideProgress.FindRef(Side.Id);
		const FName Next = Progress == 0 ? Side.Start : (Progress == 1 ? Side.Middle : Side.End);
		Entries.Add({Side.Id, Progress > 0 ? Side.Title : TEXT("Undiscovered side quest"),
			FString::Printf(TEXT("Talk to %s"), GetContactDisplayName(Next)), true, Progress == 3, Progress > 0});
	}
	return Entries;
}

FString UCountyQuestSubsystem::GetTrackedObjective() const
{
	if (Contacts.IsEmpty())
	{
		return FString();
	}
	if (MainStep < UE_ARRAY_COUNT(Dealership) && Tracked == Dealership[MainStep].Id)
	{
		return FString::Printf(TEXT("%s\n%s"), Dealership[MainStep].Title, Dealership[MainStep].Objective);
	}
	if (UnderworldStep < UE_ARRAY_COUNT(Underworld) && Tracked == Underworld[UnderworldStep].Id)
	{
		return FString::Printf(TEXT("%s\n%s"), Underworld[UnderworldStep].Title, Underworld[UnderworldStep].Objective);
	}
	for (const FSideStory& Side : SideStories)
	{
		if (Tracked == Side.Id)
		{
			const int32 Progress = SideProgress.FindRef(Side.Id);
			const FName Contact = Progress == 0 ? Side.Start : (Progress == 1 ? Side.Middle : Side.End);
			const TCHAR* Title = Progress > 0 ? Side.Title : TEXT("Undiscovered side quest");
			return FString::Printf(TEXT("%s\nTalk to %s"), Title, GetContactDisplayName(Contact));
		}
	}
	return FString();
}

void UCountyQuestSubsystem::ToggleTracking(FName Id)
{
	Tracked = Tracked == Id ? NAME_None : Id;
	++Revision;
}

TArray<FCountyQuestMarker> UCountyQuestSubsystem::GetMarkers() const
{
	TArray<FCountyQuestMarker> Markers;
	auto AddMarker = [&](FName Speaker, const TCHAR* Label, bool bDiscovery)
	{
		if (const ACountyQuestContact* Contact = FindContact(Speaker))
		{
			Markers.Add({Contact->GetActorLocation(), Label, bDiscovery});
		}
	};
	if (MainStep < UE_ARRAY_COUNT(Dealership) && Tracked == Dealership[MainStep].Id)
	{
		AddMarker(Dealership[MainStep].Speaker, TEXT("!"), false);
	}
	if (UnderworldStep < UE_ARRAY_COUNT(Underworld) && Tracked == Underworld[UnderworldStep].Id)
	{
		AddMarker(Underworld[UnderworldStep].Speaker, TEXT("!"), false);
	}
	for (const FSideStory& Side : SideStories)
	{
		const int32 Progress = SideProgress.FindRef(Side.Id);
		if (Progress == 0)
		{
			AddMarker(Side.Start, TEXT("?"), true);
		}
		else if (Progress < 3 && Tracked == Side.Id)
		{
			AddMarker(Progress == 1 ? Side.Middle : Side.End, TEXT("!"), false);
		}
	}
	return Markers;
}

FString UCountyQuestSubsystem::GetSubtitle() const
{
	return GetWorld()->GetTimeSeconds() < SubtitleUntil ? Subtitle : FString();
}

bool UCountyQuestSubsystem::Talk(ACountyQuestContact& Contact, AActor* Interactor)
{
	APawn* Pawn = Cast<APawn>(Interactor);
	const APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (GetWorld()->GetNetMode() != NM_Standalone || !Contact.HasAuthority() || !Player || !Player->HasAuthority()
		|| FindContact(Contact.GetContactId()) != &Contact
		|| FVector::DistSquared(Contact.GetActorLocation(), Pawn->GetActorLocation()) > FMath::Square(410.0))
	{
		return false;
	}
	// Consume the interaction once during the current line. The journal retains it after the subtitle fades.
	if (GetWorld()->GetTimeSeconds() < SubtitleUntil)
	{
		return true;
	}

	const FName Speaker = Contact.GetContactId();
	auto Speak = [&](const TCHAR* Line, const FString& VoiceId = FString())
	{
		Subtitle = FString::Printf(TEXT("%s: %s"), GetContactDisplayName(Speaker), Line);
		double Duration = FMath::Clamp(Subtitle.Len() / 17.0, 3.0, 13.0);
		if (!VoiceId.IsEmpty())
		{
			const FString AssetName = TEXT("VO_") + VoiceId.ToLower().Replace(TEXT("-"), TEXT("_"));
			const FString Path = FString::Printf(TEXT("/Game/County/Audio/QuestVoice/%s.%s"), *AssetName, *AssetName);
			if (USoundWave* Voice = LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn))
			{
				UGameplayStatics::SpawnSoundAttached(Voice, Contact.GetRootComponent());
				Duration = FMath::Max(Duration, static_cast<double>(Voice->GetDuration()));
			}
			ConversationLog.Add(Subtitle);
			++Revision;
		}
		SubtitleUntil = GetWorld()->GetTimeSeconds() + Duration;
		return true;
	};

	auto AdvanceChapter = [&](const FMainBeat& Beat, int32& Step)
	{
		if (!MeetsGate(GetWorld()->GetSubsystem<UCountyConstructionSubsystem>(), Beat.Gate))
		{
			return Speak(Beat.Objective);
		}
		if (Beat.Id == TEXT("sentence"))
		{
			ATargetPoint* Custody = nullptr;
			for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
			{
				if (It->ActorHasTag(TEXT("CountyQuestCustody")))
				{
					Custody = *It;
					break;
				}
			}
			if (!Custody || !Pawn->TeleportTo(Custody->GetActorLocation(), Pawn->GetActorRotation()))
			{
				return Speak(TEXT("The cell is unavailable. Check back when intake is open."));
			}
		}
		++Step;
		if (Tracked == Beat.Id)
		{
			if (&Step == &UnderworldStep && Step < UE_ARRAY_COUNT(Underworld))
			{
				Tracked = Underworld[Step].Id;
			}
			else if (MainStep < UE_ARRAY_COUNT(Dealership))
			{
				Tracked = Dealership[MainStep].Id;
			}
			else
			{
				Tracked = NAME_None;
			}
		}
		return Speak(Beat.Line, Beat.Id.ToString());
	};

	auto AdvanceSide = [&](const FSideStory& Side)
	{
		const int32 Progress = SideProgress.FindRef(Side.Id);
		if ((Progress == 0 && Side.Start == Speaker) || (Progress == 1 && Side.Middle == Speaker)
			|| (Progress == 2 && Side.End == Speaker))
		{
			SideProgress.Add(Side.Id, Progress + 1);
			if (Progress < 2)
			{
				Tracked = Side.Id;
			}
			else
			{
				Tracked = MainStep < UE_ARRAY_COUNT(Dealership) ? Dealership[MainStep].Id : NAME_None;
			}
			const FString VoiceId = FString::Printf(TEXT("%s_%d"), *Side.Id.ToString(), Progress);
			Speak(Progress == 0 ? Side.StartLine : (Progress == 1 ? Side.MiddleLine : Side.EndLine), VoiceId);
			return true;
		}
		return false;
	};

	for (const FSideStory& Side : SideStories)
	{
		if (Tracked == Side.Id && AdvanceSide(Side))
		{
			return true;
		}
	}
	if (UnderworldStep < UE_ARRAY_COUNT(Underworld) && Underworld[UnderworldStep].Speaker == Speaker
		&& Underworld[UnderworldStep].Id == Tracked)
	{
		return AdvanceChapter(Underworld[UnderworldStep], UnderworldStep);
	}
	if (MainStep < UE_ARRAY_COUNT(Dealership) && Dealership[MainStep].Speaker == Speaker)
	{
		return AdvanceChapter(Dealership[MainStep], MainStep);
	}
	if (UnderworldStep < UE_ARRAY_COUNT(Underworld) && Underworld[UnderworldStep].Speaker == Speaker)
	{
		const FMainBeat& Beat = Underworld[UnderworldStep];
		Tracked = Beat.Id;
		return AdvanceChapter(Beat, UnderworldStep);
	}
	for (const FSideStory& Side : SideStories)
	{
		if (AdvanceSide(Side))
		{
			return true;
		}
	}
	return Speak(TEXT("Good to see you around town."));
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyQuestStoryTest, "County.Quests.StoryContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyQuestStoryTest::RunTest(const FString& Parameters)
{
	TSet<FName> QuestIds;
	TSet<FName> Contacts = {FName(TEXT("mayor"))};
	for (const FContactSite& Site : Sites)
	{
		Contacts.Add(Site.Id);
	}

	auto CheckId = [&](FName Id)
	{
		TestFalse(FString::Printf(TEXT("Unique quest ID %s"), *Id.ToString()), QuestIds.Contains(Id));
		QuestIds.Add(Id);
	};
	auto CheckChapter = [&](const FMainBeat& Beat)
	{
		CheckId(Beat.Id);
		TestTrue(FString::Printf(TEXT("Known speaker for %s"), Beat.Title), Contacts.Contains(Beat.Speaker));
		TestTrue(FString::Printf(TEXT("Objective and dialogue for %s"), Beat.Title), *Beat.Objective && *Beat.Line);
	};

	for (const FMainBeat& Beat : Dealership)
	{
		CheckChapter(Beat);
	}
	for (const FMainBeat& Beat : Underworld)
	{
		CheckChapter(Beat);
	}
	TSet<FName> DiscoveryContacts;
	for (const FSideStory& Side : SideStories)
	{
		CheckId(Side.Id);
		TestTrue(FString::Printf(TEXT("Known contacts for %s"), Side.Title),
			Contacts.Contains(Side.Start) && Contacts.Contains(Side.Middle) && Contacts.Contains(Side.End));
		TestFalse(FString::Printf(TEXT("Separate minimap discovery for %s"), Side.Title),
			DiscoveryContacts.Contains(Side.Start));
		DiscoveryContacts.Add(Side.Start);
	}
	TestEqual(TEXT("The dealership's mastery chapter leads to Town Hall"),
		Dealership[UE_ARRAY_COUNT(Dealership) - 1].Speaker, FName(TEXT("mayor")));
	return true;
}
#endif
