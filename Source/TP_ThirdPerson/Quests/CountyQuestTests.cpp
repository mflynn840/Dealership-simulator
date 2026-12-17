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
#include "Quests/CountyQuestContact.h"
#include "Quests/CountyQuestSubsystem.h"
#include "UObject/Package.h"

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
	}

	if (TestNotNull(TEXT("Quest subsystem"), Quests) && TestNotNull(TEXT("Business subsystem"), Business)
		&& TestNotNull(TEXT("Player controller"), Player) && TestNotNull(TEXT("Player pawn"), Pawn)
		&& TestNotNull(TEXT("Clerk contact"), Clerk) && TestNotNull(TEXT("Mara contact"), Mara))
	{
		Player->Possess(Pawn);
		auto Interact = [Pawn](ACountyQuestContact& Contact)
		{
			Pawn->SetActorLocation(Contact.GetActorLocation() + FVector(150, 0, 0));
			return ICountyInteractable::Execute_Interact(&Contact, Pawn);
		};
		TestEqual(TEXT("First quest is tracked on arrival"), Quests->GetTracked(), FName(TEXT("first-key")));
		Pawn->SetActorLocation(Clerk->GetActorLocation() + FVector(1000, 0, 0));
		TestFalse(TEXT("Remote contact interaction is rejected"), ICountyInteractable::Execute_Interact(Clerk, Pawn));

		TestTrue(TEXT("The clerk advances the first quest"), Interact(*Clerk));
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
	}

	World->EndPlay(EEndPlayReason::Quit);
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	World->RemoveFromRoot();
	return true;
}
#endif
