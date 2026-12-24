#include "Quests/CountyQuestCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Construction/CountyConstructionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "Quests/CountyCampaignCatalog.h"
#include "Quests/CountyQuestContact.h"
#include "Quests/CountyQuestSubsystem.h"
#include "Sound/SoundWave.h"
#include "UObject/Package.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyCampaignVoiceCatalogTest, "County.Quests.CampaignVoiceCatalog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyCampaignVoiceCatalogTest::RunTest(const FString& Parameters)
{
	const UCountyCampaignCatalog* Campaigns = LoadObject<UCountyCampaignCatalog>(nullptr,
		TEXT("/Game/County/Quests/DA_CountyCampaignCatalog.DA_CountyCampaignCatalog"));
	if (!TestNotNull(TEXT("Generated campaign catalog is available"), Campaigns))
	{
		return false;
	}
	const TArray<FText> Errors = Campaigns->Validate();
	TestTrue(TEXT("Campaign catalog validates"), Errors.IsEmpty());
	TestEqual(TEXT("All authored campaign chapters are cataloged"), Campaigns->Chapters.Num(), 81);
	TSet<FString> CampaignVoicePaths;

	TMap<FName, int32> ChapterCounts;
	int32 CampaignVoiceCount = 0;
	for (const FCountyCampaignChapterDef& Chapter : Campaigns->Chapters)
	{
		ChapterCounts.FindOrAdd(Chapter.CampaignId)++;
		TestEqual(FString::Printf(TEXT("%s has four scripted lines"), *Chapter.ChapterId.ToString()), Chapter.Dialogue.Num(), 4);
		for (const FCountyQuestLine& Line : Chapter.Dialogue)
		{
			const FString AssetName = TEXT("VO_") + Line.VoiceId.ToString().ToLower().Replace(TEXT("-"), TEXT("_"));
			const FString Path = FString::Printf(TEXT("/Game/County/Audio/QuestVoice/%s.%s"), *AssetName, *AssetName);
			CampaignVoicePaths.Add(Path);
			TestNotNull(FString::Printf(TEXT("Campaign voice %s resolves"), *Line.VoiceId.ToString()),
				LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn));
			++CampaignVoiceCount;
		}
	}
	TestEqual(TEXT("All 27 campaigns have chapter records"), ChapterCounts.Num(), 27);
	for (const TPair<FName, int32>& Pair : ChapterCounts)
	{
		TestEqual(FString::Printf(TEXT("%s contains three chapters"), *Pair.Key.ToString()), Pair.Value, 3);
	}
	TestEqual(TEXT("All 324 campaign recordings resolve"), CampaignVoiceCount, 324);
	TestEqual(TEXT("Campaigns reference 324 unique voice assets"), CampaignVoicePaths.Num(), 324);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyQuestTranscriptVoiceTest, "County.Quests.FullTranscriptVoiceAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyQuestTranscriptVoiceTest::RunTest(const FString& Parameters)
{
	const UCountyQuestCatalog* Catalog = LoadObject<UCountyQuestCatalog>(nullptr,
		TEXT("/Game/County/Quests/DA_CountyQuestCatalog.DA_CountyQuestCatalog"));
	if (!TestNotNull(TEXT("Full transcript catalog is available"), Catalog))
	{
		return false;
	}
	TestTrue(TEXT("Full transcript catalog validates"),
		Catalog->Validate(UCountyQuestSubsystem::GetSandboxContactIds()).IsEmpty());
	TestEqual(TEXT("Dealership main story chapters are present"), Catalog->Dealership.Num(), 26);
	TestEqual(TEXT("Underworld chapters are present"), Catalog->Underworld.Num(), 5);
	TestEqual(TEXT("Side stories are present"), Catalog->SideStories.Num(), 10);

	TSet<FString> VoicePaths;
	int32 LineCount = 0;
	auto CheckVoice = [this, &VoicePaths, &LineCount](const FName VoiceId)
	{
		const FString AssetName = TEXT("VO_") + VoiceId.ToString().ToLower().Replace(TEXT("-"), TEXT("_"));
		const FString Path = FString::Printf(TEXT("/Game/County/Audio/QuestVoice/%s.%s"), *AssetName, *AssetName);
		VoicePaths.Add(Path);
		TestNotNull(FString::Printf(TEXT("Transcript voice %s resolves"), *VoiceId.ToString()),
			LoadObject<USoundWave>(nullptr, *Path, nullptr, LOAD_NoWarn));
		++LineCount;
	};
	for (const FCountyQuestChapter& Chapter : Catalog->Dealership)
	{
		TestEqual(FString::Printf(TEXT("%s has four follow-up lines"), *Chapter.Id.ToString()), Chapter.FollowUp.Num(), 4);
		CheckVoice(Chapter.Id);
		for (const FCountyQuestLine& Line : Chapter.FollowUp) CheckVoice(Line.VoiceId);
	}
	for (const FCountyQuestChapter& Chapter : Catalog->Underworld)
	{
		TestEqual(FString::Printf(TEXT("%s has four follow-up lines"), *Chapter.Id.ToString()), Chapter.FollowUp.Num(), 4);
		CheckVoice(Chapter.Id);
		for (const FCountyQuestLine& Line : Chapter.FollowUp) CheckVoice(Line.VoiceId);
	}
	for (const FCountySideQuest& Side : Catalog->SideStories)
	{
		const TArray<FCountyQuestLine>* FollowUps[] = {&Side.StartFollowUp, &Side.MiddleFollowUp, &Side.EndFollowUp};
		for (int32 Stage = 0; Stage < 3; ++Stage)
		{
			TestEqual(FString::Printf(TEXT("%s stage %d has two follow-up lines"), *Side.Id.ToString(), Stage + 1),
				FollowUps[Stage]->Num(), 2);
			CheckVoice(FName(FString::Printf(TEXT("%s_%d"), *Side.Id.ToString(), Stage)));
			for (const FCountyQuestLine& Line : *FollowUps[Stage]) CheckVoice(Line.VoiceId);
		}
	}
	TestEqual(TEXT("Every existing story and side quest dialogue line is cataloged"), LineCount, 245);
	TestEqual(TEXT("Every existing story and side quest line has a unique voice asset"), VoicePaths.Num(), 245);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyQuestSandboxTest, "County.Quests.SandboxProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyQuestSandboxTest::RunTest(const FString& Parameters)
{
	const UCountyQuestCatalog* Catalog = LoadObject<UCountyQuestCatalog>(nullptr,
		TEXT("/Game/County/Quests/DA_CountyQuestCatalog.DA_CountyQuestCatalog"));
	if (!TestNotNull(TEXT("Generated catalog is available on disk"), Catalog))
	{
		return false;
	}
	TestTrue(TEXT("Generated catalog validates"), Catalog->Validate(UCountyQuestSubsystem::GetSandboxContactIds()).IsEmpty());

	FWorldInitializationValues Settings;
	Settings.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).CreateFXSystem(false);
	UPackage* Package = CreatePackage(TEXT("/Temp/Lvl_CountyDrivingSandbox_QuestTest"));
	const FName WorldName = MakeUniqueObjectName(Package, UWorld::StaticClass(), TEXT("CountyQuestTestWorld"));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, WorldName,
		Package, true, ERHIFeatureLevel::SM5, &Settings);
	if (!TestNotNull(TEXT("Standalone quest test world"), World))
	{
		return false;
	}

	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	World->GetWorldSettings()->NotifyBeginPlay();

	UCountyQuestSubsystem* Quests = World->GetSubsystem<UCountyQuestSubsystem>();
	UCountyConstructionSubsystem* Business = World->GetSubsystem<UCountyConstructionSubsystem>();
	APlayerController* Player = World->SpawnActor<APlayerController>();
	ACharacter* Pawn = World->SpawnActor<ACharacter>();
	ACountyQuestContact* Clerk = nullptr;
	ACountyQuestContact* Mara = nullptr;
	ACountyQuestContact* Mayor = nullptr;
	for (TActorIterator<ACountyQuestContact> It(World); It; ++It)
	{
		if (It->GetContactId() == TEXT("clerk"))
		{
			Clerk = *It;
		}
		else if (It->GetContactId() == TEXT("mara"))
		{
			Mara = *It;
		}
		else if (It->GetContactId() == TEXT("mayor"))
		{
			Mayor = *It;
		}
	}

	if (TestNotNull(TEXT("Quest subsystem"), Quests) && TestNotNull(TEXT("Business subsystem"), Business)
		&& TestNotNull(TEXT("Player controller"), Player) && TestNotNull(TEXT("Player pawn"), Pawn)
		&& TestNotNull(TEXT("Clerk contact"), Clerk) && TestNotNull(TEXT("Mara contact"), Mara))
	{
		Player->Possess(Pawn);
		const TArray<FCountyCampaignEntry> CampaignEntries = Quests->GetCampaignEntries();
		TestEqual(TEXT("Phone mission list contains all 27 campaigns"), CampaignEntries.Num(), 27);
		int32 ChapterCount = 0;
		const FCountyCampaignChapterEntry* FirstChapter = nullptr;
		const FCountyCampaignEntry* FirstCampaign = CampaignEntries.IsEmpty() ? nullptr : &CampaignEntries[0];
		for (const FCountyCampaignEntry& Campaign : CampaignEntries)
		{
			TestEqual(FString::Printf(TEXT("%s exposes all three chapters"), *Campaign.CampaignId.ToString()), Campaign.Chapters.Num(), 3);
			for (const FCountyCampaignChapterEntry& Chapter : Campaign.Chapters)
			{
				++ChapterCount;
				TestEqual(FString::Printf(TEXT("%s has its dialogue in the phone mission list"), *Chapter.ChapterId.ToString()),
					Chapter.Dialogue.Num(), 4);
				if (!FirstChapter)
				{
					FirstChapter = &Chapter;
				}
			}
		}
		TestEqual(TEXT("Phone mission list exposes all 81 campaign chapters"), ChapterCount, 81);
		if (FirstCampaign && FirstChapter)
		{
			TestTrue(TEXT("Phone can start a recorded campaign conversation"),
				Quests->PlayCampaignDialogue(FirstCampaign->CampaignId, FirstChapter->ChapterId, Player));
			TestTrue(TEXT("Campaign conversation can be skipped from the phone"), Quests->CanSkipDialogue(Player));
			TestTrue(TEXT("First campaign line appears as an in-game subtitle"),
				Quests->GetSubtitle().Contains(FirstChapter->Dialogue[0].Text));
			Quests->SkipDialogue(Player);
		}
		else
		{
			AddError(TEXT("Campaign catalog has no chapter available for playback verification."));
		}
		auto Interact = [Pawn](ACountyQuestContact& Contact)
		{
			Pawn->SetActorLocation(Contact.GetActorLocation() + FVector(150, 0, 0));
			return ICountyInteractable::Execute_Interact(&Contact, Pawn);
		};
		TestEqual(TEXT("First quest is tracked on arrival"), Quests->GetTracked(), FName(TEXT("first-key")));
		Pawn->SetActorLocation(Clerk->GetActorLocation() + FVector(1000, 0, 0));
		TestFalse(TEXT("Remote contact interaction is rejected"), ICountyInteractable::Execute_Interact(Clerk, Pawn));

		TestTrue(TEXT("The clerk advances the first quest"), Interact(*Clerk));
		TestTrue(TEXT("First mission opens with its recorded subtitle"),
			Quests->GetSubtitle().Contains(Catalog->Dealership[0].Line));
		TestEqual(TEXT("The next chapter becomes tracked"), Quests->GetTracked(), FName(TEXT("empty-lot")));
		TestTrue(TEXT("An interaction during dialogue is consumed"), Interact(*Mara));
		TestEqual(TEXT("Dialogue cannot advance the next chapter early"), Quests->GetTracked(), FName(TEXT("empty-lot")));

		Quests->SkipDialogue(Player);
		TestTrue(TEXT("Mara advances the empty-lot chapter"), Interact(*Mara));
		Quests->SkipDialogue(Player);
		TestTrue(TEXT("Mara supplies the purchase reminder"), Interact(*Mara));
		TestEqual(TEXT("The purchase chapter requires actual plot ownership"), Quests->GetTracked(), FName(TEXT("purchase")));
		Quests->SkipDialogue(Player);
		TestTrue(TEXT("The business owner records the plot purchase"),
			Business->PurchasePlotAsBusiness(TEXT("Plot_MainStreetShop"), ECountyBusinessType::CarDealership));
		TestTrue(TEXT("Mara acknowledges ownership"), Interact(*Mara));
		TestEqual(TEXT("The chain advances to wholesale"), Quests->GetTracked(), FName(TEXT("wholesale")));

		if (TestNotNull(TEXT("Town Hall mayor contact"), Mayor))
		{
			Quests->SkipDialogue(Player);
			Quests->ImportPersistenceState(0, 0, TEXT("first-key"), {}, {}, {});
			Quests->StartMentorHandoff();
			TestTrue(TEXT("New startup awaits the taxi"), Quests->IsAwaitingIntroTaxi());
			TestTrue(TEXT("The legacy dealership objective waits for its call"), Quests->GetTrackedObjective().IsEmpty());
			TestFalse(TEXT("Answering before Town Hall is rejected"), Quests->AnswerMentorCall(Player));
			Quests->NotifyIntroTaxiArrival();
			TestTrue(TEXT("Taxi arrival requires the mayor greeting"), Quests->IsAwaitingMayorGreeting());
			Pawn->SetActorLocation(Mayor->GetActorLocation() + FVector(1000, 0, 0));
			TestFalse(TEXT("Remote mayor interaction is rejected"), ICountyInteractable::Execute_Interact(Mayor, Pawn));
			TestTrue(TEXT("A local greeting queues the phone call"), Interact(*Mayor));
			TestEqual(TEXT("The queued call has persistent startup state"), Quests->CaptureStartupMentorStage(), static_cast<uint8>(3));
			TestFalse(TEXT("The phone waits until the mayor has finished"), Quests->HasIncomingMentorCall(Player));
			Quests->SkipDialogue(Player);
			TestTrue(TEXT("The phone now exposes Mara's incoming call"), Quests->HasIncomingMentorCall(Player));
			TestTrue(TEXT("Answering the call activates Mara's first objective"), Quests->AnswerMentorCall(Player));
			TestEqual(TEXT("Mara's existing main story chapter is tracked"), Quests->GetTracked(), FName(TEXT("empty-lot")));
			TestFalse(TEXT("Answering twice cannot advance the mission again"), Quests->AnswerMentorCall(Player));
			const uint8 AcceptedStage = Quests->CaptureStartupMentorStage();
			Quests->RestoreStartupMentorStage(AcceptedStage);
			TestFalse(TEXT("Restoring an accepted call does not ring again"), Quests->HasIncomingMentorCall(Player));
			TestEqual(TEXT("Restoring the call state preserves the mission"), Quests->GetTracked(), FName(TEXT("empty-lot")));
		}
	}

	World->EndPlay(EEndPlayReason::Quit);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	World->RemoveFromRoot();
	return true;
}
#endif
