// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyCombatSubsystem.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyInteractionComponent.h"
#include "Combat/CountyPoliceDispatchSubsystem.h"
#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Construction/CountyConstructionSubsystem.h"
#include "Construction/CountyMinimapWidget.h"
#include "Construction/CountySaveSubsystem.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "Quests/CountyQuestSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	const FLinearColor HudTextColor(0.91f, 0.95f, 1.0f, 1.0f);
	const FLinearColor HudAccentColor(0.21f, 0.76f, 0.92f, 1.0f);
	const FLinearColor HudWarningColor(1.0f, 0.34f, 0.22f, 1.0f);
}

void UCountyCombatHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildWidgetTree();
	if (GetWorld())
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			HitFeedbackHandle = CombatSubsystem->OnHitFeedback.AddUObject(this, &UCountyCombatHUDWidget::HandleHitFeedback);
		}
	}
}

void UCountyCombatHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UpdateDisplayedState();
}

void UCountyCombatHUDWidget::NativeDestruct()
{
	if (HitFeedbackHandle.IsValid() && GetWorld())
	{
		if (UCountyCombatSubsystem* CombatSubsystem = GetWorld()->GetSubsystem<UCountyCombatSubsystem>())
		{
			CombatSubsystem->OnHitFeedback.Remove(HitFeedbackHandle);
		}
		HitFeedbackHandle.Reset();
	}
	Super::NativeDestruct();
}

void UCountyCombatHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (SavingText)
	{
		const UCountySaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<UCountySaveSubsystem>() : nullptr;
		SavingText->SetVisibility(Saves && Saves->IsSaving() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (HitMarkerRemainingSeconds > 0.0f)
	{
		HitMarkerRemainingSeconds = FMath::Max(0.0f, HitMarkerRemainingSeconds - InDeltaTime);
		if (HitMarkerRemainingSeconds <= 0.0f && HitMarkerText)
		{
			HitMarkerText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	UpdateAccumulator += InDeltaTime;
	if (UpdateAccumulator >= 0.1f)
	{
		UpdateAccumulator = 0.0f;
		UpdateDisplayedState();
	}
}

void UCountyCombatHUDWidget::SetHealthSource(UCountyHealthComponent* InHealthSource)
{
	BoundHealth = InHealthSource;
	UpdateDisplayedState();
}

void UCountyCombatHUDWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CombatHudRoot"));
	WidgetTree->RootWidget = Root;

	auto MakeText = [this](const FName Name, const int32 Size, const FLinearColor Color)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), Size));
		Text->SetShadowOffset(FVector2D(1.0f, 1.0f));
		Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
		return Text;
	};

	HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthBar"));
	HealthBar->SetFillColorAndOpacity(HudAccentColor);
	UCanvasPanelSlot* HealthBarSlot = Root->AddChildToCanvas(HealthBar);
	HealthBarSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	HealthBarSlot->SetAlignment(FVector2D(0.0f, 1.0f));
	HealthBarSlot->SetPosition(FVector2D(32.0f, -38.0f));
	HealthBarSlot->SetSize(FVector2D(246.0f, 15.0f));

	HealthText = MakeText(TEXT("HealthText"), 18, HudTextColor);
	UCanvasPanelSlot* HealthSlot = Root->AddChildToCanvas(HealthText);
	HealthSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	HealthSlot->SetAlignment(FVector2D(0.0f, 1.0f));
	HealthSlot->SetPosition(FVector2D(32.0f, -58.0f));
	HealthSlot->SetSize(FVector2D(260.0f, 24.0f));

	SavingText = MakeText(TEXT("SavingText"), 14, HudTextColor);
	SavingText->SetText(NSLOCTEXT("CountyCombatHUD", "Saving", "Saving…"));
	SavingText->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* SaveStatus = Root->AddChildToCanvas(SavingText);
	SaveStatus->SetAnchors(FAnchors(0.5f, 1.0f));
	SaveStatus->SetAlignment(FVector2D(0.5f, 1.0f));
	SaveStatus->SetPosition(FVector2D(0.0f, -28.0f));
	SaveStatus->SetAutoSize(true);

	AmmoText = MakeText(TEXT("AmmoText"), 21, HudTextColor);
	AmmoText->SetJustification(ETextJustify::Right);
	UCanvasPanelSlot* AmmoSlot = Root->AddChildToCanvas(AmmoText);
	AmmoSlot->SetAnchors(FAnchors(1.0f, 1.0f));
	AmmoSlot->SetAlignment(FVector2D(1.0f, 1.0f));
	AmmoSlot->SetPosition(FVector2D(-32.0f, -35.0f));
	AmmoSlot->SetSize(FVector2D(320.0f, 38.0f));

	ReticleText = MakeText(TEXT("ReticleText"), 19, HudTextColor);
	ReticleText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* ReticleSlot = Root->AddChildToCanvas(ReticleText);
	ReticleSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	ReticleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ReticleSlot->SetPosition(FVector2D::ZeroVector);
	ReticleSlot->SetSize(FVector2D(36.0f, 36.0f));

	InteractionText = MakeText(TEXT("InteractionText"), 16, HudAccentColor);
	InteractionText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* InteractionSlot = Root->AddChildToCanvas(InteractionText);
	InteractionSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	InteractionSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	InteractionSlot->SetPosition(FVector2D(0.0f, -120.0f));
	InteractionSlot->SetSize(FVector2D(500.0f, 28.0f));

	ObstructionText = MakeText(TEXT("ObstructionText"), 16, HudWarningColor);
	ObstructionText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* ObstructionSlot = Root->AddChildToCanvas(ObstructionText);
	ObstructionSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	ObstructionSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ObstructionSlot->SetPosition(FVector2D(0.0f, 30.0f));
	ObstructionSlot->SetSize(FVector2D(360.0f, 26.0f));
	ObstructionText->SetText(FText::FromString(TEXT("MUZZLE BLOCKED")));
	ObstructionText->SetVisibility(ESlateVisibility::Collapsed);

	HitMarkerText = MakeText(TEXT("HitMarkerText"), 18, FLinearColor(1.0f, 0.85f, 0.24f, 1.0f));
	HitMarkerText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* HitMarkerSlot = Root->AddChildToCanvas(HitMarkerText);
	HitMarkerSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	HitMarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	HitMarkerSlot->SetPosition(FVector2D(0.0f, -26.0f));
	HitMarkerSlot->SetSize(FVector2D(220.0f, 28.0f));
	HitMarkerText->SetVisibility(ESlateVisibility::Collapsed);

	WantedText = MakeText(TEXT("WantedText"), 20, HudWarningColor);
	WantedText->SetJustification(ETextJustify::Right);
	UCanvasPanelSlot* WantedSlot = Root->AddChildToCanvas(WantedText);
	WantedSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	WantedSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	WantedSlot->SetPosition(FVector2D(-32.0f, 28.0f));
	WantedSlot->SetSize(FVector2D(520.0f, 34.0f));
	WantedText->SetVisibility(ESlateVisibility::Collapsed);

	ObjectiveText = MakeText(TEXT("ObjectiveText"), 18, FLinearColor(0.98f, 0.85f, 0.35f, 1.0f));
	ObjectiveText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* ObjectiveSlot = Root->AddChildToCanvas(ObjectiveText);
	ObjectiveSlot->SetAnchors(FAnchors(0.5f, 0.0f));
	ObjectiveSlot->SetAlignment(FVector2D(0.5f, 0.0f));
	ObjectiveSlot->SetPosition(FVector2D(0.0f, 28.0f));
	ObjectiveSlot->SetSize(FVector2D(760.0f, 34.0f));
	ObjectiveText->SetVisibility(ESlateVisibility::Collapsed);

	RadioStatusText = MakeText(TEXT("RadioStatusText"), 13, FLinearColor(0.75f, 0.90f, 1.0f, 0.92f));
	RadioStatusText->SetJustification(ETextJustify::Left);
	UCanvasPanelSlot* RadioSlot = Root->AddChildToCanvas(RadioStatusText);
	RadioSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	RadioSlot->SetAlignment(FVector2D(0.0f, 1.0f));
	RadioSlot->SetPosition(FVector2D(32.0f, -94.0f));
	RadioSlot->SetSize(FVector2D(720.0f, 26.0f));
	RadioStatusText->SetVisibility(ESlateVisibility::Collapsed);

	TitleBackdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TitleBackdrop"));
	TitleBackdrop->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.06f, 0.72f));
	UCanvasPanelSlot* TitleBgSlot = Root->AddChildToCanvas(TitleBackdrop);
	TitleBgSlot->SetAnchors(FAnchors(0.0f, 0.44f, 1.0f, 0.44f));
	TitleBgSlot->SetOffsets(FMargin(0.0f, -112.0f, 0.0f, 224.0f));
	TitleBackdrop->SetVisibility(ESlateVisibility::Collapsed);

	TitleTopText = MakeText(TEXT("TitleTopText"), 22, FLinearColor(0.96f, 0.94f, 0.86f, 1.0f));
	TitleTopText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* TitleTopSlot = Root->AddChildToCanvas(TitleTopText);
	TitleTopSlot->SetAnchors(FAnchors(0.5f, 0.44f));
	TitleTopSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	TitleTopSlot->SetPosition(FVector2D(0.0f, -66.0f));
	TitleTopSlot->SetSize(FVector2D(900.0f, 36.0f));
	TitleTopText->SetText(FText::FromString(TEXT("WELCOME TO")));
	TitleTopText->SetVisibility(ESlateVisibility::Collapsed);

	TitleMainText = MakeText(TEXT("TitleMainText"), 66, FLinearColor(0.98f, 0.78f, 0.22f, 1.0f));
	TitleMainText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* TitleMainSlot = Root->AddChildToCanvas(TitleMainText);
	TitleMainSlot->SetAnchors(FAnchors(0.5f, 0.44f));
	TitleMainSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	TitleMainSlot->SetPosition(FVector2D(0.0f, 0.0f));
	TitleMainSlot->SetSize(FVector2D(1200.0f, 88.0f));
	TitleMainText->SetText(FText::FromString(TEXT("ENTERPRISE COUNTY")));
	TitleMainText->SetVisibility(ESlateVisibility::Collapsed);

	TitleSubText = MakeText(TEXT("TitleSubText"), 22, FLinearColor(0.92f, 0.94f, 0.98f, 1.0f));
	TitleSubText->SetJustification(ETextJustify::Center);
	UCanvasPanelSlot* TitleSubSlot = Root->AddChildToCanvas(TitleSubText);
	TitleSubSlot->SetAnchors(FAnchors(0.5f, 0.44f));
	TitleSubSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	TitleSubSlot->SetPosition(FVector2D(0.0f, 64.0f));
	TitleSubSlot->SetSize(FVector2D(900.0f, 36.0f));
	TitleSubText->SetText(FText::FromString(TEXT("Your county. Your future.")));
	TitleSubText->SetVisibility(ESlateVisibility::Collapsed);

	TopLetterboxBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopLetterboxBar"));
	TopLetterboxBar->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.94f));
	UCanvasPanelSlot* TopBarSlot = Root->AddChildToCanvas(TopLetterboxBar);
	TopBarSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
	TopBarSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 72.0f));
	TopLetterboxBar->SetVisibility(ESlateVisibility::Collapsed);

	BottomLetterboxBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BottomLetterboxBar"));
	BottomLetterboxBar->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.94f));
	UCanvasPanelSlot* BottomBarSlot = Root->AddChildToCanvas(BottomLetterboxBar);
	BottomBarSlot->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
	BottomBarSlot->SetOffsets(FMargin(0.0f, -72.0f, 0.0f, 72.0f));
	BottomLetterboxBar->SetVisibility(ESlateVisibility::Collapsed);

	BalanceText = MakeText(TEXT("BalanceText"), 22, FLinearColor(0.32f, 0.96f, 0.50f, 1.0f));
	BalanceText->SetJustification(ETextJustify::Right);
	UCanvasPanelSlot* BalSlot = Root->AddChildToCanvas(BalanceText);
	BalSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	BalSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	BalSlot->SetPosition(FVector2D(-24.0f, 18.0f));
	BalSlot->SetSize(FVector2D(360.0f, 34.0f));

	MinimapWidget = WidgetTree->ConstructWidget<UCountyMinimapWidget>(UCountyMinimapWidget::StaticClass(), TEXT("MinimapWidget"));
	if (UCanvasPanelSlot* MapSlot = Root->AddChildToCanvas(MinimapWidget))
	{
		MapSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		MapSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		MapSlot->SetPosition(FVector2D(-24.0f, 56.0f));
		MapSlot->SetSize(FVector2D(260.0f, 260.0f));
	}

	QuestObjectiveText = MakeText(TEXT("QuestObjectiveText"), 12, FLinearColor(1.0f, 0.88f, 0.64f));
	QuestObjectiveText->SetAutoWrapText(true);
	QuestObjectiveText->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* QuestObjectiveSlot = Root->AddChildToCanvas(QuestObjectiveText))
	{
		QuestObjectiveSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		QuestObjectiveSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		QuestObjectiveSlot->SetPosition(FVector2D(-24.0f, 326.0f));
		QuestObjectiveSlot->SetSize(FVector2D(260.0f, 100.0f));
	}

	BannerToastText = MakeText(TEXT("BannerToastText"), 17, FLinearColor(1.0f, 0.78f, 0.24f, 1.0f));
	BannerToastText->SetJustification(ETextJustify::Center);
	BannerToastText->SetAutoWrapText(true);
	if (UCanvasPanelSlot* ToastSlot = Root->AddChildToCanvas(BannerToastText))
	{
		ToastSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		ToastSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		ToastSlot->SetPosition(FVector2D(0.0f, 68.0f));
		ToastSlot->SetSize(FVector2D(820.0f, 88.0f));
	}
	BannerToastText->SetVisibility(ESlateVisibility::Collapsed);

	HotkeysHintText = MakeText(TEXT("HotkeysHintText"), 12, FLinearColor(0.84f, 0.90f, 0.98f, 0.88f));
	HotkeysHintText->SetJustification(ETextJustify::Left);
	if (UCanvasPanelSlot* HKSlot = Root->AddChildToCanvas(HotkeysHintText))
	{
		HKSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		HKSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		HKSlot->SetPosition(FVector2D(32.0f, -14.0f));
		HKSlot->SetSize(FVector2D(760.0f, 22.0f));
	}
	HotkeysHintText->SetText(FText::FromString(TEXT("[Up / P] Phone / Dealership / Catalog / HR   ·   [B] Build   ·   [M] Map   ·   [F4] LAN Co-op   ·   [Tab] Weapons")));

	// Vehicle Fuel Gauge & Zone Speed Limit (positioned cleanly above Gear/MPH cluster)
	FuelBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("FuelBar"));
	FuelBar->SetFillColorAndOpacity(FLinearColor(0.22f, 0.86f, 0.45f, 1.0f));
	if (UCanvasPanelSlot* FBarSlot = Root->AddChildToCanvas(FuelBar))
	{
		FBarSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		FBarSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		FBarSlot->SetPosition(FVector2D(-32.0f, -168.0f));
		FBarSlot->SetSize(FVector2D(260.0f, 16.0f));
	}
	FuelBar->SetVisibility(ESlateVisibility::Collapsed);

	FuelText = MakeText(TEXT("FuelText"), 17, HudTextColor);
	FuelText->SetJustification(ETextJustify::Right);
	if (UCanvasPanelSlot* FTxtSlot = Root->AddChildToCanvas(FuelText))
	{
		FTxtSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		FTxtSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		FTxtSlot->SetPosition(FVector2D(-32.0f, -188.0f));
		FTxtSlot->SetSize(FVector2D(360.0f, 24.0f));
	}
	FuelText->SetVisibility(ESlateVisibility::Collapsed);

	SpeedLimitText = MakeText(TEXT("SpeedLimitText"), 17, FLinearColor(0.95f, 0.90f, 0.55f, 1.0f));
	SpeedLimitText->SetJustification(ETextJustify::Right);
	if (UCanvasPanelSlot* SpdSlot = Root->AddChildToCanvas(SpeedLimitText))
	{
		SpdSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		SpdSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		SpdSlot->SetPosition(FVector2D(-32.0f, -216.0f));
		SpdSlot->SetSize(FVector2D(480.0f, 26.0f));
	}
	SpeedLimitText->SetVisibility(ESlateVisibility::Collapsed);

	TrafficStopText = MakeText(TEXT("TrafficStopText"), 20, HudWarningColor);
	TrafficStopText->SetJustification(ETextJustify::Center);
	if (UCanvasPanelSlot* TStopSlot = Root->AddChildToCanvas(TrafficStopText))
	{
		TStopSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		TStopSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		TStopSlot->SetPosition(FVector2D(0.0f, 112.0f));
		TStopSlot->SetSize(FVector2D(860.0f, 36.0f));
	}
	TrafficStopText->SetVisibility(ESlateVisibility::Collapsed);
}

void UCountyCombatHUDWidget::ToggleFullMap()
{
	bFullMapOpen = !bFullMapOpen;
	if (MinimapWidget)
	{
		MinimapWidget->SetFullMapMode(bFullMapOpen);
		if (UCanvasPanelSlot* MapSlot = Cast<UCanvasPanelSlot>(MinimapWidget->Slot))
		{
			if (bFullMapOpen)
			{
				MapSlot->SetAnchors(FAnchors(0.5f, 0.5f));
				MapSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				MapSlot->SetPosition(FVector2D(0.0f, 0.0f));
				MapSlot->SetSize(FVector2D(760.0f, 560.0f));
			}
			else
			{
				MapSlot->SetAnchors(FAnchors(1.0f, 0.0f));
				MapSlot->SetAlignment(FVector2D(1.0f, 0.0f));
				MapSlot->SetPosition(FVector2D(-24.0f, 56.0f));
				MapSlot->SetSize(FVector2D(260.0f, 260.0f));
			}
		}
	}
}

bool UCountyCombatHUDWidget::IsFullMapOpen() const
{
	return bFullMapOpen;
}

void UCountyCombatHUDWidget::HandleHitFeedback(AActor* HitInstigator, const int32 AppliedDamage, const bool bKilled)
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC || !HitMarkerText || AppliedDamage <= 0)
	{
		return;
	}
	if (HitInstigator != PC && HitInstigator != PC->GetPawn())
	{
		return;
	}
	HitMarkerRemainingSeconds = 0.42f;
	HitMarkerText->SetColorAndOpacity(FSlateColor(bKilled ? HudWarningColor : FLinearColor(1.0f, 0.85f, 0.24f, 1.0f)));
	HitMarkerText->SetText(FText::FromString(bKilled
		? FString::Printf(TEXT("X  DOWN  -%d"), AppliedDamage)
		: FString::Printf(TEXT("X  -%d"), AppliedDamage)));
	HitMarkerText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCountyCombatHUDWidget::UpdateDisplayedState()
{
	APlayerController* PC = GetOwningPlayer();
	ATP_ThirdPersonCharacter* Character = PC ? Cast<ATP_ThirdPersonCharacter>(PC->GetPawn()) : nullptr;
	UCountyEquipmentComponent* Equipment = PC ? PC->FindComponentByClass<UCountyEquipmentComponent>() : nullptr;
	UCountyInteractionComponent* Interaction = PC ? PC->FindComponentByClass<UCountyInteractionComponent>() : nullptr;
	if (Character)
	{
		BoundHealth = Character->GetHealthComponent();
	}
	UCountyHealthComponent* Health = BoundHealth.Get();

	if (HealthText)
	{
		HealthText->SetText(Health
			? FText::Format(NSLOCTEXT("CountyCombatHUD", "HealthReadout", "HEALTH  {0} / {1}"),
				FText::AsNumber(Health->GetCurrentHealth()), FText::AsNumber(Health->GetMaximumHealth()))
			: FText::GetEmpty());
	}
	if (HealthBar)
	{
		HealthBar->SetPercent(Health ? Health->GetNormalizedHealth() : 0.0f);
	}

	ACountyFirearm* Weapon = Equipment ? Equipment->GetCurrentWeapon() : nullptr;
	UCountyFirearmDefinition* Definition = Weapon ? Weapon->GetDefinition() : nullptr;
	if (AmmoText)
	{
		AmmoText->SetText(Weapon && Definition
			? FText::Format(NSLOCTEXT("CountyCombatHUD", "AmmoReadout", "{0}    {1} / {2}   ·   {3} reserve"),
				Definition->DisplayName,
				FText::AsNumber(Weapon->GetMagazineAmmo()),
				FText::AsNumber(Weapon->GetEffectiveMagazineCapacity()),
				FText::AsNumber(Equipment->GetCurrentWeaponReserveAmmo()))
			: (Equipment ? FText::Format(NSLOCTEXT("CountyCombatHUD", "MeleeReadout", "{0}   [LMB] Attack · [1/2/3] Melee"),
				Equipment->GetActiveMeleeDisplayName()) : FText::GetEmpty()));
	}
	if (ReticleText)
	{
		ReticleText->SetText(FText::FromString(Weapon ? TEXT("+") : TEXT("·")));
		ReticleText->SetColorAndOpacity(FSlateColor(Equipment && Equipment->IsWeaponObstructed() ? HudWarningColor : HudTextColor));
	}
	if (InteractionText)
	{
		InteractionText->SetText(Interaction ? Interaction->GetCurrentPrompt() : FText::GetEmpty());
	}
	if (ObstructionText)
	{
		ObstructionText->SetVisibility(Equipment && Equipment->IsWeaponObstructed()
			? ESlateVisibility::HitTestInvisible
			: ESlateVisibility::Collapsed);
	}
	if (WantedText)
	{
		const UCountyPoliceDispatchSubsystem* Police = GetWorld()
			? GetWorld()->GetSubsystem<UCountyPoliceDispatchSubsystem>()
			: nullptr;
		if (Police && Police->GetWantedLevel() > 0)
		{
			WantedText->SetText(Police->GetWantedStatusText());
			const bool bFlashRed = GetWorld() && FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.7f) < 0.35f;
			WantedText->SetColorAndOpacity(FSlateColor(bFlashRed ? HudWarningColor : HudAccentColor));
			WantedText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			WantedText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (const UCountyRadioBroadcastSubsystem* Radio = GetWorld()
		? GetWorld()->GetSubsystem<UCountyRadioBroadcastSubsystem>()
		: nullptr)
	{
		FText ObjText;
		FText RadioText;
		bool bShowTitle = false;
		float TitleOp = 0.0f;
		bool bCinematicBars = false;
		Radio->GetHUDDisplayState(ObjText, RadioText, bShowTitle, TitleOp, bCinematicBars);

		const ESlateVisibility BarVis = bCinematicBars ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		if (TopLetterboxBar)
		{
			TopLetterboxBar->SetVisibility(BarVis);
		}
		if (BottomLetterboxBar)
		{
			BottomLetterboxBar->SetVisibility(BarVis);
		}
		const ESlateVisibility HudNormalVis = bCinematicBars ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
		if (HealthBar)
		{
			HealthBar->SetVisibility(HudNormalVis);
		}
		if (HealthText)
		{
			HealthText->SetVisibility(HudNormalVis);
		}
		if (AmmoText)
		{
			AmmoText->SetVisibility(HudNormalVis);
		}
		if (ReticleText)
		{
			ReticleText->SetVisibility(HudNormalVis);
		}
		if (InteractionText)
		{
			InteractionText->SetVisibility(HudNormalVis);
		}

		if (ObjectiveText)
		{
			ObjectiveText->SetText(ObjText);
			ObjectiveText->SetVisibility(ObjText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
		if (RadioStatusText)
		{
			RadioStatusText->SetText(RadioText);
			RadioStatusText->SetVisibility(RadioText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
		const ESlateVisibility TitleVis = bShowTitle ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		if (TitleBackdrop)
		{
			TitleBackdrop->SetVisibility(TitleVis);
			TitleBackdrop->SetRenderOpacity(TitleOp);
		}
		if (TitleTopText)
		{
			TitleTopText->SetVisibility(TitleVis);
			TitleTopText->SetRenderOpacity(TitleOp);
		}
		if (TitleMainText)
		{
			TitleMainText->SetVisibility(TitleVis);
			TitleMainText->SetRenderOpacity(TitleOp);
		}
		if (TitleSubText)
		{
			TitleSubText->SetVisibility(TitleVis);
			TitleSubText->SetRenderOpacity(TitleOp);
		}
		if (BalanceText)
		{
			const UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
			BalanceText->SetText(ConSys
				? FText::FromString(FString::Printf(TEXT("BALANCE  %s"), *ConSys->GetFormattedBalance()))
				: FText::GetEmpty());
			BalanceText->SetVisibility(HudNormalVis);
		}
		if (MinimapWidget)
		{
			MinimapWidget->SetVisibility(bShowTitle ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
			if (!bFullMapOpen)
			{
				if (UCanvasPanelSlot* MapSlot = Cast<UCanvasPanelSlot>(MinimapWidget->Slot))
				{
					MapSlot->SetPosition(FVector2D(-24.0f, bCinematicBars ? 80.0f : 56.0f));
				}
			}
		}
		if (HotkeysHintText)
		{
			HotkeysHintText->SetVisibility(HudNormalVis);
		}
		const UCountyQuestSubsystem* Quests = GetWorld() ? GetWorld()->GetSubsystem<UCountyQuestSubsystem>() : nullptr;
		if (QuestObjectiveText && Quests)
		{
			if (QuestObjectiveRevision != Quests->GetRevision())
			{
				QuestObjectiveRevision = Quests->GetRevision();
				QuestObjectiveText->SetText(FText::FromString(Quests->GetTrackedObjective()));
			}
			QuestObjectiveText->SetVisibility(!bFullMapOpen && !QuestObjectiveText->GetText().IsEmpty()
				? HudNormalVis : ESlateVisibility::Collapsed);
		}

		if (BannerToastText)
		{
			const UCountyConstructionSubsystem* ConSys = GetWorld() ? GetWorld()->GetSubsystem<UCountyConstructionSubsystem>() : nullptr;
			const FString MentorSub = ConSys ? ConSys->GetActiveMentorSubtitle() : FString();
			FString Toast = Quests ? Quests->GetSubtitle() : FString();
			if (Toast.IsEmpty())
			{
				Toast = !MentorSub.IsEmpty() ? MentorSub : (ConSys ? ConSys->GetLastStatusBanner() : FString());
			}
			BannerToastText->SetText(FText::FromString(Toast));
			BannerToastText->SetVisibility((!bCinematicBars && !Toast.IsEmpty())
				? ESlateVisibility::HitTestInvisible
				: ESlateVisibility::Collapsed);
		}

		// Vehicle Fuel & Zone Speed Limit HUD telemetry
		APawn* ControlledPawn = PC ? PC->GetPawn() : nullptr;
		const bool bDrivingVehicle = IsValid(ControlledPawn)
			&& ControlledPawn->GetClass()->ImplementsInterface(UCountyVehicleInterface::StaticClass());
		if (bDrivingVehicle && !bCinematicBars)
		{
			const float FuelFrac = CountyGameplayContracts::Vehicle::GetFuelFraction(ControlledPawn);
			const float FuelLiters = CountyGameplayContracts::Vehicle::GetFuelLiters(ControlledPawn);
			const float FuelCap = CountyGameplayContracts::Vehicle::GetFuelCapacityLiters(ControlledPawn);
			const float SpeedMPH = FMath::Abs(CountyGameplayContracts::Vehicle::GetForwardSpeedCmPerSecond(ControlledPawn)) * 0.0223694f;
			const FCountySpeedZoneInfo Zone = UCountyPoliceDispatchSubsystem::GetSpeedZoneAtLocation(ControlledPawn->GetActorLocation());
			const bool bOverLimit = SpeedMPH > (Zone.SpeedLimitMPH + 5.0f);

			if (FuelBar)
			{
				FuelBar->SetPercent(FuelFrac);
				const FLinearColor FuelCol = (FuelFrac <= 0.12f)
					? HudWarningColor
					: (FuelFrac <= 0.30f ? FLinearColor(0.98f, 0.68f, 0.18f, 1.0f) : FLinearColor(0.22f, 0.88f, 0.48f, 1.0f));
				FuelBar->SetFillColorAndOpacity(FuelCol);
				FuelBar->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			if (FuelText)
			{
				const TCHAR* LowTag = (FuelLiters <= 0.05f) ? TEXT("  [EMPTY]") : (FuelFrac <= 0.20f ? TEXT("  [LOW FUEL]") : TEXT(""));
				FuelText->SetText(FText::FromString(FString::Printf(
					TEXT("GAS  %.1f / %.0f L (%d%%)%s"),
					FuelLiters, FuelCap, FMath::RoundToInt(FuelFrac * 100.0f), LowTag)));
				FuelText->SetColorAndOpacity(FSlateColor(FuelFrac <= 0.20f ? HudWarningColor : HudTextColor));
				FuelText->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			if (SpeedLimitText)
			{
				SpeedLimitText->SetText(FText::FromString(FString::Printf(
					TEXT("%s · LIMIT %.0f MPH  |  %.0f MPH%s"),
					*Zone.ZoneName, Zone.SpeedLimitMPH, SpeedMPH, bOverLimit ? TEXT("  [SPEEDING]") : TEXT(""))));
				SpeedLimitText->SetColorAndOpacity(FSlateColor(bOverLimit ? HudWarningColor : FLinearColor(0.85f, 0.94f, 1.0f, 1.0f)));
				SpeedLimitText->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
		}
		else
		{
			if (FuelBar) FuelBar->SetVisibility(ESlateVisibility::Collapsed);
			if (FuelText) FuelText->SetVisibility(ESlateVisibility::Collapsed);
			if (SpeedLimitText) SpeedLimitText->SetVisibility(ESlateVisibility::Collapsed);
		}

		if (TrafficStopText)
		{
			const UCountyPoliceDispatchSubsystem* Police = GetWorld() ? GetWorld()->GetSubsystem<UCountyPoliceDispatchSubsystem>() : nullptr;
			if (Police && Police->GetTrafficStopState() != ECountyTrafficStopState::None && !bCinematicBars)
			{
				const bool bFlash = GetWorld() && FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.6f) < 0.3f;
				const bool bTicket = Police->GetTrafficStopState() == ECountyTrafficStopState::CitationIssued;
				TrafficStopText->SetText(Police->GetTrafficStopStatusText());
				TrafficStopText->SetColorAndOpacity(FSlateColor(bTicket
					? FLinearColor(0.32f, 0.95f, 0.55f, 1.0f)
					: (bFlash ? HudWarningColor : FLinearColor(0.25f, 0.72f, 1.0f, 1.0f))));
				TrafficStopText->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				TrafficStopText->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}
