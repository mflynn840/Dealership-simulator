#include "Quests/CountyQuestSubsystem.h"
#include "Quests/CountyCampaignCatalog.h"

#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/AudioComponent.h"
#include "Construction/CountySaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Engine/World.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Quests/CountyQuestContact.h"

namespace
{
	void RequestMissionCheckpoint(UWorld* World)
	{
		UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
		if (UCountySaveSubsystem* Saves = Instance ? Instance->GetSubsystem<UCountySaveSubsystem>() : nullptr)
		{
			Saves->RequestAutosave(World);
		}
	}

	using EGate = ECountyQuestBusinessGate;

#include "CountyQuestStory.inl"
#include "CountyCampaignStory.inl"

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
		return TEXT("Mayor Evelyn Ward");
	}

	FString GetDialogueSpeakerName(FName Id)
	{
		if (Id == TEXT("mayor"))
		{
			return GetContactDisplayName(Id);
		}
		for (const FContactSite& Site : Sites)
		{
			if (Site.Id == Id)
			{
				return Site.Name;
			}
		}
		FString Name = Id.ToString().Replace(TEXT("_"), TEXT(" "));
		if (!Name.IsEmpty())
		{
			Name[0] = FChar::ToUpper(Name[0]);
		}
		return Name;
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

TSet<FName> UCountyQuestSubsystem::GetSandboxContactIds()
{
	TSet<FName> Result = {FName(TEXT("mayor"))};
	for (const FContactSite& Site : Sites)
	{
		Result.Add(Site.Id);
	}
	return Result;
}

bool UCountyQuestSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCountyQuestSubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	if (World.GetNetMode() != NM_Client)
	{
		LoadCampaignCatalog();
	}
	// Construction currently owns one shared local business portfolio.
	if (World.GetNetMode() == NM_Client || !World.GetMapName().Contains(TEXT("Lvl_CountyDrivingSandbox")))
	{
		return;
	}

	Catalog = LoadObject<UCountyQuestCatalog>(nullptr,
		TEXT("/Game/County/Quests/DA_CountyQuestCatalog.DA_CountyQuestCatalog"), nullptr, LOAD_NoWarn);
	if (Catalog)
	{
		const TArray<FText> Errors = Catalog->Validate(GetSandboxContactIds());
		for (const FText& Error : Errors)
		{
			UE_LOG(LogTemp, Error, TEXT("County quest catalog: %s"), *Error.ToString());
		}
		if (!Errors.IsEmpty())
		{
			Catalog = nullptr;
		}
	}
	if (!Catalog)
	{
		Catalog = NewObject<UCountyQuestCatalog>(this);
		Catalog->Dealership = DefaultDealership;
		Catalog->Underworld = DefaultUnderworld;
		Catalog->SideStories = DefaultSideStories;
	}
	Tracked = Catalog->Dealership.IsEmpty() ? NAME_None : Catalog->Dealership[0].Id;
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

void UCountyQuestSubsystem::Deinitialize()
{
	GetWorld()->GetTimerManager().ClearTimer(DialogueTimer);
	GetWorld()->GetTimerManager().ClearTimer(MentorRingTimer);
	Super::Deinitialize();
}

void UCountyQuestSubsystem::StartMentorHandoff()
{
	if (GetWorld()->GetNetMode() == NM_Standalone && StartupMentorStage == EStartupMentorStage::Inactive && MainStep == 0)
	{
		StartupMentorStage = EStartupMentorStage::AwaitingTaxi;
		++Revision;
	}
}

void UCountyQuestSubsystem::NotifyIntroTaxiArrival()
{
	if (GetWorld()->GetNetMode() == NM_Standalone && IsAwaitingIntroTaxi())
	{
		StartupMentorStage = EStartupMentorStage::AwaitingMayor;
		++Revision;
		RequestMissionCheckpoint(GetWorld());
		UE_LOG(LogTemp, Display, TEXT("County startup: taxi handoff complete; Mayor Ward objective active."));
	}
}

void UCountyQuestSubsystem::TriggerMayorArrivalGreeting(APlayerController* Player)
{
	if (!GetWorld() || GetWorld()->GetNetMode() != NM_Standalone || !Catalog || !Catalog->Dealership.IsValidIndex(1))
	{
		return;
	}
	FString InheritedBusiness = TEXT("Car Dealership (Lot 01)");
	if (const UCountyPlayerLifeSubsystem* Life = GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>())
	{
		InheritedBusiness = Life->GetDynasty().InheritedBusiness;
	}

	ACountyQuestContact* Mayor = FindContact(TEXT("mayor"));
	APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	FCountyQuestLine Greeting;
	Greeting.Speaker = TEXT("mayor");
	if (InheritedBusiness == TEXT("Car Dealership (Lot 01)"))
	{
		Greeting.VoiceId = TEXT("mayor-startup-greeting");
		Greeting.Text = TEXT("Welcome home! Your parents meant a great deal to this town. I told Mara you arrived—head to Lot 01 on Main Street and she will help you set up shop and buy your first car.");
	}
	else if (InheritedBusiness == TEXT("Sunset Pines Motel"))
	{
		Greeting.VoiceId = NAME_None;
		Greeting.Text = TEXT("Welcome home! Sunset Pines Motel is officially in your name. Head to the motel front desk—Maeve has the keys, supplies list, and Room 1 ready for you.");
	}
	else if (InheritedBusiness == TEXT("Enterprise Diner & Kitchen"))
	{
		Greeting.VoiceId = NAME_None;
		Greeting.Text = TEXT("Welcome home! Enterprise Diner & Kitchen has been waiting for its next owner. Chef Marco is firing up the grill—head over to stock supplies and run the rush.");
	}
	else
	{
		Greeting.VoiceId = NAME_None;
		Greeting.Text = TEXT("Welcome to Enterprise County! Every big legacy here starts with an honest shift. Mara will call with job openings so you can earn your first car ($6,500) and a business of your own.");
	}
	DialoguePawn = Pawn;
	PlayDialogueLine(Greeting, Mayor, true, TEXT("Opening"));
	ConversationLog.Add(UCountyPlayerLifeSubsystem::GetStartingMissionObjectiveForBusiness(InheritedBusiness));
	StartupMentorStage = EStartupMentorStage::Accepted;
	MainStep = 1;
	Tracked = Catalog->Dealership[MainStep].Id;
	if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
	{
		Radio->CompleteResidentRegistration(Pawn);
	}
	const float CallDelay = FMath::Clamp(static_cast<float>(SubtitleUntil - GetWorld()->GetTimeSeconds()) + 0.35f, 4.5f, 12.0f);
	GetWorld()->GetTimerManager().ClearTimer(MentorRingTimer);
	GetWorld()->GetTimerManager().SetTimer(MentorRingTimer, this, &UCountyQuestSubsystem::PlayAutoMaraCall, CallDelay);
	++Revision;
	RequestMissionCheckpoint(GetWorld());
	UE_LOG(LogTemp, Display, TEXT("County startup: Mayor greeted player (business='%s'); mission %s auto-activated, follow-up call queued in %.1fs."),
		*InheritedBusiness, *Tracked.ToString(), CallDelay);
}

void UCountyQuestSubsystem::PlayAutoMaraCall()
{
	if (!GetWorld() || !Catalog || !Catalog->Dealership.IsValidIndex(1))
	{
		return;
	}
	FString InheritedBusiness = TEXT("Car Dealership (Lot 01)");
	if (const UCountyPlayerLifeSubsystem* Life = GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>())
	{
		InheritedBusiness = Life->GetDynasty().InheritedBusiness;
	}
	FCountyQuestLine Call;
	Call.Speaker = FName(*UCountyPlayerLifeSubsystem::GetStartingMissionSpeakerForBusiness(InheritedBusiness));
	Call.Text = UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(InheritedBusiness);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		DialoguePawn = PC->GetPawn();
	}
	if (InheritedBusiness == TEXT("Car Dealership (Lot 01)"))
	{
		Call.VoiceId = TEXT("mara-startup-call");
		PlayDialogueLine(Call, nullptr, true, TEXT("Opening"));
	}
	else if (InheritedBusiness == TEXT("Sunset Pines Motel"))
	{
		Call.VoiceId = NAME_None;
		PlayDialogueLine(Call, nullptr, true, TEXT("Motel"));
		if (USoundWave* MotelVO = LoadObject<USoundWave>(nullptr,
			TEXT("/Game/County/Audio/Motel/VO_Motel01_Keys.VO_Motel01_Keys"), nullptr, LOAD_NoWarn))
		{
			if (UAudioComponent* Existing = DialogueAudio.Get())
			{
				Existing->Stop();
			}
			DialogueAudio = UGameplayStatics::SpawnSound2D(GetWorld(), MotelVO);
			SubtitleUntil = GetWorld()->GetTimeSeconds() + FMath::Max(4.0, static_cast<double>(MotelVO->GetDuration()) + 0.5);
		}
	}
	else if (InheritedBusiness == TEXT("Enterprise Diner & Kitchen"))
	{
		Call.VoiceId = NAME_None;
		PlayDialogueLine(Call, nullptr, true, TEXT("Restaurant"));
	}
	else
	{
		Call.VoiceId = NAME_None;
		PlayDialogueLine(Call, nullptr, true, TEXT("Opening"));
	}
	if (UAudioComponent* Audio = DialogueAudio.Get())
	{
		Audio->SetLowPassFilterEnabled(true);
		Audio->SetLowPassFilterFrequency(3600.0f);
	}
	UE_LOG(LogTemp, Display, TEXT("County startup: branching auto-call played for business='%s' speaker='%s'."),
		*InheritedBusiness, *Call.Speaker.ToString());
}

bool UCountyQuestSubsystem::IsStartupMentorHandoffPending() const
{
	return StartupMentorStage != EStartupMentorStage::Inactive && StartupMentorStage != EStartupMentorStage::Accepted;
}

bool UCountyQuestSubsystem::HasIncomingMentorCall(const APlayerController* Player) const
{
	const UWorld* World = GetWorld();
	return World && World->GetNetMode() == NM_Standalone && Player == World->GetFirstPlayerController()
		&& Player && Player->HasAuthority() && Cast<ACharacter>(Player->GetPawn())
		&& StartupMentorStage == EStartupMentorStage::IncomingCall
		&& !World->GetTimerManager().IsTimerActive(MentorRingTimer);
}

void UCountyQuestSubsystem::RingMentorCall()
{
	if (StartupMentorStage != EStartupMentorStage::IncomingCall)
	{
		return;
	}
	if (USoundWave* Ring = LoadObject<USoundWave>(nullptr,
		TEXT("/Game/County/Audio/SFX/SFX_Phone_Ring.SFX_Phone_Ring"), nullptr, LOAD_NoWarn))
	{
		MentorRingAudio = UGameplayStatics::SpawnSound2D(GetWorld(), Ring);
	}
	++Revision;
}

bool UCountyQuestSubsystem::AnswerMentorCall(APlayerController* Player)
{
	if (!HasIncomingMentorCall(Player) || !Catalog || !Catalog->Dealership.IsValidIndex(1))
	{
		return false;
	}

	StartupMentorStage = EStartupMentorStage::Accepted;
	if (UAudioComponent* Ring = MentorRingAudio.Get())
	{
		Ring->Stop();
	}
	// Mara delivers the introduction remotely. Keep the existing chapter IDs and later progression.
	MainStep = 1;
	Tracked = Catalog->Dealership[MainStep].Id;
	FCountyQuestLine Call;
	Call.Speaker = TEXT("mara");
	Call.VoiceId = TEXT("mara-startup-call");
	Call.Text = TEXT("Ward said you made it home. Meet me at Lot 01 on Main Street. I'll show you what to look for on your first car and introduce you to Ellis at the repair bay.");
	DialoguePawn = Player->GetPawn();
	PlayDialogueLine(Call, nullptr, true, TEXT("Opening"));
	if (UAudioComponent* Audio = DialogueAudio.Get())
	{
		Audio->SetLowPassFilterEnabled(true);
		Audio->SetLowPassFilterFrequency(3600.0f);
	}
	RequestMissionCheckpoint(GetWorld());
	UE_LOG(LogTemp, Display, TEXT("County startup: Mara's call answered; mission %s active."), *Tracked.ToString());
	return true;
}

void UCountyQuestSubsystem::RestoreStartupMentorStage(uint8 Stage)
{
	GetWorld()->GetTimerManager().ClearTimer(MentorRingTimer);
	if (UAudioComponent* Ring = MentorRingAudio.Get())
	{
		Ring->Stop();
	}
	StartupMentorStage = IsValidStartupMentorStage(Stage)
		? static_cast<EStartupMentorStage>(Stage) : EStartupMentorStage::Inactive;
	++Revision;
	if (StartupMentorStage == EStartupMentorStage::IncomingCall)
	{
		GetWorld()->GetTimerManager().SetTimer(MentorRingTimer, this, &UCountyQuestSubsystem::RingMentorCall, 0.5f);
	}
}

bool UCountyQuestSubsystem::IsValidStartupMentorStage(uint8 Stage)
{
	return Stage <= static_cast<uint8>(EStartupMentorStage::Accepted);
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

namespace
{
	const FString& ActiveChapterObjective(const FCountyQuestChapter& Chapter)
	{
		// A saved quest catalog can still contain the original counter-only objective.
		if (Chapter.Gate == ECountyQuestBusinessGate::TestDrive)
		{
			const int32 Drive = DefaultDealership.IndexOfByPredicate([](const FCountyQuestChapter& Entry)
				{ return Entry.Gate == ECountyQuestBusinessGate::TestDrive; });
			if (DefaultDealership.IsValidIndex(Drive))
			{
				return DefaultDealership[Drive].Objective;
			}
		}
		return Chapter.Objective;
	}
}

TArray<FCountyQuestEntry> UCountyQuestSubsystem::GetJournal() const
{
	TArray<FCountyQuestEntry> Entries;
	if (!Catalog || Contacts.IsEmpty())
	{
		return Entries;
	}

	auto AddChapter = [&Entries](const FCountyQuestChapter& Beat, ECountyQuestJournalCategory Category, bool bComplete)
	{
		Entries.Add({Beat.Id, Beat.Title, ActiveChapterObjective(Beat), Category, bComplete, true});
	};
	for (int32 Index = 0; !IsStartupMentorHandoffPending() && Index < Catalog->Dealership.Num() && Index <= MainStep; ++Index)
	{
		const FCountyQuestChapter& Beat = Catalog->Dealership[Index];
		const ECountyQuestJournalCategory Category = Beat.Gate == EGate::Talk
			? ECountyQuestJournalCategory::MainStory : ECountyQuestJournalCategory::Business;
		AddChapter(Beat, Category, Index < MainStep);
	}
	for (int32 Index = 0; Index < Catalog->Underworld.Num() && Index <= UnderworldStep; ++Index)
	{
		AddChapter(Catalog->Underworld[Index], ECountyQuestJournalCategory::Underworld, Index < UnderworldStep);
	}
	for (const FCountySideQuest& Side : Catalog->SideStories)
	{
		const int32 Progress = SideProgress.FindRef(Side.Id);
		const FName Next = Progress == 0 ? Side.Start : (Progress == 1 ? Side.Middle : Side.End);
		Entries.Add({Side.Id, Progress > 0 ? Side.Title : FString(TEXT("Undiscovered side quest")),
			FString::Printf(TEXT("Talk to %s"), GetContactDisplayName(Next)), ECountyQuestJournalCategory::SideQuest, Progress == 3, Progress > 0});
	}
	return Entries;
}

FString UCountyQuestSubsystem::GetTrackedObjective() const
{
	switch (StartupMentorStage)
	{
	case EStartupMentorStage::AwaitingTaxi:
		return FString();
	case EStartupMentorStage::AwaitingMayor:
		return TEXT("Town Hall\nWalk inside and greet Mayor Evelyn Ward in her office.");
	case EStartupMentorStage::IncomingCall:
		return GetWorld()->GetTimerManager().IsTimerActive(MentorRingTimer)
			? FString() : FString(TEXT("Incoming call · Mara\nPress P or ↑ to open your phone."));
	default:
		break;
	}
	if (!Catalog || Contacts.IsEmpty())
	{
		return FString();
	}
	if (MainStep < Catalog->Dealership.Num() && Tracked == Catalog->Dealership[MainStep].Id)
	{
		return FString::Printf(TEXT("%s\n%s"), *Catalog->Dealership[MainStep].Title, *ActiveChapterObjective(Catalog->Dealership[MainStep]));
	}
	if (UnderworldStep < Catalog->Underworld.Num() && Tracked == Catalog->Underworld[UnderworldStep].Id)
	{
		return FString::Printf(TEXT("%s\n%s"), *Catalog->Underworld[UnderworldStep].Title, *Catalog->Underworld[UnderworldStep].Objective);
	}
	for (const FCountySideQuest& Side : Catalog->SideStories)
	{
		if (Tracked == Side.Id)
		{
			const int32 Progress = SideProgress.FindRef(Side.Id);
			const FName Contact = Progress == 0 ? Side.Start : (Progress == 1 ? Side.Middle : Side.End);
			const FString Title = Progress > 0 ? Side.Title : FString(TEXT("Undiscovered side quest"));
			return FString::Printf(TEXT("%s\nTalk to %s"), *Title, GetContactDisplayName(Contact));
		}
	}
	return FString();
}

void UCountyQuestSubsystem::ToggleTracking(FName Id)
{
	if (Tracked == Id)
	{
		Tracked = NAME_None;
		++Revision;
		return;
	}
	const TArray<FCountyQuestEntry> Entries = GetJournal();
	if (Entries.ContainsByPredicate([Id](const FCountyQuestEntry& Entry) { return Entry.Id == Id && !Entry.bComplete; }))
	{
		Tracked = Id;
		++Revision;
	}
}

TArray<FCountyQuestMarker> UCountyQuestSubsystem::GetMarkers() const
{
	TArray<FCountyQuestMarker> Markers;
	if (!Catalog)
	{
		return Markers;
	}
	auto AddMarker = [&](FName Speaker, const TCHAR* Label, bool bDiscovery)
	{
		if (const ACountyQuestContact* Contact = FindContact(Speaker))
		{
			Markers.Add({Contact->GetActorLocation(), Label, bDiscovery});
		}
	};
	if (StartupMentorStage == EStartupMentorStage::AwaitingMayor)
	{
		AddMarker(TEXT("mayor"), TEXT("!"), false);
	}
	else if (!IsStartupMentorHandoffPending() && MainStep < Catalog->Dealership.Num() && Tracked == Catalog->Dealership[MainStep].Id)
	{
		AddMarker(Catalog->Dealership[MainStep].Speaker, TEXT("!"), false);
	}
	if (UnderworldStep < Catalog->Underworld.Num() && Tracked == Catalog->Underworld[UnderworldStep].Id)
	{
		AddMarker(Catalog->Underworld[UnderworldStep].Speaker, TEXT("!"), false);
	}
	for (const FCountySideQuest& Side : Catalog->SideStories)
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
	if (!Catalog || GetWorld()->GetNetMode() == NM_Client || !Contact.HasAuthority() || !Player || !Player->HasAuthority()
		|| FindContact(Contact.GetContactId()) != &Contact
		|| FVector::DistSquared(Contact.GetActorLocation(), Pawn->GetActorLocation()) > FMath::Square(410.0))
	{
		return false;
	}
	// Consume the interaction once during the current line. The journal retains it after the subtitle fades.
	if (!PendingDialogue.IsEmpty() || GetWorld()->GetTimeSeconds() < SubtitleUntil)
	{
		return true;
	}

	const FName Speaker = Contact.GetContactId();
	if (StartupMentorStage == EStartupMentorStage::AwaitingMayor && Speaker == TEXT("mayor"))
	{
		FCountyQuestLine Greeting;
		Greeting.Speaker = Speaker;
		Greeting.VoiceId = TEXT("mayor-startup-greeting");
		Greeting.Text = TEXT("Welcome home. Your parents meant a great deal to this town. I told Mara you'd arrived. She knows the car trade here and should be calling you any moment.");
		DialoguePawn = Pawn;
		PlayDialogueLine(Greeting, &Contact, true, TEXT("Opening"));

		StartupMentorStage = EStartupMentorStage::IncomingCall;
		GetWorld()->GetTimerManager().SetTimer(MentorRingTimer, this, &UCountyQuestSubsystem::RingMentorCall,
			FMath::Max(0.1f, static_cast<float>(SubtitleUntil - GetWorld()->GetTimeSeconds())));
		if (UCountyRadioBroadcastSubsystem* Radio = GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>())
		{
			Radio->CompleteResidentRegistration(Pawn);
		}
		RequestMissionCheckpoint(GetWorld());
		UE_LOG(LogTemp, Display, TEXT("County startup: Mayor Ward greeted; Mara's incoming call queued."));
		return true;
	}

	auto Speak = [&](const FString& Text, FName VoiceId = NAME_None)
	{
		FCountyQuestLine Line;
		Line.Speaker = Speaker;
		Line.VoiceId = VoiceId;
		Line.Text = Text;
		DialoguePawn = Pawn;
		PlayDialogueLine(Line, &Contact, !VoiceId.IsNone());
		return true;
	};

	auto AdvanceChapter = [&](const FCountyQuestChapter& Beat, int32& Step)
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
			if (&Step == &UnderworldStep && Step < Catalog->Underworld.Num())
			{
				Tracked = Catalog->Underworld[Step].Id;
			}
			else if (MainStep < Catalog->Dealership.Num())
			{
				Tracked = Catalog->Dealership[MainStep].Id;
			}
			else
			{
				Tracked = NAME_None;
			}
		}
		Speak(Beat.Line, Beat.Id);
		QueueDialogue(Beat.FollowUp, *Pawn);
		RequestMissionCheckpoint(GetWorld());
		return true;
	};

	auto AdvanceSide = [&](const FCountySideQuest& Side)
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
				Tracked = MainStep < Catalog->Dealership.Num() ? Catalog->Dealership[MainStep].Id : NAME_None;
			}
			const FString VoiceId = FString::Printf(TEXT("%s_%d"), *Side.Id.ToString(), Progress);
			Speak(Progress == 0 ? Side.StartLine : (Progress == 1 ? Side.MiddleLine : Side.EndLine), FName(*VoiceId));
			QueueDialogue(Progress == 0 ? Side.StartFollowUp : (Progress == 1 ? Side.MiddleFollowUp : Side.EndFollowUp), *Pawn);
			if (Progress == 2)
			{
				RequestMissionCheckpoint(GetWorld());
			}
			return true;
		}
		return false;
	};

	for (const FCountySideQuest& Side : Catalog->SideStories)
	{
		if (Tracked == Side.Id && AdvanceSide(Side))
		{
			return true;
		}
	}
	if (UnderworldStep < Catalog->Underworld.Num() && Catalog->Underworld[UnderworldStep].Speaker == Speaker
		&& Catalog->Underworld[UnderworldStep].Id == Tracked)
	{
		return AdvanceChapter(Catalog->Underworld[UnderworldStep], UnderworldStep);
	}
	if (!IsStartupMentorHandoffPending() && MainStep < Catalog->Dealership.Num() && Catalog->Dealership[MainStep].Speaker == Speaker)
	{
		return AdvanceChapter(Catalog->Dealership[MainStep], MainStep);
	}
	if (UnderworldStep < Catalog->Underworld.Num() && Catalog->Underworld[UnderworldStep].Speaker == Speaker)
	{
		const FCountyQuestChapter& Beat = Catalog->Underworld[UnderworldStep];
		Tracked = Beat.Id;
		return AdvanceChapter(Beat, UnderworldStep);
	}
	for (const FCountySideQuest& Side : Catalog->SideStories)
	{
		if (AdvanceSide(Side))
		{
			return true;
		}
	}
	return Speak(TEXT("Good to see you around town."));
}

bool UCountyQuestSubsystem::CanSkipDialogue(const APlayerController* Player) const
{
	const APawn* Pawn = DialoguePawn.Get();
	return Player && Player->HasAuthority() && GetWorld()->GetNetMode() != NM_Client
		&& Pawn && Pawn->GetController() == Player
		&& (GetWorld()->GetTimeSeconds() < SubtitleUntil || !PendingDialogue.IsEmpty());
}

void UCountyQuestSubsystem::SkipDialogue(const APlayerController* Player)
{
	if (!CanSkipDialogue(Player))
	{
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(DialogueTimer);
	if (UAudioComponent* Audio = DialogueAudio.Get())
	{
		Audio->Stop();
	}
	DialogueAudio.Reset();
	DialoguePawn.Reset();
	PendingDialogue.Reset();
	SubtitleUntil = 0.0;
	if (GetWorld()->GetTimerManager().IsTimerActive(MentorRingTimer))
	{
		GetWorld()->GetTimerManager().ClearTimer(MentorRingTimer);
		RingMentorCall();
	}
	++Revision;
}

void UCountyQuestSubsystem::PlayDialogueLine(const FCountyQuestLine& Line, AActor* Source,
	const bool bRecord, const TCHAR* VoiceDirectory)
{
	const FString DisplayName = Line.Speaker == TEXT("player") ? TEXT("You") : GetDialogueSpeakerName(Line.Speaker);
	Subtitle = FString::Printf(TEXT("%s: %s"), *DisplayName, *Line.Text);
	double Duration = FMath::Clamp(Subtitle.Len() / 17.0, 3.0, 13.0);
	if (bRecord && !Line.VoiceId.IsNone())
	{
		const FString AssetName = TEXT("VO_") + Line.VoiceId.ToString().ToLower().Replace(TEXT("-"), TEXT("_"));
		const FString Path = FString::Printf(TEXT("/Game/County/Audio/%s/%s.%s"), VoiceDirectory, *AssetName, *AssetName);
		if (USoundWave* Voice = LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn))
		{
			if (Source && Source->GetRootComponent())
			{
				DialogueAudio = UGameplayStatics::SpawnSoundAttached(Voice, Source->GetRootComponent());
			}
			else
			{
				// Phone and campaign dialogue has no world actor to attach to. Keep all authored lines audible.
				DialogueAudio = UGameplayStatics::SpawnSound2D(GetWorld(), Voice);
			}
			Duration = FMath::Max(Duration, static_cast<double>(Voice->GetDuration()));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Missing quest voice asset for line %s (%s)."),
				*Line.VoiceId.ToString(), *Path);
		}
	}
	if (bRecord)
	{
		ConversationLog.Add(Subtitle);
		++Revision;
	}
	SubtitleUntil = GetWorld()->GetTimeSeconds() + Duration;
}

void UCountyQuestSubsystem::QueueDialogue(const TArray<FCountyQuestLine>& FollowUp, APawn& PlayerPawn)
{
	PendingDialogue = FollowUp;
	DialoguePawn = &PlayerPawn;
	if (!PendingDialogue.IsEmpty())
	{
		const float Delay = static_cast<float>(SubtitleUntil - GetWorld()->GetTimeSeconds());
		GetWorld()->GetTimerManager().SetTimer(DialogueTimer, this, &UCountyQuestSubsystem::ContinueDialogue, Delay, false);
	}
}

void UCountyQuestSubsystem::ContinueDialogue()
{
	APawn* Pawn = DialoguePawn.Get();
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Pawn || !Controller || !Controller->IsA<APlayerController>() || PendingDialogue.IsEmpty())
	{
		PendingDialogue.Reset();
		return;
	}
	const FCountyQuestLine Line = PendingDialogue[0];
	PendingDialogue.RemoveAt(0);
	AActor* Speaker = Line.Speaker == TEXT("player") ? static_cast<AActor*>(Pawn) : FindContact(Line.Speaker);
	PlayDialogueLine(Line, Speaker, true);
	if (!PendingDialogue.IsEmpty())
	{
		const float Delay = static_cast<float>(SubtitleUntil - GetWorld()->GetTimeSeconds());
		GetWorld()->GetTimerManager().SetTimer(DialogueTimer, this, &UCountyQuestSubsystem::ContinueDialogue, Delay, false);
	}
}

namespace
{
	bool IsCampaignChapterReady(const UCountyConstructionSubsystem* Biz, const FCountyCampaignChapterDef& Def)
	{
		if (!Biz) return false;
		auto HasBusinessLoops = [&](const ECountyBusinessType Type, const int32 MinLoops)
		{
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == Type && P.Business.LoopsCompleted >= MinLoops)
				{
					return true;
				}
			}
			return false;
		};
		auto OwnsAnyPlot = [&]()
		{
			return Biz->GetPlots().ContainsByPredicate([](const FCountyPlotState& P) { return P.bOwned; });
		};

		switch (Def.Domain)
		{
		case ECountyCampaignDomain::BusinessCycle:
			return HasBusinessLoops(Def.BusinessType, Def.RequiredLoops);
		case ECountyCampaignDomain::FuelStation:
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == ECountyBusinessType::GasStation &&
					(P.Business.FuelTankStockMl > 0 || P.Business.LoopsCompleted >= Def.RequiredLoops))
				{
					return true;
				}
			}
			return false;
		case ECountyCampaignDomain::Landlord:
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == ECountyBusinessType::Landlord &&
					(P.Business.bPropertyLeased || P.Business.RentPeriodsCollected >= 1 || P.Business.LoopsCompleted >= Def.RequiredLoops))
				{
					return true;
				}
			}
			return false;
		case ECountyCampaignDomain::RealEstate:
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == ECountyBusinessType::RealEstateBrokerage &&
					(P.Business.bListedForSale || P.Business.LoopsCompleted >= Def.RequiredLoops))
				{
					return true;
				}
			}
			return false;
		case ECountyCampaignDomain::Contractor:
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == ECountyBusinessType::ContractorBuilder &&
					(P.Business.bContractorInspectionPassed || P.Business.ContractorMilestonesDone >= 1 || P.Business.LoopsCompleted >= Def.RequiredLoops))
				{
					return true;
				}
			}
			return false;
		case ECountyCampaignDomain::Clinic:
			for (const FCountyPlotState& P : Biz->GetPlots())
			{
				if (P.bOwned && P.Business.BusinessType == ECountyBusinessType::DoctorsOffice &&
					P.Business.ClinicVisitsCompleted >= Def.RequiredLoops)
				{
					return true;
				}
			}
			return false;
		case ECountyCampaignDomain::RepairShop:
			return Biz->GetRepairTickets().Num() >= 1;
		case ECountyCampaignDomain::WarehouseFreight:
			return Biz->GetWarehouseBins().Num() >= 1 || Biz->GetTransactionLog().ContainsByPredicate(
				[](const FString& Line) { return Line.Contains(TEXT("Delivered supplies")); });
		case ECountyCampaignDomain::BankLoan:
			return Biz->GetActiveLoans().Num() >= 1;
		case ECountyCampaignDomain::AgencyPolice:
			return Biz->GetAgencyCases().ContainsByPredicate([](const FCountyAgencyCaseView& C) { return C.AgencyName == TEXT("Police"); });
		case ECountyCampaignDomain::AgencyFBI:
			return Biz->GetAgencyCases().ContainsByPredicate([](const FCountyAgencyCaseView& C) { return C.AgencyName == TEXT("FBI"); });
		case ECountyCampaignDomain::AgencyIRS:
			return Biz->GetAgencyCases().ContainsByPredicate([](const FCountyAgencyCaseView& C) { return C.AgencyName == TEXT("IRS"); });
		case ECountyCampaignDomain::ScenarioCrisis:
		case ECountyCampaignDomain::ScenarioTheft:
			return Biz->GetWorldPolicy().bAllowOptInScenarios && OwnsAnyPlot();
		case ECountyCampaignDomain::RestrictedBotanical:
			return Biz->GetWorldPolicy().bBotanicalLicensed && HasBusinessLoops(ECountyBusinessType::BotanicalCoop, Def.RequiredLoops);
		case ECountyCampaignDomain::RestrictedLab:
			return Biz->GetWorldPolicy().bAllowRestrictedLab && HasBusinessLoops(ECountyBusinessType::SynthesisLab, Def.RequiredLoops);
		case ECountyCampaignDomain::CivicPolicy:
			return OwnsAnyPlot();
		default:
			return false;
		}
	}
}

void UCountyQuestSubsystem::LoadCampaignCatalog()
{
	if (bCampaignCatalogLoaded)
	{
		return;
	}
	bCampaignCatalogLoaded = true;
	CampaignCatalog = LoadObject<UCountyCampaignCatalog>(nullptr,
		TEXT("/Game/County/Quests/DA_CountyCampaignCatalog.DA_CountyCampaignCatalog"), nullptr, LOAD_NoWarn);
	if (CampaignCatalog)
	{
		const TArray<FText> Errors = CampaignCatalog->Validate();
		for (const FText& Error : Errors)
		{
			UE_LOG(LogTemp, Error, TEXT("County campaign catalog: %s"), *Error.ToString());
		}
		if (!Errors.IsEmpty())
		{
			CampaignCatalog = nullptr;
		}
	}
}

const TArray<FCountyCampaignChapterDef>& UCountyQuestSubsystem::GetCampaignChapters() const
{
	return CampaignCatalog ? CampaignCatalog->Chapters : GetCountyCampaignChapters();
}

TArray<FCountyCampaignEntry> UCountyQuestSubsystem::GetCampaignEntries() const
{
	const UCountyConstructionSubsystem* Biz = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
	const TArray<FCountyCampaignChapterDef>& AllChapters = GetCampaignChapters();

	TArray<FName> CampaignOrder;
	TMap<FName, TArray<const FCountyCampaignChapterDef*>> Grouped;
	for (const FCountyCampaignChapterDef& Ch : AllChapters)
	{
		if (!Grouped.Contains(Ch.CampaignId))
		{
			CampaignOrder.Add(Ch.CampaignId);
		}
		Grouped.FindOrAdd(Ch.CampaignId).Add(&Ch);
	}

	TArray<FCountyCampaignEntry> Out;
	for (const FName Cid : CampaignOrder)
	{
		const TArray<const FCountyCampaignChapterDef*>& List = Grouped[Cid];
		const int32 Step = FMath::Clamp(CampaignProgress.FindRef(Cid), 0, List.Num());
		const bool bDone = (Step >= List.Num());
		const FCountyCampaignChapterDef* Active = List[FMath::Min(Step, List.Num() - 1)];

		FCountyCampaignEntry Entry;
		Entry.CampaignId = Cid;
		Entry.ActiveChapterId = Active->ChapterId;
		Entry.CampaignTitle = Active->CampaignTitle;
		Entry.ChapterTitle = Active->ChapterTitle;
		Entry.ContactName = Active->ContactName;
		Entry.Location = Active->Location;
		Entry.Objective = Active->Objective;
		Entry.ChoiceA = Active->ChoiceA;
		Entry.ChoiceB = Active->ChoiceB;
		Entry.ConsequenceSummary = Active->ConsequenceSummary;
		Entry.Dialogue = Active->Dialogue;
		Entry.ChapterIndex = FMath::Min(Step + 1, List.Num());
		Entry.TotalChapters = List.Num();
		Entry.SelectedChoice = CampaignChoices.FindRef(Active->ChapterId);
		Entry.bCompleted = bDone;
		Entry.bDomainReady = !bDone && IsCampaignChapterReady(Biz, *Active);
		for (int32 ChapterIndex = 0; ChapterIndex < List.Num(); ++ChapterIndex)
		{
			const FCountyCampaignChapterDef& Chapter = *List[ChapterIndex];
			FCountyCampaignChapterEntry ChapterEntry;
			ChapterEntry.ChapterId = Chapter.ChapterId;
			ChapterEntry.ChapterTitle = Chapter.ChapterTitle;
			ChapterEntry.ContactName = Chapter.ContactName;
			ChapterEntry.Objective = Chapter.Objective;
			ChapterEntry.Dialogue = Chapter.Dialogue;
			ChapterEntry.ChapterIndex = ChapterIndex + 1;
			ChapterEntry.bUnlocked = ChapterIndex <= Step;
			ChapterEntry.bCurrent = !bDone && ChapterIndex == Step;
			ChapterEntry.bCompleted = ChapterIndex < Step;
			ChapterEntry.bDomainReady = ChapterEntry.bCurrent && IsCampaignChapterReady(Biz, Chapter);
			Entry.Chapters.Add(MoveTemp(ChapterEntry));
		}
		Out.Add(Entry);
	}
	return Out;
}

bool UCountyQuestSubsystem::PlayCampaignDialogue(const FName CampaignId, const FName ExpectedChapterId,
	APlayerController* Player)
{
	if (!Player || !Player->HasAuthority() || !GetWorld() || GetWorld()->GetNetMode() == NM_Client
		|| CanSkipDialogue(Player) || ExpectedChapterId.IsNone())
	{
		return false;
	}
	APawn* Pawn = Player->GetPawn();
	if (!Pawn || Pawn->GetController() != Player)
	{
		return false;
	}

	for (const FCountyCampaignChapterDef& Chapter : GetCampaignChapters())
	{
		if (Chapter.CampaignId == CampaignId && Chapter.ChapterId == ExpectedChapterId && !Chapter.Dialogue.IsEmpty())
		{
			PendingDialogue = Chapter.Dialogue;
			DialoguePawn = Pawn;
			ContinueDialogue();
			return true;
		}
	}
	return false;
}

bool UCountyQuestSubsystem::TryAdvanceCampaign(const FName CampaignId, const FName ExpectedChapterId, const int32 ChoiceIndex)
{
	if (ExpectedChapterId.IsNone() || (ChoiceIndex != 1 && ChoiceIndex != 2)
		|| !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return false;
	}
	const TArray<FCountyCampaignChapterDef>& AllChapters = GetCampaignChapters();
	TArray<const FCountyCampaignChapterDef*> List;
	for (const FCountyCampaignChapterDef& Ch : AllChapters)
	{
		if (Ch.CampaignId == CampaignId) List.Add(&Ch);
	}
	if (List.IsEmpty()) return false;

	const int32 Step = CampaignProgress.FindRef(CampaignId);
	if (!List.IsValidIndex(Step)) return false;

	const FCountyCampaignChapterDef* Active = List[Step];
	if (Active->ChapterId != ExpectedChapterId || CampaignChoices.Contains(ExpectedChapterId))
	{
		return false;
	}
	const UCountyConstructionSubsystem* Biz = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>();
	if (!IsCampaignChapterReady(Biz, *Active))
	{
		return false;
	}
	CampaignChoices.Add(Active->ChapterId, ChoiceIndex);
	CampaignProgress.Add(CampaignId, Step + 1);
	ConversationLog.Add(FString::Printf(TEXT("%s (%s): Chose [%s] -> %s"),
		*Active->ContactName, *Active->ChapterTitle,
		ChoiceIndex == 1 ? *Active->ChoiceA : *Active->ChoiceB,
		*Active->ConsequenceSummary));
	++Revision;
	RequestMissionCheckpoint(GetWorld());
	return true;
}

void UCountyQuestSubsystem::ExportPersistenceState(int32& OutMainStep, int32& OutUnderworldStep, FName& OutTracked,
	TMap<FName, int32>& OutSideProgress, TMap<FName, int32>& OutCampaignProgress,
	TMap<FName, int32>& OutCampaignChoices) const
{
	OutMainStep = MainStep;
	OutUnderworldStep = UnderworldStep;
	OutTracked = Tracked;
	OutSideProgress = SideProgress;
	OutCampaignProgress = CampaignProgress;
	OutCampaignChoices = CampaignChoices;
}

void UCountyQuestSubsystem::ImportPersistenceState(const int32 InMainStep, const int32 InUnderworldStep, const FName InTracked,
	const TMap<FName, int32>& InSideProgress, const TMap<FName, int32>& InCampaignProgress,
	const TMap<FName, int32>& InCampaignChoices)
{
	MainStep = InMainStep;
	UnderworldStep = InUnderworldStep;
	Tracked = InTracked;
	SideProgress = InSideProgress;
	CampaignProgress = InCampaignProgress;
	CampaignChoices = InCampaignChoices;
	++Revision;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyQuestStoryTest, "County.Quests.StoryContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyQuestStoryTest::RunTest(const FString& Parameters)
{
	UCountyQuestCatalog* TestCatalog = NewObject<UCountyQuestCatalog>();
	TestCatalog->Dealership = DefaultDealership;
	TestCatalog->Underworld = DefaultUnderworld;
	TestCatalog->SideStories = DefaultSideStories;
	const TSet<FName> Contacts = UCountyQuestSubsystem::GetSandboxContactIds();
	TestTrue(TEXT("Sandbox content validates"), TestCatalog->Validate(Contacts).IsEmpty());
	TestEqual(TEXT("The dealership finale leads to Town Hall"), DefaultDealership.Last().Speaker, FName(TEXT("mayor")));

	TestCatalog->SideStories[0].Id = DefaultDealership[0].Id;
	TestFalse(TEXT("Duplicate ID across campaigns fails"), TestCatalog->Validate(Contacts).IsEmpty());
	TestCatalog->SideStories = DefaultSideStories;
	TestCatalog->Dealership[0].Speaker = TEXT("missing_contact");
	TestFalse(TEXT("Unknown contacts fail"), TestCatalog->Validate(Contacts).IsEmpty());
	return true;
}
#endif
