// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CountyCombatHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Combat/CountyEquipmentComponent.h"
#include "Combat/CountyFirearm.h"
#include "Combat/CountyFirearmDefinition.h"
#include "Combat/CountyHealthComponent.h"
#include "Combat/CountyInteractionComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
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
}

void UCountyCombatHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UpdateDisplayedState();
}

void UCountyCombatHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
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
				FText::AsNumber(Definition->MagazineCapacity),
				FText::AsNumber(Equipment->GetCurrentWeaponReserveAmmo()))
			: FText::GetEmpty());
	}
	if (ReticleText)
	{
		ReticleText->SetText(Weapon ? FText::FromString(TEXT("+")) : FText::GetEmpty());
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
}
