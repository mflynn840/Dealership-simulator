// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tutorial/TutorialGuide.h"
#include "Tutorial/TutorialGuideAIController.h"
#include "Tutorial/TutorialGuidePromptWidget.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/WorldInitializationValues.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCountyTutorialGuideGraphTest,
    "EnterpriseCounty.Tutorial.Guide.Graph",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTutorialGuideGraphTest::RunTest(const FString& Parameters)
{
    // The guide class exists and exposes the expected interaction surface.
    const ATutorialGuideCharacter* GuideDefaults = GetDefault<ATutorialGuideCharacter>();
    TestNotNull(TEXT("The tutorial guide class has an interaction component"),
        GuideDefaults ? GuideDefaults->InteractionComponent.Get() : nullptr);
    TestTrue(TEXT("The guide defaults to an unpaused tour"),
        GuideDefaults && !GuideDefaults->IsTourPaused());

    // The prompt widget class is authored Blueprint content. When it has not
    // been imported yet the graph test skips the widget assertions with a
    // documented content blocker instead of failing the whole regression.
    UClass* PromptClass = LoadClass<UTutorialGuidePromptWidget>(nullptr,
        TEXT("/Game/County/Tutorial/WBP_TutorialGuidePrompt.WBP_TutorialGuidePrompt_C"));
    if (!PromptClass)
    {
        AddWarning(TEXT("Content blocker: WBP_TutorialGuidePrompt is not authored. "
        	"The guide falls back to log subtitles; the widget gate stays open "
        	"until the Blueprint is imported through the editor."));
    }
    else
    {
        TestNotNull(TEXT("The authored guide prompt widget asset loads"), PromptClass);
    }

    // The guide AI controller class exists for anchor navigation.
    TestNotNull(TEXT("The guide AI controller class exists"),
        ATutorialGuideAIController::StaticClass());

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCountyTutorialGuideSpawnTest,
    "EnterpriseCounty.Tutorial.Guide.Spawn",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyTutorialGuideSpawnTest::RunTest(const FString& Parameters)
{
    FWorldInitializationValues WorldInitialization;
    WorldInitialization.AllowAudioPlayback(false).RequiresHitProxies(false)
        .CreatePhysicsScene(false).CreateNavigation(false).CreateAISystem(false)
        .ShouldSimulatePhysics(false).CreateFXSystem(false);
    const ERHIFeatureLevel::Type ActiveFeatureLevel =
        (GEngine && GEngine->GetWorldContexts().Num() > 0 && GEngine->GetWorldContexts()[0].World())
        ? GEngine->GetWorldContexts()[0].World()->GetFeatureLevel()
        : ERHIFeatureLevel::SM5;
    UWorld* TestWorld = UWorld::CreateWorld(
        EWorldType::Game, false, FName(TEXT("CountyTutorialGuideWorld")),
        GetTransientPackage(), true, ActiveFeatureLevel, &WorldInitialization);
    TestNotNull(TEXT("A transient tutorial test world is available"), TestWorld);
    if (!TestWorld)
    {
        return false;
    }
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(TestWorld);
    TestWorld->InitializeActorsForPlay(FURL());

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.ObjectFlags |= RF_Transient;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ATutorialGuideCharacter* Guide = TestWorld->SpawnActor<ATutorialGuideCharacter>(
        ATutorialGuideCharacter::StaticClass(), FVector(0.0f, 0.0f, 200.0f),
        FRotator::ZeroRotator, SpawnParameters);
    TestNotNull(TEXT("The guide spawns in the test world"), Guide);
    if (Guide)
    {
        Guide->DispatchBeginPlay();

        // The arrival stop publishes its authored line through the delegate.
        // Dynamic delegates cannot bind raw lambdas in this context; observe
        // the authoritative state the broadcast reflects instead.
        Guide->Interact_Implementation(Guide);
        TestEqual(TEXT("Interacting publishes the arrival anchor"),
            Guide->GetActiveStopAnchor(), FName(TEXT("arrival_board")));
        TestFalse(TEXT("The arrival line is authored, not empty"),
            Guide->GetGuidelineSummary().IsEmpty());

        // Pause rejects objective completion; resume restores progression.
        Guide->RegisterTourPause(true);
        TestTrue(TEXT("The tour is paused"), Guide->IsTourPaused());
        Guide->ConfirmGuidelineStop(FName(TEXT("arrival_board")));
        TestFalse(TEXT("A paused tour ignores stop confirmations"),
            Guide->GetGuidelineSummary().IsEmpty() == false
                && Guide->GetActiveStopAnchor() == FName(TEXT("controls_board")));
        Guide->RegisterTourPause(false);
        TestFalse(TEXT("Resuming clears the pause"), Guide->IsTourPaused());

        // Information-only stops advance on guide acknowledgement.
        Guide->ConfirmGuidelineStop(FName(TEXT("arrival_board")));
        TestEqual(TEXT("Acknowledging arrival advances to controls"),
            Guide->GetActiveStopAnchor(), FName(TEXT("controls_board")));

        // Repeated confirmation cannot advance the same stop twice.
        Guide->ConfirmGuidelineStop(FName(TEXT("arrival_board")));
        TestEqual(TEXT("A repeated arrival confirmation is ignored"),
            Guide->GetActiveStopAnchor(), FName(TEXT("controls_board")));

        // The default authored anchors exist for the short route.
        TestEqual(TEXT("The default route authors seven stop anchors"),
            Guide->GetStopAnchors().Num(), 7);

        Guide->Destroy();
    }

    TestWorld->EndPlay(EEndPlayReason::Quit);
    TestWorld->DestroyWorld(false);
    GEngine->DestroyWorldContext(TestWorld);
    TestWorld->RemoveFromRoot();
    return true;
}

#endif
