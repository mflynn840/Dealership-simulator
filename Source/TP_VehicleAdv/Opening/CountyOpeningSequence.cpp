// Copyright Epic Games, Inc. All Rights Reserved.

#include "Opening/CountyOpeningSequence.h"

#include "Animation/AnimSequence.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Components/AudioComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Lifecycle/CountyPlayerLifeSubsystem.h"
#include "Opening/CountyRegionalAirport.h"
#include "Sound/SoundBase.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdv.h"
#include "TP_VehicleAdvPawn.h"

#define LOCTEXT_NAMESPACE "CountyOpening"

namespace
{
	// Plane landing now plays on the actual town airport in Lvl_CountyDrivingSandbox!
	constexpr float ShotLengths[] = {15.f, 10.5f, 17.f, 17.f, 7.5f};
	// Each film set sits far apart so zero background props ever bleed into another shot.
	const FVector CrashSetOrigin(-24000.f, 0.f, 8.f);
	const FVector BathroomOrigin(3000.f, 0.f, 8.f);
	const FVector FuneralOrigin(9000.f, 0.f, 8.f);
	const FVector LawyerExteriorOrigin(21000.f, 0.f, 8.f);
	const FVector LawyerInteriorOrigin(29000.f, 0.f, 8.f);
	const FVector CoachSetOrigin(42000.f, 0.f, 8.f);
	const FVector SecondAirportOrigin(100000.f, 0.f, 0.f);
	const FRotator FacesCamera(0.f, -90.f, 0.f);

	constexpr float BankEdgeY = -440.f;
	constexpr float BankSlopeDeg = 26.f;
	constexpr float SportsWheelRadiusCm = 39.27f;

	// Side embankment slopes steeply DOWN along -Y off the side of the straight highway!
	float GetSideBankZ(const float LocalY)
	{
		if (LocalY >= BankEdgeY)
		{
			return 0.f;
		}
		return -FMath::Tan(FMath::DegreesToRadians(BankSlopeDeg)) * FMath::Min(BankEdgeY - LocalY, 2400.f);
	}

	AActor* CreateSet(UWorld& World, AActor& Owner, const FVector& Position)
	{
		FActorSpawnParameters Params;
		Params.Owner = &Owner;
		Params.ObjectFlags |= RF_Transient;
		AActor* Set = World.SpawnActor<AActor>(Params);
		if (Set)
		{
			USceneComponent* Root = NewObject<USceneComponent>(Set);
			Set->SetRootComponent(Root);
			Root->RegisterComponent();
			Set->SetActorLocation(Position);
		}
		return Set;
	}

	USoundBase* OpeningSound(const TCHAR* Name)
	{
		USoundBase* Sound = LoadObject<USoundBase>(nullptr,
			*FString::Printf(TEXT("/Game/County/Audio/Opening/%s.%s"), Name, Name));
		if (!IsValid(Sound))
		{
			UE_LOG(LogTemp, Error, TEXT("CountyOpening: missing TTS voice asset %s."), Name);
		}
		return Sound;
	}

	UAudioComponent* PlayOpeningVoice(UObject* Context, const TCHAR* Name)
	{
		USoundBase* Sound = OpeningSound(Name);
		if (!IsValid(Sound))
		{
			return nullptr;
		}
		UAudioComponent* Audio = UGameplayStatics::SpawnSound2D(Context, Sound);
		if (!IsValid(Audio))
		{
			UE_LOG(LogTemp, Error, TEXT("CountyOpening: could not start TTS voice %s."), Name);
			return nullptr;
		}
		UE_LOG(LogTemp, Display, TEXT("CountyOpening: started TTS voice %s (%s, %.2f seconds, playing=%d)."),
			Name, *GetNameSafe(Sound), Sound->GetDuration(), Audio->IsPlaying());
		return Audio;
	}

	void TintSpeakerClothing(UCountyCharacterAppearanceComponent* Appearance, const FLinearColor& ShirtColor, const FLinearColor& PantsColor)
	{
		if (!Appearance || !Appearance->GetPresentationMesh())
		{
			return;
		}
		TArray<USceneComponent*> Attached;
		Appearance->GetPresentationMesh()->GetChildrenComponents(false, Attached);
		for (USceneComponent* Child : Attached)
		{
			if (USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Child))
			{
				const FString Name = Mesh->GetName();
				if (Name.Contains(TEXT("Shirt")) || Name.Contains(TEXT("Top")) || Mesh->GetFName().ToString().Contains(TEXT("Clothing_0")))
				{
					if (UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0))
					{
						Mat->SetVectorParameterValue(TEXT("BaseColorFactor"), ShirtColor);
					}
				}
				else if (Name.Contains(TEXT("Pants")) || Name.Contains(TEXT("Clothing_1")))
				{
					if (UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0))
					{
						Mat->SetVectorParameterValue(TEXT("BaseColorFactor"), PantsColor);
					}
				}
			}
		}
	}

	void StageSpeaker(AActor& Set, const FVector& Offset, FRotator Facing, int32 Body, int32 Face, int32 Hair,
		int32 Shirt, int32 Pants, int32 Shoes, int32 Hat, const FLinearColor& ShirtColor, const FLinearColor& PantsColor,
		int32 Outfit = static_cast<int32>(ECountyCharacterOutfitPreset::Custom),
		UAnimSequence* SeatedAnimation = nullptr)
	{
		UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
			TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
		if (!CharacterClass)
		{
			return;
		}
		FActorSpawnParameters Params;
		Params.Owner = &Set;
		Params.ObjectFlags |= RF_Transient;
		Params.bDeferConstruction = true;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform Pose(Facing, Set.GetActorLocation() + Offset);
		if (ATP_ThirdPersonCharacter* Speaker = Set.GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(
			CharacterClass, Pose.GetLocation(), Pose.Rotator(), Params))
		{
			Speaker->AutoPossessAI = EAutoPossessAI::Disabled;
			Speaker->SetActorEnableCollision(false);
			Speaker->Tags.Remove(TEXT("Player"));
			Speaker->GetCharacterMovement()->DisableMovement();
			Speaker->AttachToActor(&Set, FAttachmentTransformRules::KeepWorldTransform);
			Speaker->FinishSpawning(Pose);
			if (UCountyCharacterAppearanceComponent* Appearance = Speaker->GetAppearanceComponent())
			{
				Appearance->ApplyCustomizationIndices(Body, Face, Hair, Shirt, Pants, Shoes, Hat, false, Outfit);
				TintSpeakerClothing(Appearance, ShirtColor, PantsColor);
			}
			if (SeatedAnimation && Speaker->GetMesh())
			{
				Speaker->GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				Speaker->GetMesh()->SetAnimation(SeatedAnimation);
				Speaker->GetMesh()->Play(true);
			}
		}
	}

	UMaterialInterface* MakeOpeningTint(UObject* Outer, UMaterialInterface* BaseMat, const FLinearColor& Color)
	{
		if (!BaseMat)
		{
			return nullptr;
		}
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat, Outer))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
			Mat->SetVectorParameterValue(TEXT("BaseColor"), Color);
			return Mat;
		}
		return BaseMat;
	}

	// Multi-part mahogany funeral casket with stepped base, domed vault lid, brass pilasters,
	// swing-bar side handles, cream satin pillow/trim seam, nameplate, and draped church bier.
	void BuildHardwoodCasket(AActor& Set, UStaticMesh* Cube, UStaticMesh* Cylinder, UStaticMesh* Sphere,
		UStaticMesh* Flowers, UMaterialInterface* BasicMat, UMaterialInterface* FallbackWood,
		UMaterialInterface* FallbackBrass, UMaterialInterface* FallbackCream, const float CenterX, const float CenterY)
	{
		UMaterialInterface* Mahogany = MakeOpeningTint(&Set, BasicMat, FLinearColor(0.145f, 0.036f, 0.020f, 1.f));
		UMaterialInterface* MahoganyDark = MakeOpeningTint(&Set, BasicMat, FLinearColor(0.088f, 0.022f, 0.012f, 1.f));
		UMaterialInterface* BrassMat = FallbackBrass ? FallbackBrass : MakeOpeningTint(&Set, BasicMat, FLinearColor(0.84f, 0.65f, 0.24f, 1.f));
		UMaterialInterface* SatinCream = MakeOpeningTint(&Set, BasicMat, FLinearColor(0.95f, 0.90f, 0.80f, 1.f));
		UMaterialInterface* BierCloth = MakeOpeningTint(&Set, BasicMat, FLinearColor(0.042f, 0.044f, 0.052f, 1.f));
		UMaterialInterface* WoodUse = Mahogany ? Mahogany : FallbackWood;
		UMaterialInterface* WoodDarkUse = MahoganyDark ? MahoganyDark : FallbackWood;
		UMaterialInterface* CreamUse = SatinCream ? SatinCream : FallbackCream;
		const FRotator AlongY(0.f, 0.f, 90.f);

		// Draped church bier / catafalque with brass corner casters
		ACountyRegionalAirport::AddMesh(Set, Cube, BierCloth, FVector(CenterX, CenterY, 17.f), FVector(0.76f, 1.72f, 0.30f));
		ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX, CenterY, 32.f), FVector(0.79f, 1.76f, 0.025f));
		for (const float CX : {-34.f, 34.f})
		{
			for (const float CY : {-80.f, 80.f})
			{
				ACountyRegionalAirport::AddMesh(Set, Cylinder, BrassMat, FVector(CenterX + CX, CenterY + CY, 2.5f), FVector(0.08f, 0.08f, 0.05f));
			}
		}

		// Two-tier stepped mahogany plinth / lower base molding
		ACountyRegionalAirport::AddMesh(Set, Cube, WoodDarkUse, FVector(CenterX, CenterY, 36.f), FVector(0.84f, 2.18f, 0.065f));
		ACountyRegionalAirport::AddMesh(Set, Cube, WoodUse, FVector(CenterX, CenterY, 41.f), FVector(0.79f, 2.10f, 0.05f));
		// Main hardwood casket shell + thin brass gasket seam trim
		ACountyRegionalAirport::AddMesh(Set, Cube, WoodUse, FVector(CenterX, CenterY, 56.f), FVector(0.74f, 2.02f, 0.28f));
		ACountyRegionalAirport::AddMesh(Set, Cube, WoodDarkUse, FVector(CenterX, CenterY, 71.f), FVector(0.80f, 2.12f, 0.055f));
		// Cream satin interior liner peeking cleanly around the parted upper rim seam + head pillow contour
		ACountyRegionalAirport::AddMesh(Set, Cube, CreamUse, FVector(CenterX, CenterY, 74.2f), FVector(0.75f, 2.04f, 0.024f));
		ACountyRegionalAirport::AddMesh(Set, Sphere, CreamUse, FVector(CenterX, CenterY - 62.f, 75.5f), FVector(0.56f, 0.42f, 0.09f));
		ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX, CenterY, 75.6f), FVector(0.815f, 2.135f, 0.014f));

		// Domed hardwood cap vault (longitudinal barrel cylinder along Y + rounded ends + crown ridge)
		ACountyRegionalAirport::AddMesh(Set, Cylinder, WoodUse, FVector(CenterX, CenterY, 76.f), FVector(0.76f, 0.34f, 1.98f), AlongY);
		for (const float EndY : {-99.f, 99.f})
		{
			ACountyRegionalAirport::AddMesh(Set, Sphere, WoodUse, FVector(CenterX, CenterY + EndY, 76.f), FVector(0.76f, 0.16f, 0.34f));
		}
		ACountyRegionalAirport::AddMesh(Set, Cube, WoodDarkUse, FVector(CenterX, CenterY, 92.f), FVector(0.24f, 1.78f, 0.035f));

		// Corner brass pilasters with plinths and decorative top finials
		for (const float PX : {-38.f, 38.f})
		{
			for (const float PY : {-102.f, 102.f})
			{
				ACountyRegionalAirport::AddMesh(Set, Cylinder, BrassMat, FVector(CenterX + PX, CenterY + PY, 56.f), FVector(0.085f, 0.085f, 0.38f));
				ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX + PX, CenterY + PY, 39.f), FVector(0.11f, 0.11f, 0.05f));
				ACountyRegionalAirport::AddMesh(Set, Sphere, BrassMat, FVector(CenterX + PX, CenterY + PY, 77.f), FVector(0.09f, 0.09f, 0.09f));
			}
		}

		// Brass swing-bar side handles (3 mounting lugs + full horizontal bar + capped ends) on both sides
		for (const float SideSign : {-1.f, 1.f})
		{
			const float BarX = CenterX + SideSign * 42.5f;
			ACountyRegionalAirport::AddMesh(Set, Cylinder, BrassMat, FVector(BarX, CenterY, 55.f), FVector(0.036f, 0.036f, 1.66f), AlongY);
			for (const float EndCapY : {-84.f, 84.f})
			{
				ACountyRegionalAirport::AddMesh(Set, Sphere, BrassMat, FVector(BarX, CenterY + EndCapY, 55.f), FVector(0.052f));
			}
			for (const float LugY : {-62.f, 0.f, 62.f})
			{
				ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX + SideSign * 39.5f, CenterY + LugY, 58.f), FVector(0.065f, 0.08f, 0.065f));
			}
			// Brass engraved nameplate plaque centered on lower side molding
			ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX + SideSign * 37.8f, CenterY, 48.f), FVector(0.015f, 0.34f, 0.085f));
		}
		// Front-facing brass nameplate plaque & floral spray atop foot-end of domed lid
		ACountyRegionalAirport::AddMesh(Set, Cube, BrassMat, FVector(CenterX, CenterY - 102.f, 56.f), FVector(0.32f, 0.018f, 0.09f));
		if (Flowers)
		{
			ACountyRegionalAirport::AddMesh(Set, Flowers, nullptr, FVector(CenterX, CenterY + 42.f, 94.f), FVector(0.42f, 0.38f, 0.25f));
		}
	}
}

ACountyOpeningSequence::ACountyOpeningSequence()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ACountyOpeningSequence::SetViewer(APlayerController& Player)
{
	Viewer = &Player;
}

void ACountyOpeningSequence::ApplyLightingMood(const bool bDaylight)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		if (UDirectionalLightComponent* Sun = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
		{
			if (bDaylight)
			{
				It->SetActorRotation(FRotator(-38.f, -35.f, 0.f));
				Sun->SetIntensity(9.5f);
				Sun->SetLightColor(FLinearColor(1.f, 0.96f, 0.89f));
			}
			else
			{
				// Readable moonlit dusk instead of pitch-black void.
				It->SetActorRotation(FRotator(-22.f, -140.f, 0.f));
				Sun->SetIntensity(0.75f);
				Sun->SetLightColor(FLinearColor(0.55f, 0.68f, 1.f));
			}
		}
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (USkyLightComponent* Sky = It->GetLightComponent())
		{
			Sky->SetIntensity(bDaylight ? 1.45f : 0.42f);
			Sky->RecaptureSky();
		}
	}
	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (UExponentialHeightFogComponent* Fog = It->GetComponent())
		{
			Fog->SetFogDensity(bDaylight ? 0.004f : 0.012f);
			Fog->SetFogInscatteringColor(bDaylight
				? FLinearColor(0.55f, 0.72f, 0.95f)
				: FLinearColor(0.05f, 0.08f, 0.16f));
		}
	}
}

bool ACountyOpeningSequence::Start(APlayerController& Player)
{
	Viewer = &Player;
	VisitorPawn = Player.GetPawn();
	if (APawn* Visitor = VisitorPawn.Get())
	{
		Visitor->SetActorHiddenInGame(true);
	}
	for (TActorIterator<ATP_VehicleAdvPawn> It(GetWorld()); It; ++It)
	{
		ATP_VehicleAdvPawn* Vehicle = *It;
		if (IsValid(Vehicle) && !Vehicle->ActorHasTag(TEXT("OpeningTaxi")))
		{
			Vehicle->SetActorHiddenInGame(true);
			Vehicle->SetActorEnableCollision(false);
			Vehicle->SetActorTickEnabled(false);
		}
	}
	Camera = GetWorld()->SpawnActor<ACameraActor>();
	MakeOverlay(Player);
	BuildSets();
	if (!Camera || !Sets || !LawyerInterior || !CoachSet || !Coach || !CinematicAirport
		|| !AccidentRoad || !AccidentCar || !AccidentDeer || !AccidentPolice)
	{
		UE_LOG(LogTP_VehicleAdv, Error,
			TEXT("CountyOpening: cinematic setup failed (camera=%d sets=%d lawyer=%d coachSet=%d coach=%d airport=%d road=%d car=%d deer=%d police=%d)."),
			IsValid(Camera), IsValid(Sets), IsValid(LawyerInterior), IsValid(CoachSet), IsValid(Coach),
			IsValid(CinematicAirport), IsValid(AccidentRoad), IsValid(AccidentCar), IsValid(AccidentDeer), IsValid(AccidentPolice));
		return false;
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: crash, phone, funeral, lawyer, coach, and airport film is starting."));
	Player.SetViewTarget(Camera);
	StartShot(0);
	SetActorTickEnabled(true);
	return true;
}

void ACountyOpeningSequence::ShowHomeBathroom(APlayerController& Player, ACountyRegionalAirport& Airport)
{
	if (HomeBathroom && Camera)
	{
		return;
	}
	const FVector Home = Airport.ToWorld(FVector(-2200, -5000, 18));
	HomeBathroom = CreateSet(*GetWorld(), *this, Home);
	Camera = GetWorld()->SpawnActor<ACameraActor>();
	if (!HomeBathroom || !Camera)
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Porcelain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Porcelain.MI_TownHall_Porcelain"));
	UMaterialInterface* Wood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Walnut.MI_TownHall_Walnut"));
	UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Materials/MI_CountyDarkMetal.MI_CountyDarkMetal"));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(0, 0, -12), FVector(5, 4, .24));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(0, 180, 150), FVector(5, .25, 3));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(-240, 0, 150), FVector(.25, 4, 3));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(240, 0, 150), FVector(.25, 4, 3));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(62, 131, 48), FVector(2.5, .82, .96));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(62, 131, 101), FVector(2.59, .91, .1));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(88, 160, 186), FVector(1.8, .09, 1.48));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(88, 154, 186), FVector(1.69, .04, 1.37));
	UPointLightComponent* Light = NewObject<UPointLightComponent>(HomeBathroom);
	Light->SetupAttachment(HomeBathroom->GetRootComponent());
	Light->SetRelativeLocation(FVector(48, 54, 235));
	Light->SetIntensity(1750.f);
	Light->SetAttenuationRadius(520.f);
	Light->SetLightColor(FLinearColor(.96f, .86f, .72f));
	Light->RegisterComponent();

	if (ATP_ThirdPersonCharacter* Visitor = Cast<ATP_ThirdPersonCharacter>(Player.GetPawn()))
	{
		Visitor->SetActorLocationAndRotation(Home + FVector(88, 48, 92), FRotator(0, 90, 0), false, nullptr,
			ETeleportType::TeleportPhysics);
		Visitor->SetActorHiddenInGame(false);
		Visitor->GetCharacterMovement()->StopMovementImmediately();
	}
	Camera->SetActorLocationAndRotation(Home + FVector(88, -95, 162), FRotator(-6.f, 90.f, 0.f));
	Camera->GetCameraComponent()->SetFieldOfView(46.f);
	Player.SetViewTarget(Camera);
}

void UCountyOpeningOverlay::HandleSkipAudioClicked()
{
	OnSkipAudioClicked.ExecuteIfBound();
}

void ACountyOpeningSequence::MakeOverlay(APlayerController& Player)
{
	if (Overlay)
	{
		return;
	}
	UCountyOpeningOverlay* TypedOverlay = CreateWidget<UCountyOpeningOverlay>(&Player, UCountyOpeningOverlay::StaticClass());
	Overlay = TypedOverlay;
	if (!TypedOverlay || !TypedOverlay->WidgetTree)
	{
		return;
	}
	UCanvasPanel* Root = TypedOverlay->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	TypedOverlay->WidgetTree->RootWidget = Root;
	CaptionPanel = TypedOverlay->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	CaptionPanel->SetBrushColor(FLinearColor(.04f, .06f, .08f, .86f));
	CaptionPanel->SetPadding(FMargin(28, 12));
	CaptionPanel->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(CaptionPanel);
	PanelSlot->SetAnchors(FAnchors(.5f, .96f, .5f, .96f));
	PanelSlot->SetAlignment(FVector2D(.5f, 1.f));
	PanelSlot->SetSize(FVector2D(860.f, 120.f));
	UVerticalBox* Lines = TypedOverlay->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	CaptionPanel->SetContent(Lines);
	Caption = TypedOverlay->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Caption->SetJustification(ETextJustify::Center);
	Caption->SetAutoWrapText(true);
	Lines->AddChildToVerticalBox(Caption);
	Detail = TypedOverlay->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Detail->SetJustification(ETextJustify::Center);
	Detail->SetAutoWrapText(true);
	Lines->AddChildToVerticalBox(Detail);

	SkipAudioButton = TypedOverlay->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	SkipAudioButton->SetBackgroundColor(FLinearColor(0.84f, 0.56f, 0.14f, 0.96f));
	SkipAudioLabel = TypedOverlay->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SkipAudioLabel->SetText(LOCTEXT("SkipAudioBtn", "Skip Audio [X]"));
	SkipAudioLabel->SetJustification(ETextJustify::Center);
	SkipAudioLabel->SetColorAndOpacity(FSlateColor(FLinearColor(0.05f, 0.05f, 0.06f, 1.0f)));
	SkipAudioButton->SetContent(SkipAudioLabel);
	SkipAudioButton->OnClicked.AddDynamic(TypedOverlay, &UCountyOpeningOverlay::HandleSkipAudioClicked);
	TypedOverlay->OnSkipAudioClicked.BindLambda([this]() { OnSkipAudioRequested.ExecuteIfBound(); });
	SkipAudioButton->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* SkipSlot = Root->AddChildToCanvas(SkipAudioButton);
	SkipSlot->SetAnchors(FAnchors(0.97f, 0.95f, 0.97f, 0.95f));
	SkipSlot->SetAlignment(FVector2D(1.0f, 1.0f));
	SkipSlot->SetSize(FVector2D(196.f, 48.f));

	TypedOverlay->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	TypedOverlay->AddToViewport(27);
}

void ACountyOpeningSequence::SetSkipAudioVisible(const bool bVisible, const FText& ButtonLabel)
{
	if (!Overlay && Viewer.IsValid())
	{
		MakeOverlay(*Viewer.Get());
	}
	if (SkipAudioButton)
	{
		SkipAudioButton->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (SkipAudioLabel && !ButtonLabel.IsEmpty())
	{
		SkipAudioLabel->SetText(ButtonLabel);
	}
}

void ACountyOpeningSequence::ShowObjective(const FText& Goal, const FText& Action)
{
	if (!Overlay && Viewer.IsValid())
	{
		MakeOverlay(*Viewer.Get());
	}
	if (CaptionPanel)
	{
		CaptionPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		Caption->SetText(Goal);
		Detail->SetText(Action);
		Detail->SetVisibility(Action.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void ACountyOpeningSequence::HideOverlay()
{
	if (CaptionPanel)
	{
		CaptionPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (SkipAudioButton)
	{
		SkipAudioButton->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void ACountyOpeningSequence::BuildSets()
{
	Sets = CreateSet(*GetWorld(), *this, FuneralOrigin);
	LawyerInterior = CreateSet(*GetWorld(), *this, LawyerInteriorOrigin);
	CoachSet = CreateSet(*GetWorld(), *this, CoachSetOrigin);
	Coach = CreateSet(*GetWorld(), *this, CoachSetOrigin + FVector(-2800.f, 0.f, 0.f));
	FActorSpawnParameters AirportSpawn;
	AirportSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CinematicAirport = GetWorld()->SpawnActor<ACountyRegionalAirport>(SecondAirportOrigin, FRotator::ZeroRotator,
		AirportSpawn);
	if (!Sets || !LawyerInterior || !CoachSet || !Coach || !CinematicAirport)
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* SportsCar = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
	UStaticMesh* SportsCarGlass = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Glass.SM_SportsCar_Glass"));
	UStaticMesh* SportsCarWheel = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"));
	UMaterialInterface* SportsCarWheelMaterial = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Vehicles/SportsCar/Materials/MI_SportsCar_Wheel.MI_SportsCar_Wheel"));
	UStaticMesh* BusMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/County/Opening/Vehicles/SM_CountyGreyhoundBus.SM_CountyGreyhoundBus"));
	UStaticMesh* PhoneMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/County/Phone/SM_CountyPhone.SM_CountyPhone"));
	UMaterialInterface* Wood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Walnut.MI_TownHall_Walnut"));
	UMaterialInterface* Stone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Limestone.MI_TownHall_Limestone"));
	UMaterialInterface* Plaster = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Plaster.MI_TownHall_Plaster"));
	UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Materials/MI_CountyDarkMetal.MI_CountyDarkMetal"));
	UMaterialInterface* White = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Porcelain.MI_TownHall_Porcelain"));
	UMaterialInterface* Brass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Brass.MI_TownHall_Brass"));
	UMaterialInterface* Asphalt = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/SM_Roads_05/Materials/Roads_05/MT00036-Asphalt/MI_MT00036_Asphalt.MI_MT00036_Asphalt"));
	UMaterialInterface* GrassGround = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/County/Materials/M_CountyGrassGround.M_CountyGrassGround"));
	UStaticMesh* Flowers = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Foliage_Vol01/Meshs/SM_Bush_Flower1.SM_Bush_Flower1"));
	UAnimSequence* DriverPose = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn.AS_QuaterniusDrivingLoop_Quinn"));

	// ---- SHOT 1: Enclosed Bathroom + Real County Phone Prop ----
	HomeBathroom = CreateSet(*GetWorld(), *this, BathroomOrigin);
	if (HomeBathroom)
	{
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, White, FVector(0, 0, -12), FVector(5.2, 4.4, .24));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Plaster, FVector(0, 185, 155), FVector(5.2, .24, 3.1));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Plaster, FVector(-255, 0, 155), FVector(.24, 4.4, 3.1));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Plaster, FVector(255, 0, 155), FVector(.24, 4.4, 3.1));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Plaster, FVector(0, 0, 310), FVector(5.2, 4.4, .2));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(62, 131, 48), FVector(2.8, .86, .96));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, White, FVector(62, 131, 101), FVector(2.9, .95, .10));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(88, 162, 186), FVector(1.85, .09, 1.48));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(88, 156, 186), FVector(1.73, .04, 1.36));
		if (PhoneMesh)
		{
			// Exact bounds: min Z = -0.72 cm; scale 2.4x rests cleanly on counter top (Z=106).
			BathroomPhone = ACountyRegionalAirport::AddMesh(*HomeBathroom, PhoneMesh, nullptr,
				FVector(-20.f, 118.f, 107.8f), FVector(2.4f), FRotator(0.f, 22.f, 0.f));
		}
		else
		{
			BathroomPhone = ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal,
				FVector(-20.f, 118.f, 108.f), FVector(.28f, .16f, .025f), FRotator(0.f, 22.f, 0.f));
		}
		UPointLightComponent* BathroomLight = NewObject<UPointLightComponent>(HomeBathroom);
		BathroomLight->SetupAttachment(HomeBathroom->GetRootComponent());
		BathroomLight->SetRelativeLocation(FVector(20, 48, 240));
		BathroomLight->SetIntensity(1850.f);
		BathroomLight->SetAttenuationRadius(620.f);
		BathroomLight->SetLightColor(FLinearColor(.96f, .86f, .72f));
		BathroomLight->RegisterComponent();
	}

	// ---- SHOT 0: Parents' Mountain Road Crash + Deer + Seamless Cliff ----
	AccidentCar = CreateSet(*GetWorld(), *this, CrashSetOrigin);
	AccidentRoad = CreateSet(*GetWorld(), *this, CrashSetOrigin);
	AccidentDeer = CreateSet(*GetWorld(), *this, CrashSetOrigin + FVector(520, 320, 0));
	AccidentPolice = CreateSet(*GetWorld(), *this, CrashSetOrigin + FVector(-1450, -170, 0));
	AccidentCarWheels.Reset();
	AccidentPoliceWheels.Reset();
	if (AccidentCar && AccidentDeer && AccidentPolice && AccidentRoad && SportsCar)
	{
		// Exact bounds: SM_SportsCar min Z=-2.42, wheels min/max Z=±39.27 (axle already along Y!).
		ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCar, nullptr, FVector(0, 0, 18), FVector(1.0f));
		ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCar, nullptr, FVector(0, 0, 18), FVector(1.0f));
		if (SportsCarGlass)
		{
			ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCarGlass, nullptr, FVector(0, 0, 18), FVector(1.0f));
			ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCarGlass, nullptr, FVector(0, 0, 18), FVector(1.0f));
		}
		if (SportsCarWheel)
		{
			// Upright wheels! Axle is along Y so Yaw=180 flips the left rim outward (NO Roll=90!).
			const FVector WheelOffsets[] = {
				FVector(142.f, -86.f, SportsWheelRadiusCm),
				FVector(142.f,  86.f, SportsWheelRadiusCm),
				FVector(-138.f, -86.f, SportsWheelRadiusCm),
				FVector(-138.f,  86.f, SportsWheelRadiusCm),
			};
			for (const FVector& WheelLoc : WheelOffsets)
			{
				const FRotator UprightRot(0.f, WheelLoc.Y < 0.f ? 180.f : 0.f, 0.f);
				if (UStaticMeshComponent* W = ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCarWheel,
					SportsCarWheelMaterial, WheelLoc, FVector(1.0f), UprightRot))
				{
					AccidentCarWheels.Add(W);
				}
				if (UStaticMeshComponent* PW = ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCarWheel,
					SportsCarWheelMaterial, WheelLoc, FVector(1.0f), UprightRot))
				{
					AccidentPoliceWheels.Add(PW);
				}
			}
		}
		AccidentPolice->SetActorHiddenInGame(true);
		for (const float Side : {-56.f, 56.f})
		{
			ACountyRegionalAirport::AddMesh(*AccidentPolice, Cube, Metal,
				FVector(-12.f, Side, 134.f), FVector(.40f, .18f, .07f));
			ACountyRegionalAirport::AddMesh(*AccidentPolice, Cube, Side < 0.f ? Brass : White,
				FVector(-12.f, Side, 144.f), FVector(.18f, .14f, .05f));
		}
		PoliceBeacon = NewObject<UPointLightComponent>(AccidentPolice);
		PoliceBeacon->SetupAttachment(AccidentPolice->GetRootComponent());
		PoliceBeacon->SetRelativeLocation(FVector(-18.f, 0.f, 175.f));
		PoliceBeacon->SetIntensity(0.f);
		PoliceBeacon->SetAttenuationRadius(1100.f);
		PoliceBeacon->RegisterComponent();

		for (const float Side : {-63.f, 63.f})
		{
			USpotLightComponent* Headlight = NewObject<USpotLightComponent>(AccidentCar);
			Headlight->SetupAttachment(AccidentCar->GetRootComponent());
			Headlight->SetRelativeLocation(FVector(238, Side, 66));
			Headlight->SetRelativeRotation(FRotator(-6.f, 0.f, 0.f));
			Headlight->SetIntensity(68000.f);
			Headlight->SetAttenuationRadius(3600.f);
			Headlight->SetOuterConeAngle(36.f);
			Headlight->RegisterComponent();
		}
		// Warm interior cabin dome light so Father and Mother read clearly through windshield glass.
		UPointLightComponent* CabinLight = NewObject<UPointLightComponent>(AccidentCar);
		CabinLight->SetupAttachment(AccidentCar->GetRootComponent());
		CabinLight->SetRelativeLocation(FVector(-8.f, 0.f, 118.f));
		CabinLight->SetIntensity(360.f);
		CabinLight->SetAttenuationRadius(260.f);
		CabinLight->SetLightColor(FLinearColor(1.f, 0.85f, 0.62f));
		CabinLight->SetCastShadows(false);
		CabinLight->RegisterComponent();

		BuildArticulatedDeer(*AccidentDeer);

		// Continuous straight highway stretching into the distance (NO cliff straight ahead!)
		// plus a steep wooded SIDE embankment dropping off Y < -440!
		if (Plane)
		{
			// Intact straight highway from X=-4800 to X=+6000
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, Asphalt,
				FVector(600.f, 0.f, 0.f), FVector(108.f, 8.8f, 1.f));
			// Level shoulder & forest floor on the +Y (right/far) side of the highway
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, GrassGround,
				FVector(600.f, 2400.f, -6.f), FVector(120.f, 40.f, 1.f));
			// Steep wooded SIDE embankment dropping from Y=-440 down to Y=-2840
			const float BankRun = 2400.f;
			const float BankDrop = BankRun * FMath::Tan(FMath::DegreesToRadians(BankSlopeDeg));
			const float BankWidth = FMath::Sqrt(BankRun * BankRun + BankDrop * BankDrop);
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, GrassGround,
				FVector(600.f, BankEdgeY - BankRun * 0.5f, -BankDrop * 0.5f - 6.f),
				FVector(120.f, BankWidth / 100.f, 1.f), FRotator(0.f, 0.f, -BankSlopeDeg));
			// Ravine floor below the side embankment
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, GrassGround,
				FVector(600.f, BankEdgeY - BankRun - 1600.f, -BankDrop - 6.f),
				FVector(130.f, 34.f, 1.f));
		}
		for (int32 X = -4200; X <= 5400; X += 520)
		{
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Cube, White,
				FVector(static_cast<float>(X), 0.f, 1.f), FVector(2.2f, .09f, .02f));
		}
		// Intact far-side guardrail (+Y=+440) and broken near-side guardrail (-Y=-440) opening where car skids off!
		ACountyRegionalAirport::AddMesh(*AccidentRoad, Cube, Metal, FVector(600.f, 445.f, 62.f), FVector(108.f, .08f, .16f));
		ACountyRegionalAirport::AddMesh(*AccidentRoad, Cube, Metal, FVector(-2200.f, -445.f, 62.f), FVector(52.f, .08f, .16f));
		ACountyRegionalAirport::AddMesh(*AccidentRoad, Cube, Metal, FVector(3700.f, -445.f, 62.f), FVector(45.f, .08f, .16f));
		UStaticMesh* CliffRocks[] = {
			LoadObject<UStaticMesh>(nullptr, TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock01.SM_CountyForest_Rock01")),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock02.SM_CountyForest_Rock02")),
			LoadObject<UStaticMesh>(nullptr, TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock03.SM_CountyForest_Rock03")),
		};
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float RX = 180.f + Index * 420.f;
			const float RY = -920.f - (Index % 3) * 410.f;
			const float RZ = GetSideBankZ(RY);
			if (UStaticMesh* Rock = CliffRocks[Index % 3])
			{
				ACountyRegionalAirport::AddMesh(*AccidentRoad, Rock, nullptr,
					FVector(RX, RY, RZ - 35.f), FVector(1.8f + (Index % 2) * 0.45f), FRotator(0.f, Index * 47.f, 0.f));
			}
		}
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const float X = -3200.f + Index * 720.f;
			const TCHAR* TreePath = (Index % 2 == 0)
				? TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_04.SM_CountyTree_04")
				: TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_07.SM_CountyTree_07");
			if (UStaticMesh* Tree = LoadObject<UStaticMesh>(nullptr, TreePath))
			{
				for (const float Side : {-1.f, 1.f})
				{
					ACountyRegionalAirport::AddMesh(*AccidentRoad, Tree, nullptr,
						FVector(X, Side * (860.f + (Index % 3) * 140.f), -6.f),
						FVector(1.08f + (Index % 2) * 0.14f), FRotator(0.f, Index * 23.f, 0.f));
				}
			}
		}
		NightFillLight = NewObject<UPointLightComponent>(AccidentRoad);
		NightFillLight->SetupAttachment(AccidentRoad->GetRootComponent());
		NightFillLight->SetRelativeLocation(FVector(-300, -520, 620));
		NightFillLight->SetIntensity(24000.f);
		NightFillLight->SetAttenuationRadius(5200.f);
		NightFillLight->SetLightColor(FLinearColor(.68f, .78f, 1.f));
		NightFillLight->SetCastShadows(false);
		NightFillLight->RegisterComponent();
		NightRimLight = NewObject<UPointLightComponent>(AccidentRoad);
		NightRimLight->SetupAttachment(AccidentRoad->GetRootComponent());
		NightRimLight->SetRelativeLocation(FVector(1650, -780, 480));
		NightRimLight->SetIntensity(20000.f);
		NightRimLight->SetAttenuationRadius(4800.f);
		NightRimLight->SetLightColor(FLinearColor(.75f, .82f, 1.f));
		NightRimLight->SetCastShadows(false);
		NightRimLight->RegisterComponent();

		CrashImpactVFX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Variant_Combat/VFX/NS_Damage.NS_Damage"));
		UMaterialInterface* GlowMaterial = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));
		if (Sphere && GlowMaterial)
		{
			ExplosionFlash = ACountyRegionalAirport::AddMesh(*AccidentRoad, Sphere, GlowMaterial,
				FVector::ZeroVector, FVector(.01f), FRotator::ZeroRotator, false);
			WreckFire = ACountyRegionalAirport::AddMesh(*AccidentRoad, Sphere, GlowMaterial,
				FVector::ZeroVector, FVector(.01f), FRotator::ZeroRotator, false);
			if (ExplosionFlash)
			{
				if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(GlowMaterial, ExplosionFlash))
				{
					Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .24f, .03f, 1.f));
					ExplosionFlash->SetMaterial(0, Mat);
				}
				ExplosionFlash->SetVisibility(false);
			}
			if (WreckFire)
			{
				if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(GlowMaterial, WreckFire))
				{
					Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .08f, .008f, 1.f));
					WreckFire->SetMaterial(0, Mat);
				}
				WreckFire->SetVisibility(false);
			}
		}
		ExplosionLight = NewObject<UPointLightComponent>(AccidentRoad);
		ExplosionLight->SetupAttachment(AccidentRoad->GetRootComponent());
		ExplosionLight->SetIntensity(0.f);
		ExplosionLight->SetAttenuationRadius(2400.f);
		ExplosionLight->SetLightColor(FLinearColor(1.f, .28f, .04f));
		ExplosionLight->SetCastShadows(false);
		ExplosionLight->RegisterComponent();
		WreckFireLight = NewObject<UPointLightComponent>(AccidentRoad);
		WreckFireLight->SetupAttachment(AccidentRoad->GetRootComponent());
		WreckFireLight->SetIntensity(0.f);
		WreckFireLight->SetAttenuationRadius(1600.f);
		WreckFireLight->SetLightColor(FLinearColor(1.f, .22f, .03f));
		WreckFireLight->SetCastShadows(false);
		WreckFireLight->RegisterComponent();

		// Distinct Father & Mother skins seated cleanly inside the car cabin.
		StageSpeaker(*AccidentCar, FVector(-20.f, -32.f, 102.f), FRotator::ZeroRotator, 1, 1, 6, 3, 0, 0, 0,
			FLinearColor(0.14f, 0.28f, 0.18f), FLinearColor(0.16f, 0.18f, 0.22f),
			static_cast<int32>(ECountyCharacterOutfitPreset::Custom), DriverPose);
		StageSpeaker(*AccidentCar, FVector(-20.f,  32.f, 102.f), FRotator::ZeroRotator, 0, 2, 4, 2, 0, 0, 0,
			FLinearColor(0.48f, 0.13f, 0.18f), FLinearColor(0.18f, 0.20f, 0.26f),
			static_cast<int32>(ECountyCharacterOutfitPreset::Custom), DriverPose);
	}

	// ---- SHOT 2: Enclosed Funeral Chapel (4 walls + ceiling + balanced lighting) ----
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, FVector(0, 0, -12), FVector(16, 14, .24));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Plaster, FVector(0, 0, 355), FVector(16, 14, .22));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(0, 520, 175), FVector(16, .28, 3.6));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Plaster, FVector(-780, 0, 175), FVector(.28, 14, 3.6));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Plaster, FVector(780, 0, 175), FVector(.28, 14, 3.6));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Plaster, FVector(0, -680, 175), FVector(16, .28, 3.6));
	for (int32 Beam = -660; Beam <= 660; Beam += 110)
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(Beam, 500, 175), FVector(.08f, .18f, 3.4f));
	}
	// Podium angled squarely toward the pews & player (-Y): wide along X, tilted down toward -Y!
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(0, 290, 50), FVector(.86, .58, 1.0));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(0, 290, 102), FVector(1.0, .74, .10), FRotator(-9, 0, 0));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, White, FVector(0, 286, 109), FVector(.52, .38, .035), FRotator(-9, 0, 0));
	// Distinct Eulogist skin (different from Mother, Father, and Lawyer).
	StageSpeaker(*Sets, FVector(0, 355, 92), FRotator(0, -90, 0), 0, 5, 1, 1, 3, 0, 0,
		FLinearColor(0.08f, 0.08f, 0.10f), FLinearColor(0.06f, 0.06f, 0.08f));
	for (const FVector& Pos : {FVector(-260, -180, 290), FVector(260, 160, 290), FVector(0, -340, 260)})
	{
		UPointLightComponent* ChapelLight = NewObject<UPointLightComponent>(Sets);
		ChapelLight->SetupAttachment(Sets->GetRootComponent());
		ChapelLight->SetRelativeLocation(Pos);
		ChapelLight->SetIntensity(950.f);
		ChapelLight->SetAttenuationRadius(1250.f);
		ChapelLight->SetLightColor(FLinearColor(1.f, .88f, .74f));
		ChapelLight->SetCastShadows(false);
		ChapelLight->RegisterComponent();
	}
	UMaterialInterface* BasicShapeMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	for (const float X : {-125.f, 125.f})
	{
		BuildHardwoodCasket(*Sets, Cube, Cylinder, Sphere, Flowers, BasicShapeMat, Wood, Brass, White, X, 45.f);
	}

	// ---- SHOT 3A: Lawyer Exterior (Real Building in Bright Daylight) ----
	if (Plane)
	{
		ACountyRegionalAirport::AddMesh(*Sets, Plane, GrassGround,
			LawyerExteriorOrigin - FuneralOrigin + FVector(0.f, 0.f, -18.f), FVector(220.f, 220.f, 1.f),
			FRotator::ZeroRotator, false);
		ACountyRegionalAirport::AddMesh(*Sets, Plane, Stone,
			LawyerExteriorOrigin - FuneralOrigin + FVector(0.f, -450.f, -6.f), FVector(28.f, 26.f, 1.f),
			FRotator::ZeroRotator, false);
	}
	if (UClass* CourthouseClass = LoadClass<AActor>(nullptr,
		TEXT("/Game/Buildings04/Buildings/Bp_Building05.Bp_Building05_C")))
	{
		FActorSpawnParameters BuildingSpawn;
		BuildingSpawn.Owner = this;
		BuildingSpawn.ObjectFlags |= RF_Transient;
		BuildingSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LawyerBuilding = GetWorld()->SpawnActor<AActor>(CourthouseClass,
			LawyerExteriorOrigin, FRotator(0.f, 90.f, 0.f), BuildingSpawn);
		if (LawyerBuilding)
		{
			LawyerBuilding->SetActorScale3D(FVector(1.4f));
			LawyerBuilding->SetActorEnableCollision(false);
			// Clean sign plaque mounted high above the front entry roofline.
			ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood,
				LawyerExteriorOrigin - FuneralOrigin + FVector(0.f, -920.f, 610.f), FVector(6.2f, .22f, .95f),
				FRotator::ZeroRotator, false);
			ACountyRegionalAirport::AddSign(*Sets, TEXT("HARRIS & PIKE   |   ESTATE LAW"),
				LawyerExteriorOrigin - FuneralOrigin + FVector(0.f, -940.f, 610.f), 32.f, FacesCamera,
				FColor(242, 225, 178));
		}
	}

	// ---- SHOT 3B: Isolated Enclosed Lawyer's Office Interior (miles from bus stop!) ----
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(0, 0, -12), FVector(12, 10, .24));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Plaster, FVector(0, 0, 345), FVector(12.2, 10.2, .22));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Plaster, FVector(0, 480, 170), FVector(12.2, .24, 3.5));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Plaster, FVector(0, -480, 170), FVector(12.2, .24, 3.5));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Plaster, FVector(-590, 0, 170), FVector(.24, 10.2, 3.5));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Plaster, FVector(590, 0, 170), FVector(.24, 10.2, 3.5));
	// Walnut wainscoting along back wall + framed diplomas
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(0, 466, 62), FVector(11.6, .08, 1.24));
	for (const float Side : {-1.f, 1.f})
	{
		ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Brass, FVector(Side * 220.f, 462.f, 210.f), FVector(.95f, .04f, .72f), FRotator::ZeroRotator, false);
		ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, White, FVector(Side * 220.f, 458.f, 210.f), FVector(.82f, .03f, .60f), FRotator::ZeroRotator, false);
		// Client wingback chairs flanking the player view
		ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(Side * 240.f, -95.f, 38.f), FVector(.78f, .72f, .76f));
		ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(Side * 240.f, -95.f, 84.f), FVector(.84f, .78f, .09f));
	}
	// Executive walnut desk + estate folder + brass key + banker lamp
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(0, 65, 39), FVector(2.6, .95, .78));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, White, FVector(-30, 48, 80), FVector(.46, .30, .02));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Brass, FVector(18, 46, 82), FVector(.16, .04, .025), FRotator(0, -24, 0));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cylinder, Brass, FVector(8, 50, 82), FVector(.065, .065, .025));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cylinder, Brass, FVector(-95, 78, 98), FVector(.07, .07, .36));
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Sphere, Brass, FVector(-95, 78, 118), FVector(.16, .16, .11));
	// Tall bookcase with law volumes
	ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, Wood, FVector(415, 420, 125), FVector(2.2, .45, 2.5));
	for (int32 Shelf = 0; Shelf < 4; ++Shelf)
	{
		for (int32 Book = 0; Book < 6; ++Book)
		{
			const FLinearColor BookColors[] = {FLinearColor(.18f, .29f, .24f), FLinearColor(.44f, .19f, .12f),
				FLinearColor(.22f, .27f, .36f), FLinearColor(.66f, .47f, .22f), FLinearColor(.33f, .25f, .38f), FLinearColor(.42f, .35f, .20f)};
			if (UStaticMeshComponent* BookMesh = ACountyRegionalAirport::AddMesh(*LawyerInterior, Cube, White,
				FVector(340.f + Book * 28.f, 400.f, 52.f + Shelf * 48.f), FVector(.14f, .28f, .36f), FRotator::ZeroRotator, false))
			{
				if (UMaterialInstanceDynamic* BookMat = UMaterialInstanceDynamic::Create(White, BookMesh))
				{
					BookMat->SetVectorParameterValue(TEXT("BaseColor"), BookColors[Book]);
					BookMat->SetVectorParameterValue(TEXT("Color"), BookColors[Book]);
					BookMesh->SetMaterial(0, BookMat);
				}
			}
		}
	}
	// Distinct male Estate Lawyer skin standing squarely on floor behind desk!
	StageSpeaker(*LawyerInterior, FVector(0.f, 175.f, 92.f), FRotator(0.f, -90.f, 0.f), 1, 8, 7, 1, 3, 0, 0,
		FLinearColor(0.09f, 0.16f, 0.30f), FLinearColor(0.08f, 0.10f, 0.14f));
	for (const FVector& Pos : {FVector(-160, -140, 265), FVector(180, 160, 265)})
	{
		UPointLightComponent* OfficeLight = NewObject<UPointLightComponent>(LawyerInterior);
		OfficeLight->SetupAttachment(LawyerInterior->GetRootComponent());
		OfficeLight->SetRelativeLocation(Pos);
		OfficeLight->SetIntensity(1150.f);
		OfficeLight->SetAttenuationRadius(1200.f);
		OfficeLight->SetLightColor(FLinearColor(1.f, .90f, .76f));
		OfficeLight->SetCastShadows(false);
		OfficeLight->RegisterComponent();
	}

	// ---- SHOT 4: Daytime Greyhound Coach Highway (STATIC scenery, MOVING Blender bus!) ----
	if (Plane)
	{
		ACountyRegionalAirport::AddMesh(*CoachSet, Plane, GrassGround, FVector(0, 0, -12), FVector(450.f, 450.f, 1.f),
			FRotator::ZeroRotator, false);
		ACountyRegionalAirport::AddMesh(*CoachSet, Plane, Asphalt, FVector(0, 0, 0), FVector(220.f, 9.5f, 1.f),
			FRotator::ZeroRotator, false);
	}
	for (int32 X = -4500; X <= 4500; X += 620)
	{
		ACountyRegionalAirport::AddMesh(*CoachSet, Cube, White, FVector(static_cast<float>(X), 0.f, 1.f), FVector(2.4f, .10f, .02f));
	}
	// Paved sidewalk curb + modern bus shelter canopy + bench + sign + trees
	ACountyRegionalAirport::AddMesh(*CoachSet, Cube, Stone, FVector(0, 560, 8), FVector(32.f, 3.2f, .24f), FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddMesh(*CoachSet, Cube, Metal, FVector(0, 680, 185), FVector(14.f, .28f, 3.5f), FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddMesh(*CoachSet, Cube, Metal, FVector(0, 540, 355), FVector(14.4f, 3.2f, .18f), FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddMesh(*CoachSet, Cube, Wood, FVector(0, 610, 50), FVector(4.6f, .72f, .16f), FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddSign(*CoachSet, TEXT("DEPARTURES   /   AIRPORT EXPRESS"), FVector(0, 662, 290), 34.f, FacesCamera,
		FColor(240, 240, 240));
	for (const FVector& TreePos : {FVector(-1400, 1080, -8), FVector(1350, 1140, -8), FVector(-2600, 1450, -8), FVector(2500, 1480, -8),
		FVector(-750, 2200, -8), FVector(850, 2400, -8)})
	{
		const TCHAR* TreePath = TreePos.X < 0.f
			? TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_04.SM_CountyTree_04")
			: TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_07.SM_CountyTree_07");
		if (UStaticMesh* Tree = LoadObject<UStaticMesh>(nullptr, TreePath))
		{
			ACountyRegionalAirport::AddMesh(*CoachSet, Tree, nullptr, TreePos, FVector(1.18f),
				FRotator(0.f, TreePos.X * 0.03f, 0.f), false);
		}
	}

	if (BusMesh)
	{
		// Blender-authored highway coach (1239 x 318 x 365 cm, +X forward, tires at Z=0).
		ACountyRegionalAirport::AddMesh(*Coach, BusMesh, nullptr, FVector::ZeroVector, FVector(1.0f), FRotator::ZeroRotator, false);
		// Add 6 spinning tire rims tucked cleanly INSIDE the ±127 cm coach hull wheel wells
		// matching SM_CountyGreyhoundBus exact axle X positions (365, -255, -405) and wheel radius 51 cm!
		if (UStaticMesh* TireWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel")))
		{
			struct FBusAxle { float X; float HalfTrack; };
			const FBusAxle Axles[] = { {365.f, 108.f}, {-255.f, 104.f}, {-405.f, 108.f} };
			for (const FBusAxle& Axle : Axles)
			{
				for (const float Sign : {-1.f, 1.f})
				{
					const FRotator RimRot(0.f, Sign < 0.f ? 180.f : 0.f, 0.f);
					if (UStaticMeshComponent* BW = ACountyRegionalAirport::AddMesh(*Coach, TireWheel, nullptr,
						FVector(Axle.X, Sign * Axle.HalfTrack, 50.f), FVector(1.25f, 0.85f, 1.25f), RimRot, false))
					{
						BusWheels.Add(BW);
					}
				}
			}
		}
	}
	else
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("CountyOpening: missing Blender coach mesh SM_CountyGreyhoundBus."));
		ACountyRegionalAirport::AddMesh(*Coach, Cube, White, FVector(0, 0, 150), FVector(12, 2.5, 3));
	}
	Coach->SetActorHiddenInGame(true);
}

void ACountyOpeningSequence::BuildArticulatedDeer(AActor& DeerActor)
{
	USceneComponent* Root = DeerActor.GetRootComponent();
	if (!Root)
	{
		return;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube || !Sphere || !Cylinder)
	{
		return;
	}

	UMaterialInterface* FurCoat = MakeOpeningTint(&DeerActor, BasicMat, FLinearColor(0.36f, 0.22f, 0.12f, 1.f));
	UMaterialInterface* FurBelly = MakeOpeningTint(&DeerActor, BasicMat, FLinearColor(0.84f, 0.78f, 0.68f, 1.f));
	UMaterialInterface* FurDark = MakeOpeningTint(&DeerActor, BasicMat, FLinearColor(0.08f, 0.06f, 0.05f, 1.f));
	UMaterialInterface* TailWhite = MakeOpeningTint(&DeerActor, BasicMat, FLinearColor(0.95f, 0.94f, 0.90f, 1.f));
	UMaterialInterface* AntlerBone = MakeOpeningTint(&DeerActor, BasicMat, FLinearColor(0.76f, 0.70f, 0.56f, 1.f));

	auto AddPart = [&DeerActor](USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Mat,
		const FVector& Loc, const FVector& Scale, const FRotator& Rot = FRotator::ZeroRotator) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(&DeerActor);
		Comp->SetupAttachment(Parent);
		Comp->SetStaticMesh(Mesh);
		if (Mat)
		{
			Comp->SetMaterial(0, Mat);
		}
		Comp->SetRelativeLocationAndRotation(Loc, Rot);
		Comp->SetRelativeScale3D(Scale);
		Comp->SetCollisionProfileName(TEXT("NoCollision"));
		Comp->SetCanEverAffectNavigation(false);
		Comp->RegisterComponent();
		return Comp;
	};

	DeerHipPivots.Reset();
	DeerKneePivots.Reset();

	// Root at ground Z=0, facing +X forward. Body pivot sits at shoulder/hip height (94 cm).
	DeerBodyPivot = NewObject<USceneComponent>(&DeerActor, TEXT("DeerBodyPivot"));
	DeerBodyPivot->SetupAttachment(Root);
	DeerBodyPivot->SetRelativeLocation(FVector(0.f, 0.f, 94.f));
	DeerBodyPivot->RegisterComponent();

	// Muscular ribcage, tapered waist, hindquarters, and pale underside belly.
	AddPart(DeerBodyPivot, Sphere, FurCoat, FVector(22.f, 0.f, 2.f), FVector(0.68f, 0.44f, 0.48f));
	AddPart(DeerBodyPivot, Cylinder, FurCoat, FVector(-2.f, 0.f, 1.f), FVector(0.42f, 0.38f, 0.68f), FRotator(90.f, 0.f, 0.f));
	AddPart(DeerBodyPivot, Sphere, FurCoat, FVector(-34.f, 0.f, 3.f), FVector(0.58f, 0.42f, 0.46f));
	AddPart(DeerBodyPivot, Sphere, FurBelly, FVector(0.f, 0.f, -15.f), FVector(0.86f, 0.30f, 0.20f));

	// Neck & Head pivot (+X forward).
	DeerNeckPivot = NewObject<USceneComponent>(&DeerActor, TEXT("DeerNeckPivot"));
	DeerNeckPivot->SetupAttachment(DeerBodyPivot);
	DeerNeckPivot->SetRelativeLocation(FVector(42.f, 0.f, 14.f));
	DeerNeckPivot->RegisterComponent();

	AddPart(DeerNeckPivot, Cylinder, FurCoat, FVector(12.f, 0.f, 22.f), FVector(0.24f, 0.21f, 0.54f), FRotator(28.f, 0.f, 0.f));
	AddPart(DeerNeckPivot, Sphere, FurBelly, FVector(18.f, 0.f, 18.f), FVector(0.18f, 0.14f, 0.34f), FRotator(28.f, 0.f, 0.f));
	AddPart(DeerNeckPivot, Sphere, FurCoat, FVector(28.f, 0.f, 44.f), FVector(0.32f, 0.21f, 0.22f));
	AddPart(DeerNeckPivot, Cylinder, FurCoat, FVector(45.f, 0.f, 39.f), FVector(0.13f, 0.11f, 0.26f), FRotator(78.f, 0.f, 0.f));
	AddPart(DeerNeckPivot, Sphere, FurDark, FVector(56.f, 0.f, 36.f), FVector(0.08f, 0.08f, 0.065f));
	for (const float Side : {-1.f, 1.f})
	{
		AddPart(DeerNeckPivot, Sphere, FurDark, FVector(34.f, Side * 8.5f, 47.f), FVector(0.045f));
		AddPart(DeerNeckPivot, Sphere, FurCoat, FVector(19.f, Side * 12.f, 54.f), FVector(0.10f, 0.055f, 0.22f), FRotator(-24.f, 0.f, Side * 36.f));
		// Branching ivory antlers
		AddPart(DeerNeckPivot, Cylinder, AntlerBone, FVector(22.f, Side * 9.f, 64.f), FVector(0.028f, 0.028f, 0.34f), FRotator(-22.f, 0.f, Side * 34.f));
		AddPart(DeerNeckPivot, Cylinder, AntlerBone, FVector(30.f, Side * 18.f, 76.f), FVector(0.022f, 0.022f, 0.24f), FRotator(28.f, 0.f, Side * 16.f));
		AddPart(DeerNeckPivot, Cylinder, AntlerBone, FVector(20.f, Side * 22.f, 80.f), FVector(0.020f, 0.020f, 0.19f), FRotator(-14.f, 0.f, Side * 20.f));
	}

	// White-tail flag pivot (raises when startled!).
	DeerTailPivot = NewObject<USceneComponent>(&DeerActor, TEXT("DeerTailPivot"));
	DeerTailPivot->SetupAttachment(DeerBodyPivot);
	DeerTailPivot->SetRelativeLocation(FVector(-56.f, 0.f, 6.f));
	DeerTailPivot->RegisterComponent();
	AddPart(DeerTailPivot, Sphere, TailWhite, FVector(-6.f, 0.f, -8.f), FVector(0.10f, 0.11f, 0.28f), FRotator(22.f, 0.f, 0.f));
	AddPart(DeerTailPivot, Sphere, FurCoat, FVector(-8.5f, 0.f, -7.f), FVector(0.06f, 0.08f, 0.22f), FRotator(22.f, 0.f, 0.f));

	// Four articulated legs (0=FL, 1=FR, 2=BL, 3=BR), each with Hip + Knee/Hock pivots down to ground Z=0.
	const FVector HipOffsets[4] = {
		FVector(36.f, -15.f, -6.f),
		FVector(36.f,  15.f, -6.f),
		FVector(-36.f, -16.f, -4.f),
		FVector(-36.f,  16.f, -4.f),
	};
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bHind = i >= 2;
		const float UpperLen = bHind ? 47.f : 44.f;
		const float LowerLen = bHind ? 43.f : 44.f;

		USceneComponent* Hip = NewObject<USceneComponent>(&DeerActor, *FString::Printf(TEXT("DeerHip_%d"), i));
		Hip->SetupAttachment(DeerBodyPivot);
		Hip->SetRelativeLocation(HipOffsets[i]);
		Hip->RegisterComponent();
		AddPart(Hip, Cylinder, FurCoat, FVector(0.f, 0.f, -UpperLen * 0.5f),
			FVector(bHind ? 0.15f : 0.11f, bHind ? 0.13f : 0.10f, UpperLen / 100.f));
		AddPart(Hip, Sphere, FurCoat, FVector(0.f, 0.f, -UpperLen), FVector(bHind ? 0.10f : 0.085f));
		DeerHipPivots.Add(Hip);

		USceneComponent* Knee = NewObject<USceneComponent>(&DeerActor, *FString::Printf(TEXT("DeerKnee_%d"), i));
		Knee->SetupAttachment(Hip);
		Knee->SetRelativeLocation(FVector(0.f, 0.f, -UpperLen));
		Knee->RegisterComponent();
		AddPart(Knee, Cylinder, FurCoat, FVector(0.f, 0.f, -LowerLen * 0.5f),
			FVector(0.068f, 0.062f, LowerLen / 100.f));
		AddPart(Knee, Cube, FurDark, FVector(2.f, 0.f, -LowerLen), FVector(0.095f, 0.075f, 0.075f));
		DeerKneePivots.Add(Knee);
	}
}

void ACountyOpeningSequence::UpdateDeerAnimation(const float ShotFrac, const float DeltaSeconds, const FVector& RoadOrigin)
{
	if (!AccidentDeer || !DeerBodyPivot || !DeerNeckPivot || !DeerTailPivot || DeerHipPivots.Num() < 4 || DeerKneePivots.Num() < 4)
	{
		return;
	}

	// Natural crossing arc: emerging walk -> startled freeze looking into headlights -> darting gallop clear across lane.
	float TargetY = 660.f;
	float TargetX = 480.f;
	float TargetYaw = -90.f; // local +X forward -> -90 faces -Y straight across the highway!
	float NeckPitch = -16.f;
	float NeckYaw = 0.f;
	float TailRaise = 0.f;
	float GaitEnergy = 0.f; // 0=stand, 0.5=walk, 1.0=gallop
	bool bGallop = false;

	if (ShotFrac < 0.34f)
	{
		TargetY = 660.f;
		NeckPitch = -22.f + 5.f * FMath::Sin(ShotTime * 1.4f);
		GaitEnergy = 0.f;
	}
	else if (ShotFrac < 0.42f)
	{
		// Calm cautious walk onto the road shoulder & right lane.
		const float U = (ShotFrac - 0.34f) / 0.08f;
		TargetY = FMath::Lerp(660.f, 165.f, FMath::SmoothStep(0.f, 1.f, U));
		NeckPitch = -8.f;
		GaitEnergy = 0.55f * FMath::Sin(FMath::Clamp(U, 0.f, 1.f) * PI * 0.85f + 0.15f);
	}
	else if (ShotFrac < 0.455f)
	{
		// Headlights hit the deer: natural deceleration into brief alerted freeze glancing toward the car (-X).
		const float U = (ShotFrac - 0.42f) / 0.035f;
		TargetY = FMath::Lerp(165.f, 118.f, 1.f - FMath::Square(1.f - U));
		NeckPitch = FMath::Lerp(-8.f, 14.f, FMath::SmoothStep(0.f, 1.f, U));
		NeckYaw = FMath::Lerp(0.f, 52.f, FMath::SmoothStep(0.f, 1.f, U));
		TailRaise = FMath::Lerp(0.f, -58.f, FMath::SmoothStep(0.f, 1.f, U));
		GaitEnergy = FMath::Lerp(0.45f, 0.f, U);
	}
	else
	{
		// Startled darting gallop across the asphalt toward the wooded -Y embankment!
		const float U = FMath::Clamp((ShotFrac - 0.455f) / 0.11f, 0.f, 1.f);
		const float PostU = FMath::Clamp((ShotFrac - 0.565f) / 0.25f, 0.f, 1.f);
		TargetY = FMath::Lerp(118.f, -340.f, U * U) - PostU * 620.f;
		TargetX = 480.f + (U * 65.f) + PostU * 140.f;
		TargetYaw = -90.f + U * 12.f;
		NeckPitch = FMath::Lerp(14.f, 6.f, FMath::Clamp(U * 2.f, 0.f, 1.f));
		NeckYaw = FMath::Lerp(52.f, 0.f, FMath::Clamp(U * 2.2f, 0.f, 1.f));
		TailRaise = -68.f;
		GaitEnergy = FMath::Clamp(FMath::Min(U * 3.f, 1.f - PostU * 0.4f), 0.f, 1.f);
		bGallop = true;
	}

	const float DeltaDist = FMath::Abs(TargetY - DeerLastY);
	DeerLastY = TargetY;
	// Match stride cycle strictly to real ground distance moved so hooves NEVER slide!
	const float StrideCm = bGallop ? 215.f : 128.f;
	DeerStridePhase += (DeltaDist / StrideCm) * UE_TWO_PI;

	float GroundZ = 0.f;
	if (TargetY < BankEdgeY)
	{
		GroundZ = GetSideBankZ(TargetY);
	}
	const float BounceAmp = bGallop ? 11.5f : 3.2f;
	const float BodyBob = FMath::Abs(FMath::Sin(DeerStridePhase)) * BounceAmp * GaitEnergy;
	const float BodyPitch = (bGallop ? 8.5f : 2.2f) * FMath::Cos(DeerStridePhase) * GaitEnergy;
	const float BodyRoll = 2.8f * FMath::Sin(DeerStridePhase * 0.5f) * GaitEnergy;

	AccidentDeer->SetActorLocationAndRotation(RoadOrigin + FVector(TargetX, TargetY, GroundZ), FRotator(0.f, TargetYaw, 0.f));
	DeerBodyPivot->SetRelativeLocationAndRotation(FVector(0.f, 0.f, 94.f + BodyBob), FRotator(BodyPitch, 0.f, BodyRoll));
	DeerNeckPivot->SetRelativeRotation(FRotator(NeckPitch + FMath::Sin(DeerStridePhase + 0.6f) * 6.f * GaitEnergy, NeckYaw, 0.f));
	DeerTailPivot->SetRelativeRotation(FRotator(TailRaise + FMath::Sin(ShotTime * 9.f) * 5.f * GaitEnergy, 0.f, 0.f));

	// Natural 4-beat diagonal walk offsets vs paired front/back gallop bounding offsets.
	const float PhaseOffsets[4] = {
		0.f,
		bGallop ? 0.35f : PI,
		bGallop ? PI + 0.15f : PI * 0.5f,
		bGallop ? PI + 0.50f : PI * 1.5f,
	};
	const float HipSwingDeg = (bGallop ? 38.f : 24.f) * GaitEnergy;
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bHind = i >= 2;
		const float P = DeerStridePhase + PhaseOffsets[i];
		const float HipPitch = FMath::Sin(P) * HipSwingDeg;
		const float LiftFactor = FMath::Max(0.f, FMath::Cos(P));
		const float KneeBend = (bHind ? 28.f : -34.f) * LiftFactor * GaitEnergy;
		DeerHipPivots[i]->SetRelativeRotation(FRotator(HipPitch, 0.f, 0.f));
		DeerKneePivots[i]->SetRelativeRotation(FRotator(KneeBend, 0.f, 0.f));
	}
}

void ACountyOpeningSequence::StartShot(int32 Index)
{
	Shot = Index;
	ShotTime = 0.f;
	bAdvancedSubtitle = false;
	UE_LOG(LogTemp, Display, TEXT("CountyOpening: cinematic shot %d."), Shot + 1);
	const auto PlaceVisitor = [this](const FVector& Location, const FVector& LookAt, const bool bVisible)
	{
		APawn* Visitor = VisitorPawn.Get();
		if (!IsValid(Visitor))
		{
			return;
		}
		Visitor->SetActorHiddenInGame(!bVisible);
		if (ATP_ThirdPersonCharacter* ThirdPersonVisitor = Cast<ATP_ThirdPersonCharacter>(Visitor))
		{
			if (UCountyCharacterAppearanceComponent* App = ThirdPersonVisitor->GetAppearanceComponent())
			{
				App->SetCutsceneHeadVisible(bVisible);
			}
		}
		if (bVisible)
		{
			Visitor->SetActorEnableCollision(false);
			Visitor->SetActorLocationAndRotation(Location, (LookAt - Location).Rotation(), false, nullptr,
				ETeleportType::TeleportPhysics);
			if (ACharacter* Character = Cast<ACharacter>(Visitor))
			{
				Character->GetCharacterMovement()->StopMovementImmediately();
				Character->GetCharacterMovement()->DisableMovement();
			}
		}
	};
	const TCHAR* Voice = nullptr;
	switch (Shot)
	{
	case 0:
		ApplyLightingMood(false);
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		bMotherDriveLinePlayed = false;
		bFatherDriveLinePlayed = false;
		bDeerReactionPlayed = false;
		bCrashSkidPlayed = false;
		bCrashImpactPlayed = false;
		bCrashBurstPlayed = false;
		WheelSpinAngle = 0.f;
		PoliceWheelSpinAngle = 0.f;
		DeerStridePhase = 0.f;
		DeerLastY = 660.f;
		break;
	case 1:
		ApplyLightingMood(false);
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		if (USoundBase* Ring = LoadObject<USoundBase>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_Phone_Ring.SFX_Phone_Ring")))
		{
			UGameplayStatics::PlaySound2D(this, Ring);
		}
		break;
	case 2:
		ApplyLightingMood(true);
		PlaceVisitor(
			FuneralOrigin + FVector(-245.f, -150.f, 92.f),
			FuneralOrigin + FVector(0.f, 355.f, 145.f),
			true);
		bPlayedGrief = false;
		ShowObjective(LOCTEXT("Eulogist", "Eulogist"), LOCTEXT("EulogyFirst",
			"When the lights went out at the shop, your parents used to leave one lamp burning for anyone stranded on the county road."));
		Voice = TEXT("VO_FuneralEulogy");
		break;
	case 3:
	{
		ApplyLightingMood(true);
		PlaceVisitor(
			LawyerInteriorOrigin + FVector(-140.f, -130.f, 92.f),
			LawyerInteriorOrigin + FVector(0.f, 175.f, 148.f),
			true);
		FString LawyerLine1 = TEXT("I'm sorry for your loss. Let's review your parents' estate — you have 3 rolls to finalize your inheritance, stats, and business.");
		if (UCountyPlayerLifeSubsystem* Life = GetWorld() ? GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>() : nullptr)
		{
			if (!Life->GetDynasty().bEstateConfirmed)
			{
				if (Life->GetDynasty().RollsRemaining >= 3 || Life->GetDynasty().InheritanceCents <= 0)
				{
					Life->RollInheritance();
				}
				Life->OpenLawyerRollUI(Viewer.Get());
			}
			const FCountyDynastyRecord& Dyn = Life->GetDynasty();
			const int64 Dollars = Dyn.InheritanceCents / 100;
			const FString BizLabel = Dyn.InheritedBusiness.Equals(TEXT("None"), ESearchCase::IgnoreCase)
				? TEXT("no business (fresh start)")
				: Dyn.InheritedBusiness;
			LawyerLine1 = FString::Printf(TEXT("I'm sorry for your loss. Current draw: $%lld and %s. Use the Estate Roll card to reroll (%d left) or accept."),
				Dollars, *BizLabel, Dyn.RollsRemaining);
		}
		ShowObjective(LOCTEXT("Lawyer", "Estate lawyer"), FText::FromString(LawyerLine1));
		// Skip the stale hardcoded VO_LawyerInheritance clip (which always said "$250,000").
		break;
	}
	case 4:
		if (UCountyPlayerLifeSubsystem* Life = GetWorld() ? GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>() : nullptr)
		{
			if (!Life->GetDynasty().bEstateConfirmed)
			{
				Life->ConfirmInheritance(Viewer.Get());
			}
		}
		ApplyLightingMood(true);
		Coach->SetActorHiddenInGame(false);
		Coach->SetActorLocation(CoachSetOrigin + FVector(-2800.f, 0.f, 0.f));
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		break;
	case 5:
		ApplyLightingMood(true);
		Coach->SetActorHiddenInGame(true);
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		break;
	}
	if (Voice)
	{
		Dialogue = PlayOpeningVoice(this, Voice);
	}
}

void ACountyOpeningSequence::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* Player = Viewer.Get();
	if (!Player || !CinematicAirport || !Camera || !Sets || !LawyerInterior || !CoachSet || !Coach)
	{
		FinishFilm();
		return;
	}

	// Press SPACE twice within 0.65s to skip the opening film cleanly.
	static double LastSpaceTime = -10.0;
	if (Player->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now - LastSpaceTime <= 0.65)
		{
			LastSpaceTime = -10.0;
			UE_LOG(LogTemp, Display, TEXT("CountyOpening: film skipped via double-SPACE."));
			FinishFilm();
			return;
		}
		LastSpaceTime = Now;
		ShowObjective(LOCTEXT("SkipPrompt", "Press SPACE again to skip"));
	}

	ShotTime += DeltaSeconds;
	if (ShotTime >= ShotLengths[Shot])
	{
		if (Shot == UE_ARRAY_COUNT(ShotLengths) - 1)
		{
			FinishFilm();
			return;
		}
		StartShot(Shot + 1);
	}
	const float T = FMath::Clamp(ShotTime / ShotLengths[Shot], 0.f, 1.f);
	const float Move = FMath::SmoothStep(0.f, 1.f, T);
	FVector Eye;
	FVector Aim;
	float FieldOfView = 50.f;
	switch (Shot)
	{
	case 0:
	{
		const FVector Road = AccidentRoad ? AccidentRoad->GetActorLocation() : CrashSetOrigin;
		// Realistic night driving -> spot deer -> hard brake/swerve fishtail yaw skid off the -Y road edge
		// -> airborne crest -> continuous roll/tumble strictly flush on the 26-degree bank plane!
		FVector CarLocal = FVector::ZeroVector;
		FRotator CarRot = FRotator::ZeroRotator;
		float SteerWheelDeg = 0.f;
		if (AccidentCar && AccidentDeer && AccidentPolice)
		{
			const float SlopeRad = FMath::DegreesToRadians(BankSlopeDeg);
			const FVector SlopeNormal(0.f, FMath::Sin(SlopeRad), FMath::Cos(SlopeRad));

			if (T < 0.48f)
			{
				// Steady highway cruise (0..0.38) followed by hard braking nose-dive (0.38..0.48).
				float CarX = 0.f;
				float BrakePitch = 0.f;
				float SpinRate = 1.0f;
				if (T < 0.38f)
				{
					const float U = T / 0.38f;
					CarX = FMath::Lerp(-2600.f, 40.f, U);
					BrakePitch = FMath::Sin(ShotTime * 9.f) * 0.25f;
				}
				else
				{
					const float U = (T - 0.38f) / 0.10f;
					const float Decel = 1.f - 0.30f * U * U;
					CarX = FMath::Lerp(40.f, 455.f, U * (1.f - 0.12f * U) / 0.88f);
					BrakePitch = -3.4f * FMath::SmoothStep(0.f, 1.f, U);
					SpinRate = Decel;
				}
				WheelSpinAngle += DeltaSeconds * 1120.f * SpinRate;
				CarLocal = FVector(CarX, 0.f, 0.f);
				CarRot = FRotator(BrakePitch, 0.f, 0.f);
			}
			else if (T < 0.60f)
			{
				// Violent swerve & fishtail yaw skid across asphalt right through the broken -Y guardrail!
				const float Skid = (T - 0.48f) / 0.12f;
				const float Smooth = FMath::SmoothStep(0.f, 1.f, Skid);
				const float CarX = FMath::Lerp(455.f, 1060.f, Smooth);
				const float CarY = FMath::Lerp(0.f, BankEdgeY - 30.f, Skid * Skid * (3.f - 2.f * Skid));
				// Initial left cut then oversteer tail whip outward (+Y roll from hard left cornering!).
				const float FishtailYaw = -62.f * Smooth + FMath::Sin(Skid * PI * 1.5f) * -14.f * Skid;
				const float BodyRoll = 9.5f * FMath::Sin(Skid * PI * 0.85f);
				const float DivePitch = FMath::Lerp(-3.4f, -4.6f, Smooth);
				SteerWheelDeg = (Skid < 0.45f) ? -22.f : 18.f;
				WheelSpinAngle += DeltaSeconds * 180.f * (1.f - Skid); // ABS / locked skid
				CarLocal = FVector(CarX, CarY, 0.f);
				CarRot = FRotator(DivePitch, FishtailYaw, BodyRoll);
			}
			else if (T < 0.68f)
			{
				// Airborne crest off the road lip following a true gravity parabola onto the 26-deg bank.
				const float AirT = (T - 0.60f) / 0.08f;
				const float CarX = FMath::Lerp(1060.f, 1220.f, AirT);
				const float CarY = FMath::Lerp(BankEdgeY - 30.f, -860.f, AirT);
				const float LandBankZ = GetSideBankZ(-860.f);
				// Starts tangent near Z=0 with slight crest lift, drops onto slope contact at AirT=1.
				const float ParabolicZ = FMath::Lerp(0.f, LandBankZ + 12.f, AirT * AirT) + 42.f * AirT * (1.f - AirT);
				CarRot = FRotator(
					FMath::Lerp(-4.6f, -15.f, AirT),
					FMath::Lerp(-62.f, -92.f, AirT),
					FMath::Lerp(4.f, -38.f, AirT * AirT));
				// Keep rotated bounding box strictly above the bank surface at every instant.
				const FRotationMatrix CarAxes(CarRot);
				const FVector Fwd = CarAxes.GetUnitAxis(EAxis::X);
				const FVector Right = CarAxes.GetUnitAxis(EAxis::Y);
				const FVector Up = CarAxes.GetUnitAxis(EAxis::Z);
				const float MinClearance =
					195.f * FMath::Abs(FVector::DotProduct(Fwd, SlopeNormal)) +
					90.f * FMath::Abs(FVector::DotProduct(Right, SlopeNormal)) +
					62.f * FMath::Abs(FVector::DotProduct(Up, SlopeNormal));
				const float SafeZ = GetSideBankZ(CarY) + MinClearance * 0.85f;
				const float CenterZ = FMath::Max(ParabolicZ + 62.f, SafeZ);
				CarLocal = FVector(CarX, CarY, CenterZ) - CarRot.RotateVector(FVector(0.f, 0.f, 62.f));
			}
			else
			{
				// Continuous multi-roll tumble down the actual 26-deg bank plane (zero float, zero clipping!).
				const float RollT = FMath::Clamp((T - 0.68f) / 0.22f, 0.f, 1.f);
				const float Decel = 1.f - FMath::Pow(1.f - RollT, 2.2f);
				const float CarX = FMath::Lerp(1220.f, 1520.f, Decel);
				const float CarY = FMath::Lerp(-860.f, -1860.f, Decel);
				// 1.5 full downhill barrel rolls settling upside-down flush on the bank slope (-540 - 26 deg).
				CarRot = FRotator(
					FMath::Lerp(-15.f, -4.f, Decel) + FMath::Sin(RollT * PI * 3.f) * 9.f * (1.f - RollT),
					FMath::Lerp(-92.f, -148.f, Decel),
					FMath::Lerp(-38.f, -540.f - BankSlopeDeg, Decel));
				const FRotationMatrix CarAxes(CarRot);
				const FVector Fwd = CarAxes.GetUnitAxis(EAxis::X);
				const FVector Right = CarAxes.GetUnitAxis(EAxis::Y);
				const FVector Up = CarAxes.GetUnitAxis(EAxis::Z);
				const float Clearance =
					205.f * FMath::Abs(FVector::DotProduct(Fwd, SlopeNormal)) +
					92.f * FMath::Abs(FVector::DotProduct(Right, SlopeNormal)) +
					64.f * FMath::Abs(FVector::DotProduct(Up, SlopeNormal));
				const float Bounce = FMath::Abs(FMath::Sin(RollT * PI * 2.5f)) * 46.f * FMath::Pow(1.f - RollT, 1.8f);
				const FVector BankPoint(CarX, CarY, GetSideBankZ(CarY));
				const FVector BodyCenter = BankPoint + SlopeNormal * (Clearance + Bounce);
				CarLocal = BodyCenter - CarRot.RotateVector(FVector(0.f, 0.f, 64.f));
			}

			AccidentCar->SetActorLocationAndRotation(Road + CarLocal, CarRot);
			// Keep all 4 wheels upright inside their wheel wells; front wheels steer during swerve.
			for (int32 wi = 0; wi < AccidentCarWheels.Num(); ++wi)
			{
				if (UStaticMeshComponent* W = AccidentCarWheels[wi])
				{
					const bool bLeft = W->GetRelativeLocation().Y < 0.f;
					const bool bFront = W->GetRelativeLocation().X > 0.f;
					const float Yaw = (bLeft ? 180.f : 0.f) + (bFront ? SteerWheelDeg : 0.f);
					W->SetRelativeRotation(FRotator(bLeft ? WheelSpinAngle : -WheelSpinAngle, Yaw, 0.f));
				}
			}

			// Articulated white-tailed deer walking, freezing in headlights, then darting across lane.
			UpdateDeerAnimation(T, DeltaSeconds, Road);

			const float PoliceArrival = FMath::Clamp((T - 0.80f) / 0.20f, 0.f, 1.f);
			const float PoliceEase = 1.f - FMath::Square(1.f - PoliceArrival);
			const float PoliceX = FMath::Lerp(-3200.f, 260.f, PoliceEase);
			AccidentPolice->SetActorHiddenInGame(PoliceArrival <= 0.f);
			AccidentPolice->SetActorLocation(Road + FVector(PoliceX, -120.f, 0.f));
			if (PoliceArrival > 0.f)
			{
				PoliceWheelSpinAngle = ((PoliceX + 3200.f) / SportsWheelRadiusCm) * 57.29578f;
				for (UStaticMeshComponent* PW : AccidentPoliceWheels)
				{
					if (PW)
					{
						const bool bLeft = PW->GetRelativeLocation().Y < 0.f;
						PW->SetRelativeRotation(FRotator(bLeft ? PoliceWheelSpinAngle : -PoliceWheelSpinAngle, bLeft ? 180.f : 0.f, 0.f));
					}
				}
			}

			if (!bCrashBurstPlayed && T >= .515f)
			{
				bCrashBurstPlayed = true;
				if (CrashImpactVFX)
				{
					CrashImpactComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, CrashImpactVFX,
						Road + CarLocal + FVector(120.f, 0.f, 100.f));
				}
			}
			const bool bExplosionVisible = T >= .515f && T < .58f;
			if (ExplosionFlash)
			{
				ExplosionFlash->SetWorldLocation(Road + CarLocal + FVector(110.f, 0.f, 95.f));
				ExplosionFlash->SetVisibility(bExplosionVisible);
				ExplosionFlash->SetWorldScale3D(FVector(FMath::Lerp(.15f, 1.85f, FMath::Clamp((T - .515f) / .04f, 0.f, 1.f))));
			}
			if (ExplosionLight)
			{
				ExplosionLight->SetWorldLocation(Road + CarLocal + FVector(90.f, 0.f, 140.f));
				ExplosionLight->SetIntensity(bExplosionVisible
					? 18000.f * (1.f - FMath::Clamp((T - .515f) / .065f, 0.f, 1.f)) : 0.f);
			}
			const bool bWreckBurning = T >= .72f;
			if (WreckFire)
			{
				WreckFire->SetWorldLocation(Road + CarLocal + FVector(45.f, 0.f, 95.f));
				WreckFire->SetVisibility(bWreckBurning);
				WreckFire->SetWorldScale3D(FVector(1.3f, 1.0f, 1.9f + .38f * FMath::Sin(ShotTime * 14.f)));
			}
			if (WreckFireLight)
			{
				WreckFireLight->SetWorldLocation(Road + CarLocal + FVector(35.f, 0.f, 165.f));
				WreckFireLight->SetIntensity(bWreckBurning ? 8400.f + 1400.f * FMath::Sin(ShotTime * 12.f) : 0.f);
			}
		}
		const FVector CarWorld = Road + CarLocal;
		if (T < .34f)
		{
			Eye = CarWorld + FVector(240.f, -520.f, 185.f);
			Aim = CarWorld + FVector(20.f, 0.f, 88.f);
			FieldOfView = 56.f;
		}
		else if (T < .62f)
		{
			Eye = Road + FVector(450.f, -1080.f, 290.f);
			Aim = Road + FVector(FMath::Lerp(420.f, 980.f, (T - .34f) / .28f), -60.f, 75.f);
			FieldOfView = 60.f;
		}
		else
		{
			Eye = Road + FVector(1950.f, -2150.f, 560.f);
			Aim = CarWorld + FVector(-40.f, 0.f, 40.f);
			FieldOfView = 56.f;
		}
		if (PoliceBeacon)
		{
			PoliceBeacon->SetIntensity(T > .80f ? 6200.f : 0.f);
			PoliceBeacon->SetLightColor(FMath::FloorToInt(ShotTime * 5.f) % 2
				? FLinearColor(.09f, .24f, 1.f) : FLinearColor(1.f, .04f, .02f));
		}
		if (!bMotherDriveLinePlayed && ShotTime >= .70f)
		{
			bMotherDriveLinePlayed = true;
			ShowObjective(LOCTEXT("MotherInCar", "Mother"), LOCTEXT("MotherDriveLine", "Did you leave the porch light on?"));
			Dialogue = PlayOpeningVoice(this, TEXT("VO_OpeningMotherDrive"));
		}
		if (!bFatherDriveLinePlayed && ShotTime >= 3.0f)
		{
			bFatherDriveLinePlayed = true;
			ShowObjective(LOCTEXT("FatherInCar", "Father"), LOCTEXT("FatherDriveLine", "Yeah. We’ll be home in ten."));
			Dialogue = PlayOpeningVoice(this, TEXT("VO_OpeningFatherDrive"));
		}
		if (!bDeerReactionPlayed && ShotTime >= 6.55f)
		{
			bDeerReactionPlayed = true;
			ShowObjective(LOCTEXT("DeerReactionSpeaker", "Mother"), LOCTEXT("DeerReactionCaption", "Oh—!"));
			if (USoundBase* Reaction = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_OpeningDeerGasp.SFX_OpeningDeerGasp")))
			{
				UGameplayStatics::PlaySound2D(this, Reaction, .78f);
			}
		}
		if (!bCrashSkidPlayed && ShotTime >= 7.12f)
		{
			bCrashSkidPlayed = true;
			if (USoundBase* SkidSfx = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_OpeningCrashSkid.SFX_OpeningCrashSkid")))
			{
				UGameplayStatics::PlaySound2D(this, SkidSfx);
			}
		}
		if (!bCrashImpactPlayed && ShotTime >= 7.94f)
		{
			bCrashImpactPlayed = true;
			if (USoundBase* Impact = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_OpeningCrashImpact.SFX_OpeningCrashImpact")))
			{
				UGameplayStatics::PlaySound2D(this, Impact, 1.f, 1.f, 1.2f);
			}
		}
		break;
	}
	case 1:
	{
		const FVector Origin = HomeBathroom ? HomeBathroom->GetActorLocation() : BathroomOrigin;
		if (BathroomPhone)
		{
			const float Vib = FMath::Sin(ShotTime * 42.f) * (ShotTime < 4.5f ? 0.55f : 0.f);
			BathroomPhone->SetRelativeLocation(FVector(-20.f + Vib, 118.f, 107.8f));
		}
		Eye = Origin + FVector(-72.f, 46.f + 16.f * Move, 148.f - 10.f * Move);
		Aim = Origin + FVector(-20.f, 118.f, 108.f);
		FieldOfView = 42.f;
		if (!bAdvancedSubtitle && ShotTime >= 1.5f)
		{
			bAdvancedSubtitle = true;
			ShowObjective(LOCTEXT("AccidentCallSpeaker", "County Sheriff's Office"),
				LOCTEXT("AccidentCall", "We’re calling about your parents. There was an accident on the ridge road. I’m sorry. Neither of them survived."));
			Dialogue = PlayOpeningVoice(this, TEXT("VO_OpeningAccidentCall"));
		}
		break;
	}
	case 2:
		Eye = FuneralOrigin + FMath::Lerp(FVector(-500, -480, 225), FVector(-390, -370, 200), Move);
		Aim = FuneralOrigin + FVector(0, 235, 132);
		FieldOfView = 54.f;
		if (!bAdvancedSubtitle && ShotTime >= 6.55f)
		{
			bAdvancedSubtitle = true;
			ShowObjective(LOCTEXT("Eulogist", "Eulogist"), LOCTEXT("EulogySecond",
				"They gave people a place to start over. We’ll miss them."));
		}
		if (!bPlayedGrief && ShotTime >= 13.8f)
		{
			bPlayedGrief = true;
			ShowObjective(LOCTEXT("Grief", "A quiet sob"));
			if (USoundBase* Breath = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_FuneralBreath.SFX_FuneralBreath")))
			{
				GriefAudio = UGameplayStatics::SpawnSound2D(this, Breath, .62f);
			}
		}
		break;
	case 3:
	{
		if (T < .18f)
		{
			// Bright daylight exterior establishing shot of the real courthouse/office building.
			Eye = LawyerExteriorOrigin + FMath::Lerp(FVector(0.f, -2600.f, 520.f), FVector(0.f, -2200.f, 440.f), T / .18f);
			Aim = LawyerExteriorOrigin + FVector(0.f, -100.f, 310.f);
			FieldOfView = 52.f;
		}
		else
		{
			// Smooth interior camera strictly inside the room walls and well below the ceiling!
			const float InT = (T - .18f) / .82f;
			const FVector WideEye = LawyerInteriorOrigin + FVector(-290.f, -240.f, 195.f);
			const FVector CloseEye = LawyerInteriorOrigin + FVector(-175.f, -140.f, 168.f);
			const FVector LawyerFocus = LawyerInteriorOrigin + FVector(0.f, 175.f, 152.f);
			const FVector PlayerFocus = LawyerInteriorOrigin + FVector(-140.f, -130.f, 145.f);
			const FVector SideEye = LawyerInteriorOrigin + FVector(210.f, -230.f, 182.f);
			if (InT < .60f)
			{
				const float Alpha = FMath::SmoothStep(0.f, 1.f, InT / .60f);
				Eye = FMath::Lerp(WideEye, CloseEye, Alpha);
				Aim = LawyerFocus;
			}
			else
			{
				const float Alpha = FMath::SmoothStep(0.f, 1.f, (InT - .60f) / .40f);
				Eye = FMath::Lerp(CloseEye, SideEye, Alpha);
				Aim = FMath::Lerp(LawyerFocus, PlayerFocus, Alpha * 0.45f);
			}
			FieldOfView = 52.f;
		}
		if (!bAdvancedSubtitle && ShotTime >= 7.f)
		{
			bAdvancedSubtitle = true;
			FString SecondLine = TEXT("Your estate is finalized. Your next chapter starts in Enterprise County.");
			if (const UCountyPlayerLifeSubsystem* Life = GetWorld() ? GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>() : nullptr)
			{
				const FCountyDynastyRecord& Dyn = Life->GetDynasty();
				const int64 Dollars = Dyn.InheritanceCents / 100;
				if (Dyn.InheritedBusiness == TEXT("Car Dealership (Lot 01)"))
				{
					SecondLine = FString::Printf(TEXT("They left you $%lld and the deed to Car Dealership (Lot 01) on Main Street. Mara has the keys ready."), Dollars);
				}
				else if (Dyn.InheritedBusiness == TEXT("Sunset Pines Motel"))
				{
					SecondLine = FString::Printf(TEXT("They left you $%lld and the deed to Sunset Pines Motel. Maeve at the front desk is expecting you."), Dollars);
				}
				else if (Dyn.InheritedBusiness == TEXT("Enterprise Diner & Kitchen"))
				{
					SecondLine = FString::Printf(TEXT("They left you $%lld and the deed to Enterprise Diner & Kitchen. Chef Marco is holding the keys."), Dollars);
				}
				else
				{
					SecondLine = FString::Printf(TEXT("The debts took the shop, leaving you $%lld for a fresh start. Work shifts to earn your own business—or reroll while you can."), Dollars);
				}
			}
			ShowObjective(LOCTEXT("Lawyer", "Estate lawyer"), FText::FromString(SecondLine));
		}
		break;
	}
	case 4:
	{
		// Bright daytime Greyhound coach driving smoothly past the static bus shelter!
		const float BusX = FMath::Lerp(-2800.f, 2200.f, Move);
		Coach->SetActorLocation(CoachSetOrigin + FVector(BusX, 0.f, 0.f));
		const float BusWheelDeg = (BusX / 49.1f) * 57.29578f;
		for (UStaticMeshComponent* BW : BusWheels)
		{
			if (BW)
			{
				const bool bLeft = BW->GetRelativeLocation().Y < 0.f;
				BW->SetRelativeRotation(FRotator(bLeft ? BusWheelDeg : -BusWheelDeg, bLeft ? 180.f : 0.f, 0.f));
			}
		}
		Eye = CoachSetOrigin + FVector(450.f, -1550.f, 290.f);
		Aim = CoachSetOrigin + FVector(BusX * 0.85f, 0.f, 165.f);
		FieldOfView = 52.f;
		break;
	}
	default:
	{
		CinematicAirport->SetAircraftApproach(T);
		const FVector PlanePos = CinematicAirport->GetAircraftPosition();
		Aim = PlanePos + FVector(0.f, 0.f, 240.f);
		Eye = PlanePos + FMath::Lerp(FVector(2400.f, -2600.f, 650.f), FVector(2100.f, -2000.f, 420.f), Move);
		FieldOfView = 54.f;
		break;
	}
	}
	Camera->SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
	Camera->GetCameraComponent()->SetFieldOfView(FieldOfView);
	Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias = 0.f;
	Camera->GetCameraComponent()->PostProcessSettings.bOverride_ColorGain = Shot == 0;
	Camera->GetCameraComponent()->PostProcessSettings.ColorGain = FVector4(.82f, .88f, 1.f, 1.f);
	if (Player->PlayerCameraManager)
	{
		float Fade = FMath::Max(1.f - ShotTime / .42f, 1.f - (ShotLengths[Shot] - ShotTime) / .42f);
		if (Shot == 3)
		{
			Fade = FMath::Max(Fade, 1.f - FMath::Abs(T - .18f) / .025f);
		}
		Player->PlayerCameraManager->SetManualCameraFade(FMath::Clamp(Fade, 0.f, 1.f), FLinearColor::Black, false);
	}
}

void ACountyOpeningSequence::FinishFilm()
{
	if (UCountyPlayerLifeSubsystem* Life = GetWorld() ? GetWorld()->GetSubsystem<UCountyPlayerLifeSubsystem>() : nullptr)
	{
		if (!Life->GetDynasty().bEstateConfirmed)
		{
			Life->ConfirmInheritance(Viewer.Get());
		}
	}
	SetActorTickEnabled(false);
	Shot = INDEX_NONE;
	if (CinematicAirport)
	{
		CinematicAirport->SetAircraftApproach(1.f);
	}
	if (APlayerController* Player = Viewer.Get())
	{
		if (Player->PlayerCameraManager)
		{
			Player->PlayerCameraManager->StopCameraFade();
		}
		if (APawn* Pawn = Player->GetPawn())
		{
			Pawn->SetActorHiddenInGame(true);
			Player->SetViewTarget(Pawn);
		}
	}
	if (Dialogue)
	{
		Dialogue->Stop();
	}
	if (GriefAudio)
	{
		GriefAudio->Stop();
	}
	for (AActor* Parent : {Sets.Get(), LawyerInterior.Get(), CoachSet.Get()})
	{
		if (Parent)
		{
			TArray<AActor*> Attached;
			Parent->GetAttachedActors(Attached);
			for (AActor* Child : Attached)
			{
				Child->Destroy();
			}
			Parent->Destroy();
		}
	}
	Sets = nullptr;
	LawyerInterior = nullptr;
	CoachSet = nullptr;
	if (LawyerBuilding)
	{
		LawyerBuilding->Destroy();
		LawyerBuilding = nullptr;
	}
	for (AActor* Actor : {Coach.Get(), AccidentCar.Get(), AccidentDeer.Get(), AccidentPolice.Get(), AccidentRoad.Get(), HomeBathroom.Get()})
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
	Coach = nullptr;
	if (CinematicAirport)
	{
		CinematicAirport->Destroy();
		CinematicAirport = nullptr;
	}
	if (Camera)
	{
		Camera->Destroy();
		Camera = nullptr;
	}
	FSimpleDelegate Finished = MoveTemp(OnFilmFinished);
	Finished.ExecuteIfBound();
}

void ACountyOpeningSequence::EndPlay(EEndPlayReason::Type Reason)
{
	if (Overlay)
	{
		Overlay->RemoveFromParent();
	}
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
