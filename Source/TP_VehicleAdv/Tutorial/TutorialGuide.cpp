// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tutorial/TutorialGuide.h"
#include "Tutorial/TutorialGuideAIController.h"
#include "Tutorial/TutorialGuidePromptWidget.h"
#include "Combat/CountyInteractionComponent.h"
#include "TP_VehicleAdv.h"

#include <cstdint>
#include <algorithm>
#include <cstddef>
#include <iterator>

#include "Blueprint/UserWidget.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"

ATutorialGuideCharacter::ATutorialGuideCharacter()
{
    PrimaryActorTick.bCanEverTick = false;

    InteractionComponent = CreateDefaultSubobject<UCountyInteractionComponent>(TEXT("GuideInteraction"));

    // The guide uses the standard Quinn mannequin skeleton shared by the
    // project's retargeters; appearance is configured through Blueprint.
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    bUseControllerRotationYaw = false;
}

void ATutorialGuideCharacter::BeginPlay()
{
    Super::BeginPlay();

    GuideController = Cast<ATutorialGuideAIController>(GetController());
    if (!GuideController)
    {
        GuideController = GetWorld()->SpawnActor<ATutorialGuideAIController>(
            ATutorialGuideAIController::StaticClass(), GetActorTransform());
        GuideController->Possess(this);
    }

    if (PromptWidgetClass && !PromptWidget && GetNetMode() != NM_DedicatedServer)
    {
        PromptWidget = CreateWidget<UTutorialGuidePromptWidget>(
            GetWorld()->GetFirstPlayerController(), PromptWidgetClass);
        if (PromptWidget)
        {
            PromptWidget->AddToViewport();
        }
    }
    else
    {
        UE_LOG(LogTP_VehicleAdv, Log, TEXT("Tutorial guide active; widget asset not authored yet, using log subtitles."));
    }

    // Author the default short-route anchors when the Blueprint supplies none.
    if (StopAnchors.Num() == 0)
    {
        StopAnchors = {
            FName(TEXT("arrival_board")),
            FName(TEXT("controls_board")),
            FName(TEXT("town_hall_entrance")),
            FName(TEXT("training_vehicle")),
            FName(TEXT("shop_counter")),
            FName(TEXT("employment_board")),
            FName(TEXT("civic_view")),
        };
    }

    TourController = MakeUnique<county::sim::TutorialTourController>(
        county::sim::TutorialRoute::short_route());

    PublishStopLine(0);
}

void ATutorialGuideCharacter::ConfirmGuidelineStop(FName StopAnchor)
{
    if (!TourController || bTourPaused) return;

    const int32 StopIndex = StopAnchors.IndexOfByKey(StopAnchor);
    const auto& RouteStops = TourController->route().stops();
    if (StopIndex == INDEX_NONE || RouteStops.empty() ||
        static_cast<size_t>(StopIndex) >= RouteStops.size()) return;

    // Anchor order follows the selected route; enum IDs stay stable even when
    // the extended route inserts a stop between existing short-route stops.
    const county::sim::TutorialStopId Stop = RouteStops[static_cast<size_t>(StopIndex)].stop;

    const auto Definition = TourController->route().find(Stop);
    if (!Definition) return;

    // Information-only stops complete on the guide acknowledgement;
    // interactive stops wait for authoritative objective evidence and only
    // confirm the arrival part here.
    if (!Definition->interactive)
    {
        // Deterministic per-stop evidence id for guide-acknowledged stops.
        // Real multiplayer replaces this with the server-verified event id.
        constexpr county::sim::EntityId::Bytes EvidenceBytes = {
            0xE5, 0x1D, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00,
            0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        const county::sim::EntityId EvidenceId(EvidenceBytes);
        if (TourController->complete_stop(Stop, EvidenceId, 1))
        {
            AdvanceToStop(StopIndex + 1);
        }
    }
    else
    {
        PublishStopLine(StopIndex);
    }
}

void ATutorialGuideCharacter::RegisterTourPause(bool bPauseRequested)
{
    if (bTourPaused == bPauseRequested) return;
    bTourPaused = bPauseRequested;
    if (TourController)
    {
        TourController->register_tour_pause(bPauseRequested);
    }
    if (PromptWidget)
    {
        PromptWidget->ShowPausedNotice(bTourPaused);
    }
    OnTourPaused.Broadcast(bTourPaused);
}

FText ATutorialGuideCharacter::GetGuidelineSummary() const
{
    if (!TourController) return FText::GetEmpty();
    return FText::FromString(UTF8_TO_TCHAR(TourController->guideline_summary().c_str()));
}

FName ATutorialGuideCharacter::GetActiveStopAnchor() const
{
    if (!TourController) return FName();
    const auto& RouteStops = TourController->route().stops();
    const auto It = std::find_if(RouteStops.begin(), RouteStops.end(), [this](const auto& Stop)
    {
        return Stop.stop == TourController->active_stop();
    });
    if (It == RouteStops.end()) return FName();
    const int32 ActiveIndex = static_cast<int32>(std::distance(RouteStops.begin(), It));
    return StopAnchors.IsValidIndex(ActiveIndex) ? StopAnchors[ActiveIndex] : FName();
}

FText ATutorialGuideCharacter::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
    return NSLOCTEXT("TutorialGuide", "TalkPrompt", "Talk to Alex");
}

bool ATutorialGuideCharacter::Interact_Implementation(AActor* Interactor)
{
    if (!TourController) return false;
    const county::sim::TutorialStopId Active = TourController->active_stop();

    const auto& RouteStops = TourController->route().stops();
    const auto It = std::find_if(RouteStops.begin(), RouteStops.end(), [Active](const auto& Stop)
    {
        return Stop.stop == Active;
    });
    if (It == RouteStops.end()) return false;
    const int32 ActiveIndex = static_cast<int32>(std::distance(RouteStops.begin(), It));
    if (!StopAnchors.IsValidIndex(ActiveIndex)) return false;

    PublishStopLine(ActiveIndex);
    return true;
}

void ATutorialGuideCharacter::AdvanceToStop(int32 StopIndex)
{
    if (!StopAnchors.IsValidIndex(StopIndex)) return;

    if (GuideController)
    {
        // Authoritative anchors are resolved by name in the current level.
        TArray<AActor*> AnchorActors;
        UGameplayStatics::GetAllActorsWithTag(this, StopAnchors[StopIndex], AnchorActors);
        if (AnchorActors.Num() > 0)
        {
            GuideController->LeadToAnchor(AnchorActors[0]);
        }
    }
    PublishStopLine(StopIndex);
}

void ATutorialGuideCharacter::PublishStopLine(int32 StopIndex)
{
    if (!TourController || !StopAnchors.IsValidIndex(StopIndex)) return;

    const auto& RouteStops = TourController->route().stops();
    if (static_cast<size_t>(StopIndex) >= RouteStops.size()) return;
    const auto& Definition = RouteStops[static_cast<size_t>(StopIndex)];

    const FText Line = FText::FromString(UTF8_TO_TCHAR(Definition.authored_line.c_str()));
    if (PromptWidget)
    {
        PromptWidget->ShowGuideLine(Line);
        PromptWidget->ShowGuidelineSummary(GetGuidelineSummary());
    }
    OnGuideStopReached.Broadcast(StopAnchors[StopIndex], Line);
}
