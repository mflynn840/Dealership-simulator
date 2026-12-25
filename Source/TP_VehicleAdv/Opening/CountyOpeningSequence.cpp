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

		if (UStaticMesh* Deer = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Opening/Wildlife/SM_OpeningWhiteTail.SM_OpeningWhiteTail")))
		{
			ACountyRegionalAirport::AddMesh(*AccidentDeer, Deer, nullptr, FVector::ZeroVector, FVector(1.05f));
		}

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
	for (const float X : {-125.f, 125.f})
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal, FVector(X, 45, 17), FVector(.81, 1.71, .32));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(X, 45, 46), FVector(.74, 2.03, .34));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(X, 45, 67), FVector(.81, 2.13, .105));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, FVector(X, 45, 73), FVector(.81, 2.13, .011));
		ACountyRegionalAirport::AddMesh(*Sets, Sphere, Wood, FVector(X, 45, 73), FVector(.8, 2.12, .36));
		ACountyRegionalAirport::AddMesh(*Sets, Flowers, nullptr, FVector(X, 95, 89), FVector(.37, .32, .24));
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
		// Add 6 spinning exterior tire rims matching the coach wheel wells so the Greyhound rolls physically!
		if (UStaticMesh* TireWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel")))
		{
			const float Axles[] = {365.f, -245.f, -385.f};
			for (const float Ax : Axles)
			{
				for (const float Side : {-158.f, 158.f})
				{
					const FRotator RimRot(0.f, Side < 0.f ? 180.f : 0.f, 0.f);
					if (UStaticMeshComponent* BW = ACountyRegionalAirport::AddMesh(*Coach, TireWheel, nullptr,
						FVector(Ax, Side, 52.f), FVector(1.28f), RimRot, false))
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
		// Realistic deer collision + diagonal skid OFF THE SIDE of the intact straight road down the wooded bank!
		const float Cruise = FMath::Clamp(T / .48f, 0.f, 1.f);
		const float Skid = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - .48f) / .16f, 0.f, 1.f));
		const float BankFall = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - .64f) / .24f, 0.f, 1.f));
		FVector CarLocal = FVector::ZeroVector;
		if (AccidentCar && AccidentDeer && AccidentPolice)
		{
			if (T < .48f)
			{
				WheelSpinAngle += DeltaSeconds * 760.f;
				for (UStaticMeshComponent* W : AccidentCarWheels)
				{
					if (W)
					{
						const float Yaw = W->GetRelativeLocation().Y < 0.f ? 180.f : 0.f;
						W->SetRelativeRotation(FRotator(Yaw == 0.f ? -WheelSpinAngle : WheelSpinAngle, Yaw, 0.f));
					}
				}
				CarLocal = FVector(FMath::Lerp(-2600.f, 440.f, Cruise), 0.f, 0.f);
				AccidentCar->SetActorLocationAndRotation(Road + CarLocal, FRotator::ZeroRotator);
			}
			else if (T < .64f)
			{
				// Hard swerve / fishtail sideways across the asphalt off the -Y road edge through broken guardrail!
				CarLocal = FVector(FMath::Lerp(440.f, 1080.f, Skid), FMath::Lerp(0.f, BankEdgeY - 40.f, Skid), FMath::Sin(Skid * PI) * 14.f);
				AccidentCar->SetActorLocationAndRotation(Road + CarLocal, FRotator(0.f, -52.f * Skid, -10.f * Skid));
			}
			else
			{
				// Tumble & slide down the steep wooded side bank strictly ABOVE GetSideBankZ(Y)!
				const float X = FMath::Lerp(1080.f, 1460.f, BankFall);
				const float Y = FMath::Lerp(BankEdgeY - 40.f, -1720.f, BankFall);
				const float BankZ = GetSideBankZ(Y);
				const float Arc = 110.f * FMath::Sin(FMath::Clamp(BankFall * 2.0f, 0.f, 1.f) * PI) * (1.f - BankFall);
				CarLocal = FVector(X, Y, BankZ + 78.f + Arc);
				AccidentCar->SetActorLocationAndRotation(Road + CarLocal,
					FRotator(-8.f * BankFall, -58.f - 65.f * BankFall, -BankSlopeDeg - 160.f * BankFall));
			}

			// Deer dashes HEAD-FIRST (Yaw=180 faces -Y!) across the headlight beam into the car's path at (X=480, Y=0)!
			if (T < .48f)
			{
				// Rhythmic galloping deer stride (leap arc + forward pitch + subtle lateral sway, NOT sliding!)
				const float Run = FMath::Clamp((T - .34f) / .14f, 0.f, 1.f);
				const float Phase = Run * PI * 6.5f;
				const float DeerY = FMath::Lerp(580.f, 0.f, Run);
				const float DeerHop = FMath::Abs(FMath::Sin(Phase)) * 34.f;
				const float PitchGallop = FMath::Cos(Phase) * 14.f;
				const float RollSway = FMath::Sin(Phase * 0.5f) * 5.5f;
				AccidentDeer->SetActorLocationAndRotation(Road + FVector(480.f, DeerY, DeerHop), FRotator(PitchGallop, 180.f, RollSway));
			}
			else
			{
				// Actual deer strike knockback! Tumbled forward & onto the right shoulder, never backing up!
				const float HitT = FMath::Clamp((T - .48f) / .12f, 0.f, 1.f);
				const FVector DeerHitPos(FMath::Lerp(480.f, 960.f, HitT), FMath::Lerp(0.f, 220.f, HitT),
					FMath::Sin(HitT * PI) * 145.f);
				AccidentDeer->SetActorLocationAndRotation(Road + DeerHitPos,
					FRotator(HitT * 65.f, 180.f + HitT * 95.f, HitT * 88.f));
			}

			const float PoliceArrival = FMath::Clamp((T - .80f) / .20f, 0.f, 1.f);
			AccidentPolice->SetActorHiddenInGame(PoliceArrival <= 0.f);
			AccidentPolice->SetActorLocation(Road + FVector(FMath::Lerp(-3200.f, 260.f, PoliceArrival), -120.f, 0.f));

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
		const float BusWheelDeg = (BusX / 52.f) * 57.29578f;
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
