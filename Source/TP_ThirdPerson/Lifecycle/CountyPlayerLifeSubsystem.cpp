// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyPlayerLifeSubsystem.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/CountyCombatLifeComponent.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountySaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

void UCountyLawyerRollWidget::HandleRoll() { OnRollClicked.ExecuteIfBound(); }
void UCountyLawyerRollWidget::HandleAccept() { OnAcceptClicked.ExecuteIfBound(); }

void UCountyLawyerRollWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.11f, 0.94f));
	Card->SetPadding(FMargin(24.f));
	UCanvasPanelSlot* CardSlot = Root->AddChildToCanvas(Card);
	CardSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CardSlot->SetSize(FVector2D(560.f, 380.f));

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Box);
	auto AddTxt = [&](TObjectPtr<UTextBlock>& Out, const FLinearColor Col, const FString& Init)
	{
		Out = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Out->SetColorAndOpacity(FSlateColor(Col));
		Out->SetAutoWrapText(true);
		Out->SetText(FText::FromString(Init));
		Box->AddChildToVerticalBox(Out);
	};
	AddTxt(HeaderText, FLinearColor(0.95f, 0.78f, 0.34f), TEXT("HARRIS & PIKE  —  ESTATE ROLL (3 LEFT)"));
	AddTxt(RollSummaryText, FLinearColor::White, TEXT("Click Roll to draw your inheritance, stats, and family business."));
	AddTxt(StatsText, FLinearColor(0.75f, 0.88f, 1.0f), TEXT(""));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Box->AddChildToVerticalBox(Row);
	RollButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	RollButton->SetBackgroundColor(FLinearColor(0.86f, 0.56f, 0.14f, 1.f));
	RollButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RollButtonText->SetText(FText::FromString(TEXT("Roll Estate (3 left)")));
	RollButtonText->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	RollButton->SetContent(RollButtonText);
	RollButton->OnClicked.AddDynamic(this, &UCountyLawyerRollWidget::HandleRoll);
	Row->AddChildToHorizontalBox(RollButton);

	AcceptButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	AcceptButton->SetBackgroundColor(FLinearColor(0.18f, 0.62f, 0.36f, 1.f));
	UTextBlock* AccLbl = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	AccLbl->SetText(FText::FromString(TEXT("Accept & Sign Will")));
	AccLbl->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	AcceptButton->SetContent(AccLbl);
	AcceptButton->OnClicked.AddDynamic(this, &UCountyLawyerRollWidget::HandleAccept);
	Row->AddChildToHorizontalBox(AcceptButton);
}

void UCountyLawyerRollWidget::UpdateDisplay(const FCountyDynastyRecord& Record, const FString& RarityLabel)
{
	if (HeaderText)
	{
		HeaderText->SetText(FText::FromString(FString::Printf(
			TEXT("HARRIS & PIKE  —  GEN #%d  ·  %s  (%d rolls left)"),
			Record.Generation, *RarityLabel, Record.RollsRemaining)));
	}
	if (RollSummaryText)
	{
		const FString BizLine = Record.InheritedBusiness == TEXT("None")
			? TEXT("Business: None (Start as Mechanic, Car Salesman, Motel Worker, or Diner Worker)")
			: FString::Printf(TEXT("Inherited Business: %s!"), *Record.InheritedBusiness);
		RollSummaryText->SetText(FText::FromString(FString::Printf(
			TEXT("Inheritance Cash: $%lld\n%s"), Record.InheritanceCents / 100, *BizLine)));
	}
	if (StatsText)
	{
		StatsText->SetText(FText::FromString(FString::Printf(
			TEXT("STR: %d   INT: %d   CHA: %d\nLCK: %d   DEX: %d   END: %d"),
			Record.Stats.Strength, Record.Stats.Intelligence, Record.Stats.Charm,
			Record.Stats.Luck, Record.Stats.Dexterity, Record.Stats.Endurance)));
	}
	if (RollButton)
	{
		RollButton->SetIsEnabled(Record.RollsRemaining > 0);
	}
	if (RollButtonText)
	{
		RollButtonText->SetText(FText::FromString(FString::Printf(TEXT("Roll Estate (%d left)"), Record.RollsRemaining)));
	}
}

void UCountyDeathDynastyWidget::HandleHeir() { OnStayDynasty.ExecuteIfBound(); }
void UCountyDeathDynastyWidget::HandleReroll() { OnRerollBloodline.ExecuteIfBound(); }

void UCountyDeathDynastyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Root;
	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Card->SetBrushColor(FLinearColor(0.06f, 0.03f, 0.04f, 0.94f));
	Card->SetPadding(FMargin(28.f));
	UCanvasPanelSlot* S = Root->AddChildToCanvas(Card);
	S->SetAnchors(FAnchors(0.5f, 0.5f));
	S->SetAlignment(FVector2D(0.5f, 0.5f));
	S->SetSize(FVector2D(580.f, 300.f));

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Card->SetContent(Box);
	TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	TitleText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.35f, 0.32f)));
	TitleText->SetAutoWrapText(true);
	Box->AddChildToVerticalBox(TitleText);
	BodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	BodyText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	BodyText->SetAutoWrapText(true);
	Box->AddChildToVerticalBox(BodyText);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Box->AddChildToVerticalBox(Row);
	HeirButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	HeirButton->SetBackgroundColor(FLinearColor(0.22f, 0.55f, 0.36f, 1.f));
	UTextBlock* HL = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	HL->SetText(FText::FromString(TEXT("Continue as Heir (Keep Wealth)")));
	HeirButton->SetContent(HL);
	HeirButton->OnClicked.AddDynamic(this, &UCountyDeathDynastyWidget::HandleHeir);
	Row->AddChildToHorizontalBox(HeirButton);

	RerollButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	RerollButton->SetBackgroundColor(FLinearColor(0.75f, 0.42f, 0.14f, 1.f));
	UTextBlock* RL = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RL->SetText(FText::FromString(TEXT("Reroll Bloodline & Redo Intro")));
	RerollButton->SetContent(RL);
	RerollButton->OnClicked.AddDynamic(this, &UCountyDeathDynastyWidget::HandleReroll);
	Row->AddChildToHorizontalBox(RerollButton);
}

void UCountyDeathDynastyWidget::UpdateDisplay(const FString& Title, const FString& Body, const bool bShowChoices)
{
	if (TitleText) TitleText->SetText(FText::FromString(Title));
	if (BodyText) BodyText->SetText(FText::FromString(Body));
	if (HeirButton) HeirButton->SetVisibility(bShowChoices ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (RerollButton) RerollButton->SetVisibility(bShowChoices ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UCountyPlayerLifeSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameInstance* GI = InWorld.GetGameInstance())
	{
		if (UCountyDurableStore* Store = GI->GetSubsystem<UCountyDurableStore>())
		{
			if (!Store->LoadDynasty(Dynasty))
			{
				RollInheritance();
				Dynasty.RollsRemaining = 3;
				Store->SaveDynasty(Dynasty);
			}
		}
	}
}

float UCountyPlayerLifeSubsystem::GetParamedicReviveChance() const
{
	return FMath::Clamp(0.28f + Dynasty.Stats.Endurance * 0.045f + Dynasty.Stats.Luck * 0.035f, 0.15f, 0.85f);
}

FString UCountyPlayerLifeSubsystem::ComputeRarityLabel(const int64 InheritanceCents, const FString& Business)
{
	const bool bHasBusiness = !Business.IsEmpty() && !Business.Equals(TEXT("None"), ESearchCase::IgnoreCase);
	if (InheritanceCents >= 25000000 && bHasBusiness) return TEXT("DYNASTY JACKPOT");
	if (InheritanceCents >= 15000000 || bHasBusiness) return TEXT("PROSPEROUS ESTATE");
	if (InheritanceCents >= 5000000) return TEXT("MODEST LEGACY");
	return TEXT("HARD SCRABBLE");
}

FString UCountyPlayerLifeSubsystem::GetStartingMissionObjectiveForBusiness(const FString& Business)
{
	if (Business == TEXT("Car Dealership (Lot 01)"))
	{
		return TEXT("Inherited Business: Car Dealership (Lot 01)\nMeet Mara at Lot 01 on Main Street and head to Heartland Auto Mall for your first car ($6,500).");
	}
	if (Business == TEXT("Sunset Pines Motel"))
	{
		return TEXT("Inherited Business: Sunset Pines Motel\nVisit the motel front desk, order supplies, clean Room 1, and expand modular rooms.");
	}
	if (Business == TEXT("Enterprise Diner & Kitchen"))
	{
		return TEXT("Inherited Business: Enterprise Diner & Kitchen\nOrder food supplies, seat waiting guests, cook tickets, and serve hot plates.");
	}
	return TEXT("No Inherited Business — Fresh Start\nWork shifts as a Mechanic [J], Car Salesman, Motel Worker, or Diner Staff to earn your first car ($6,500) or business.");
}

FString UCountyPlayerLifeSubsystem::GetStartingMissionSpeakerForBusiness(const FString& Business)
{
	if (Business == TEXT("Car Dealership (Lot 01)"))
	{
		return TEXT("Mara, lot mentor");
	}
	if (Business == TEXT("Sunset Pines Motel"))
	{
		return TEXT("Maeve, Sunset Pines desk");
	}
	if (Business == TEXT("Enterprise Diner & Kitchen"))
	{
		return TEXT("Chef Marco, Enterprise Diner");
	}
	return TEXT("Mara, town career desk");
}

FString UCountyPlayerLifeSubsystem::GetStartingMissionCallTextForBusiness(const FString& Business)
{
	if (Business == TEXT("Car Dealership (Lot 01)"))
	{
		return TEXT("Ward said you made it home. Meet me at Lot 01 on Main Street. Once your lot is started, we will head over to Heartland Auto Mall so you can buy your first basic car ($6,500).");
	}
	if (Business == TEXT("Sunset Pines Motel"))
	{
		return TEXT("Welcome to Sunset Pines Motel! The keys are waiting at the front desk. Order housekeeping supplies, get Room 1 spotless for tonight's check-in, and start expanding modular rooms.");
	}
	if (Business == TEXT("Enterprise Diner & Kitchen"))
	{
		return TEXT("Enterprise Diner & Kitchen is officially yours! Come in to order food supplies, seat waiting guests, cook incoming tickets on the grill, and serve hot plates before they cool.");
	}
	return TEXT("Ward mentioned you are building from scratch—respect. Pick up shifts as a Mechanic [J], Car Salesman, Motel Worker, or Diner Staff until you save $6,500 for your first car or buy a business.");
}

bool UCountyPlayerLifeSubsystem::RollInheritance()
{
	if (Dynasty.RollsRemaining <= 0) return false;
	--Dynasty.RollsRemaining;
	const int32 LuckBias = FMath::RandRange(0, 2);
	auto RStat = [LuckBias]() { return FMath::Clamp(FMath::RandRange(3, 8) + (FMath::RandRange(0, 4) == 0 ? 1 : 0) + (LuckBias == 2 ? 1 : 0), 2, 10); };
	Dynasty.Stats.Strength = RStat();
	Dynasty.Stats.Intelligence = RStat();
	Dynasty.Stats.Charm = RStat();
	Dynasty.Stats.Luck = RStat();
	Dynasty.Stats.Dexterity = RStat();
	Dynasty.Stats.Endurance = RStat();

	const float Roll = FMath::FRand() + (Dynasty.Stats.Luck - 5) * 0.03f;
	if (Roll > 0.86f)      { Dynasty.InheritanceCents = FMath::RandRange(250, 500) * 100000LL; }
	else if (Roll > 0.56f) { Dynasty.InheritanceCents = FMath::RandRange(75, 220) * 100000LL; }
	else if (Roll > 0.25f) { Dynasty.InheritanceCents = FMath::RandRange(25, 70) * 100000LL; }
	else                   { Dynasty.InheritanceCents = FMath::RandRange(10, 24) * 100000LL; }

	const float BizRoll = FMath::FRand();
	if (BizRoll > 0.72f)      Dynasty.InheritedBusiness = TEXT("Car Dealership (Lot 01)");
	else if (BizRoll > 0.48f) Dynasty.InheritedBusiness = TEXT("Sunset Pines Motel");
	else if (BizRoll > 0.24f) Dynasty.InheritedBusiness = TEXT("Enterprise Diner & Kitchen");
	else                      Dynasty.InheritedBusiness = TEXT("None");

	PersistDynasty();
	if (LawyerWidget)
	{
		LawyerWidget->UpdateDisplay(Dynasty, ComputeRarityLabel(Dynasty.InheritanceCents, Dynasty.InheritedBusiness));
	}
	UE_LOG(LogTemp, Display, TEXT("CountyDynasty: Rolled cash=$%lld biz=%s rollsLeft=%d (STR=%d INT=%d CHA=%d LCK=%d DEX=%d END=%d)"),
		Dynasty.InheritanceCents / 100, *Dynasty.InheritedBusiness, Dynasty.RollsRemaining,
		Dynasty.Stats.Strength, Dynasty.Stats.Intelligence, Dynasty.Stats.Charm,
		Dynasty.Stats.Luck, Dynasty.Stats.Dexterity, Dynasty.Stats.Endurance);
	return true;
}

void UCountyPlayerLifeSubsystem::ConfirmInheritance(APlayerController* PC)
{
	Dynasty.bEstateConfirmed = true;
	PersistDynasty();
	if (GetWorld())
	{
		if (UGameInstance* GI = GetWorld()->GetGameInstance())
		{
			if (UCountyDurableStore* Store = GI->GetSubsystem<UCountyDurableStore>())
			{
				Store->RecordEconomyReceipt(
					FString::Printf(TEXT("estate_gen_%d"), Dynasty.Generation),
					TEXT("Inheritance"), Dynasty.InheritanceCents, Dynasty.InheritedBusiness);
			}
		}
	}
	if (LawyerWidget)
	{
		LawyerWidget->RemoveFromParent();
		LawyerWidget = nullptr;
	}
	if (PC)
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void UCountyPlayerLifeSubsystem::OpenLawyerRollUI(APlayerController* PC)
{
	if (!PC) return;
	if (!LawyerWidget)
	{
		LawyerWidget = CreateWidget<UCountyLawyerRollWidget>(PC, UCountyLawyerRollWidget::StaticClass());
		if (LawyerWidget)
		{
			LawyerWidget->OnRollClicked.BindLambda([this]() { RollInheritance(); });
			LawyerWidget->OnAcceptClicked.BindLambda([this, PC]() { ConfirmInheritance(PC); });
			LawyerWidget->AddToViewport(45);
		}
	}
	if (LawyerWidget)
	{
		LawyerWidget->UpdateDisplay(Dynasty, ComputeRarityLabel(Dynasty.InheritanceCents, Dynasty.InheritedBusiness));
	}
	PC->SetShowMouseCursor(true);
	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	if (LawyerWidget)
	{
		Mode.SetWidgetToFocus(LawyerWidget->TakeWidget());
	}
	PC->SetInputMode(Mode);
}

void UCountyPlayerLifeSubsystem::SpawnAmbulanceAndParamedic(const FVector& NearLocation)
{
	CleanupEmergencyActors();
	UWorld* World = GetWorld();
	if (!World) return;
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Amb = World->SpawnActor<AActor>(AActor::StaticClass(), NearLocation + FVector(320.f, 220.f, 0.f), FRotator::ZeroRotator, SP);
	if (!Amb) return;
	USceneComponent* Root = NewObject<USceneComponent>(Amb, TEXT("AmbRoot"));
	Amb->SetRootComponent(Root);
	Root->RegisterComponent();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	auto Box = [&](const FVector& L, const FVector& S, const FLinearColor& C)
	{
		if (!Cube) return;
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Amb);
		M->SetStaticMesh(Cube);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetupAttachment(Root);
		M->SetRelativeLocation(L);
		M->SetRelativeScale3D(S);
		M->RegisterComponent();
		if (Mat)
		{
			if (UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Mat, M))
			{
				D->SetVectorParameterValue(TEXT("Color"), C);
				M->SetMaterial(0, D);
			}
		}
	};
	Box(FVector(0, 0, 115), FVector(5.4f, 2.2f, 2.0f), FLinearColor(0.92f, 0.94f, 0.96f));
	Box(FVector(0, 0, 95), FVector(5.45f, 2.24f, 0.34f), FLinearColor(0.86f, 0.14f, 0.12f));
	UPointLightComponent* Beacon = NewObject<UPointLightComponent>(Amb);
	Beacon->SetupAttachment(Root);
	Beacon->SetRelativeLocation(FVector(120, 0, 235));
	Beacon->SetLightColor(FLinearColor(1.f, 0.12f, 0.1f));
	Beacon->SetIntensity(24000.f);
	Beacon->SetAttenuationRadius(1500.f);
	Beacon->RegisterComponent();
	AmbulanceProp = Amb;
}

void UCountyPlayerLifeSubsystem::CleanupEmergencyActors()
{
	if (AmbulanceProp.IsValid())
	{
		AmbulanceProp->Destroy();
		AmbulanceProp.Reset();
	}
}

void UCountyPlayerLifeSubsystem::TriggerPlayerDeathPipeline(APlayerController* PC, const FString& CauseOfDeath)
{
	if (DeathStage != ECountyDeathPipelineStage::Alive || !GetWorld()) return;
	ActivePC = PC;
	DeathStage = ECountyDeathPipelineStage::ParamedicsEnRoute;
	++Dynasty.DeathCount;
	PersistDynasty();

	if (PC && PC->GetPawn())
	{
		SpawnAmbulanceAndParamedic(PC->GetPawn()->GetActorLocation());
	}
	if (PC)
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
		if (!DeathWidget)
		{
			DeathWidget = CreateWidget<UCountyDeathDynastyWidget>(PC, UCountyDeathDynastyWidget::StaticClass());
			if (DeathWidget)
			{
				DeathWidget->OnStayDynasty.BindLambda([this]() { ChooseStayInDynasty(ActivePC.Get()); });
				DeathWidget->OnRerollBloodline.BindLambda([this]() { ChooseRerollBloodline(ActivePC.Get()); });
				DeathWidget->AddToViewport(50);
			}
		}
		if (DeathWidget)
		{
			DeathWidget->UpdateDisplay(
				TEXT("AMBULANCE / HOSPITAL DISPATCHED"),
				FString::Printf(TEXT("Cause: %s\nParamedics en route — Save Odds: %.0f%% (END %d + LCK %d)"),
					*CauseOfDeath, GetParamedicReviveChance() * 100.f, Dynasty.Stats.Endurance, Dynasty.Stats.Luck),
				false);
		}
	}
	GetWorld()->GetTimerManager().SetTimer(PipelineTimer, this, &UCountyPlayerLifeSubsystem::AdvanceParamedicOutcome, 4.5f, false);
}

void UCountyPlayerLifeSubsystem::AdvanceParamedicOutcome()
{
	APlayerController* PC = ActivePC.Get();
	const bool bSaved = FMath::FRand() <= GetParamedicReviveChance();
	CleanupEmergencyActors();
	if (bSaved && PC && PC->GetPawn())
	{
		if (UCountyCombatLifeComponent* LifeComp = PC->GetPawn()->FindComponentByClass<UCountyCombatLifeComponent>())
		{
			LifeComp->RestorePlayerAlive();
		}
		else if (UCountyHealthComponent* Hp = PC->GetPawn()->FindComponentByClass<UCountyHealthComponent>())
		{
			Hp->ResetHealth();
		}
		if (UCountyPoliceDispatchSubsystem* PD = GetWorld()->GetSubsystem<UCountyPoliceDispatchSubsystem>())
		{
			PD->ClearWantedState();
		}
		if (UCountyConstructionSubsystem* Con = GetWorld()->GetSubsystem<UCountyConstructionSubsystem>())
		{
			Con->DebitPlayer(45000, TEXT("County Hospital Emergency Stabilization"));
		}
		if (DeathWidget) { DeathWidget->RemoveFromParent(); DeathWidget = nullptr; }
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
		PC->FlushPressedKeys();
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
		DeathStage = ECountyDeathPipelineStage::Alive;
		UE_LOG(LogTemp, Display, TEXT("CountyDynasty: Hospital/Paramedics SAVED player ($450 bill); movement restored."));
		return;
	}
	DeathStage = ECountyDeathPipelineStage::Morgue;
	if (DeathWidget)
	{
		DeathWidget->UpdateDisplay(TEXT("COUNTY MORGUE"), TEXT("The hospital could not save you. Your body was transported to the County Morgue.\nPreparing funeral service..."), false);
	}
	GetWorld()->GetTimerManager().SetTimer(PipelineTimer, this, &UCountyPlayerLifeSubsystem::AdvanceToFuneral, 3.5f, false);
}

void UCountyPlayerLifeSubsystem::AdvanceToFuneral()
{
	DeathStage = ECountyDeathPipelineStage::Funeral;
	if (DeathWidget)
	{
		DeathWidget->UpdateDisplay(TEXT("FUNERAL SERVICE"), TEXT("Enterprise County gathers to honor your legacy."), false);
	}
	GetWorld()->GetTimerManager().SetTimer(PipelineTimer, this, &UCountyPlayerLifeSubsystem::AdvanceToDynastyChoice, 4.0f, false);
}

void UCountyPlayerLifeSubsystem::AdvanceToDynastyChoice()
{
	DeathStage = ECountyDeathPipelineStage::DynastyChoice;
	if (APlayerController* PC = ActivePC.Get())
	{
		PC->SetShowMouseCursor(true);
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Mode);
	}
	if (DeathWidget)
	{
		DeathWidget->UpdateDisplay(
			FString::Printf(TEXT("GENERATION #%d HAS PASSED"), Dynasty.Generation),
			FString::Printf(TEXT("Estate Value: $%lld  ·  Business: %s\nKeep your family dynasty wealth, or reroll at the Lawyer's Office and redo the intro."),
				Dynasty.InheritanceCents / 100, *Dynasty.InheritedBusiness),
			true);
	}
}

void UCountyPlayerLifeSubsystem::ChooseStayInDynasty(APlayerController* PC)
{
	++Dynasty.Generation;
	PersistDynasty();
	if (DeathWidget) { DeathWidget->RemoveFromParent(); DeathWidget = nullptr; }
	if (PC && PC->GetPawn())
	{
		if (UCountyCombatLifeComponent* LifeComp = PC->GetPawn()->FindComponentByClass<UCountyCombatLifeComponent>())
		{
			LifeComp->RestorePlayerAlive();
		}
		else if (UCountyHealthComponent* Hp = PC->GetPawn()->FindComponentByClass<UCountyHealthComponent>())
		{
			Hp->ResetHealth();
		}
		PC->GetPawn()->SetActorLocation(UCountyRadioBroadcastSubsystem::GetTownHallParkingLocation() + FVector(0, 0, 120.f));
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
		PC->FlushPressedKeys();
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	if (UCountyPoliceDispatchSubsystem* PD = GetWorld()->GetSubsystem<UCountyPoliceDispatchSubsystem>()) { PD->ClearWantedState(); }
	DeathStage = ECountyDeathPipelineStage::Alive;
}

void UCountyPlayerLifeSubsystem::ChooseRerollBloodline(APlayerController* PC)
{
	Dynasty.Generation = 1;
	Dynasty.RollsRemaining = 3;
	Dynasty.bEstateConfirmed = false;
	RollInheritance();
	if (DeathWidget) { DeathWidget->RemoveFromParent(); DeathWidget = nullptr; }
	DeathStage = ECountyDeathPipelineStage::Alive;
	if (PC)
	{
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
		PC->FlushPressedKeys();
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
	}
	if (PC && PC->GetGameInstance())
	{
		if (UCountySaveSubsystem* Saves = PC->GetGameInstance()->GetSubsystem<UCountySaveSubsystem>())
		{
			Saves->StageNewGame(true);
		}
		UGameplayStatics::OpenLevel(PC, FName(TEXT("/Game/County/Maps/Lvl_CountyDrivingSandbox")), true);
	}
}

void UCountyPlayerLifeSubsystem::PersistDynasty()
{
	if (GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UCountyDurableStore* Store = GetWorld()->GetGameInstance()->GetSubsystem<UCountyDurableStore>())
		{
			Store->SaveDynasty(Dynasty);
		}
	}
}
