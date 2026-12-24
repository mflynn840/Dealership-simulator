// Copyright Epic Games, Inc. All Rights Reserved.

#include "Opening/CountyOpeningSequence.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Components/AudioComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Opening/CountyRegionalAirport.h"
#include "Sound/SoundBase.h"
#include "TP_ThirdPersonCharacter.h"
#include "TP_VehicleAdv.h"
#include "TP_VehicleAdvPawn.h"

#define LOCTEXT_NAMESPACE "CountyOpening"

namespace
{
	constexpr float ShotLengths[] = {15.f, 10.5f, 17.f, 17.f, 6.5f, 11.f};
	const FVector SetOrigin(6000, 0, 8);
	// Keep the destination airport a full kilometer from the accident set. Its
	// plane approach camera must not frame the parents' wreck from the earlier shot.
	const FVector SecondAirportOrigin(100000, 0, 0);
	const FRotator FacesCamera(0, -90, 0);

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

	void StageSpeaker(AActor& Set, const FVector& Offset, FRotator Facing, int32 Body, int32 Face, int32 Hair,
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
				Appearance->ApplyCustomizationIndices(Body, Face, Hair, 1, 3, 0, 0, false,
					static_cast<int32>(ECountyCharacterOutfitPreset::Custom));
			}
			// Match the occupants to the seated pose used by County's drivable cars.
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

bool ACountyOpeningSequence::Start(APlayerController& Player)
{
	Viewer = &Player;
	VisitorPawn = Player.GetPawn();
	if (APawn* Visitor = VisitorPawn.Get())
	{
		Visitor->SetActorHiddenInGame(true);
	}
	// The cinematic map uses the same game mode as the driving sandbox. Hide its
	// default starter and parked vehicles so they cannot appear beside the staged
	// parents' car at the crash-road origin.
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
	// The funeral/crash scene is a separate map and does not run ShowHomeBathroom,
	// so it needs its own camera before the opening shots can start.
	Camera = GetWorld()->SpawnActor<ACameraActor>();

	MakeOverlay(Player);
	BuildSets();
	if (!Camera || !Sets || !Coach || !CinematicAirport || !AccidentRoad || !AccidentCar || !AccidentDeer
		|| !AccidentPolice)
	{
		UE_LOG(LogTP_VehicleAdv, Error,
			TEXT("CountyOpening: cinematic setup failed (camera=%d sets=%d coach=%d airport=%d road=%d car=%d deer=%d police=%d)."),
			IsValid(Camera), IsValid(Sets), IsValid(Coach), IsValid(CinematicAirport), IsValid(AccidentRoad),
			IsValid(AccidentCar), IsValid(AccidentDeer), IsValid(AccidentPolice));
		return false;
	}
	UE_LOG(LogTP_VehicleAdv, Display, TEXT("CountyOpening: crash, funeral, lawyer, coach, and airport film is starting."));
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
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(62, 131, 48), FVector(2.5, .82, .96));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Porcelain, FVector(62, 131, 101), FVector(2.59, .91, .1));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(88, 160, 186), FVector(1.8, .09, 1.48));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(88, 154, 186), FVector(1.69, .04, 1.37));
	ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(-20, 116, 108), FVector(.65, .38, .04), FRotator(0, 23, 0));
	UPointLightComponent* Sconce = NewObject<UPointLightComponent>(HomeBathroom);
	Sconce->SetupAttachment(HomeBathroom->GetRootComponent());
	Sconce->SetRelativeLocation(FVector(48, 54, 235));
	Sconce->SetIntensity(1650.f);
	Sconce->SetAttenuationRadius(490.f);
	Sconce->SetLightColor(FLinearColor(.96f, .85f, .70f));
	Sconce->RegisterComponent();
	const FVector Eye = Home + FVector(-85, -220, 157);
	Camera->SetActorLocationAndRotation(Eye, (Home + FVector(34, 151, 144) - Eye).Rotation());
	Player.SetViewTarget(Camera);
}

void ACountyOpeningSequence::MakeOverlay(APlayerController& Player)
{
	Overlay = CreateWidget<UCountyOpeningOverlay>(&Player);
	if (!Overlay || !Overlay->WidgetTree)
	{
		return;
	}
	UCanvasPanel* Canvas = Overlay->WidgetTree->ConstructWidget<UCanvasPanel>();
	Overlay->WidgetTree->RootWidget = Canvas;
	CaptionPanel = Overlay->WidgetTree->ConstructWidget<UBorder>();
	CaptionPanel->SetBrushColor(FLinearColor(0.012f, 0.022f, 0.032f, .91f));
	CaptionPanel->SetPadding(FMargin(21.f, 9.f, 21.f, 12.f));
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(CaptionPanel);
	PanelSlot->SetAnchors(FAnchors(.19f, .82f, .81f, .945f));
	PanelSlot->SetOffsets(FMargin(0.f));
	UVerticalBox* Lines = Overlay->WidgetTree->ConstructWidget<UVerticalBox>();
	CaptionPanel->SetContent(Lines);
	Caption = Overlay->WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo CaptionFont = Caption->GetFont();
	CaptionFont.Size = 19;
	CaptionFont.TypefaceFontName = TEXT("Bold");
	Caption->SetFont(CaptionFont);
	Caption->SetColorAndOpacity(FLinearColor(.96f, .89f, .75f));
	Caption->SetJustification(ETextJustify::Center);
	Caption->SetAutoWrapText(true);
	Lines->AddChildToVerticalBox(Caption);
	Detail = Overlay->WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo DetailFont = Detail->GetFont();
	DetailFont.Size = 19;
	Detail->SetFont(DetailFont);
	Detail->SetColorAndOpacity(FLinearColor(.91f, .94f, 1.f));
	Detail->SetJustification(ETextJustify::Center);
	Detail->SetAutoWrapText(true);
	Lines->AddChildToVerticalBox(Detail);
	Overlay->SetVisibility(ESlateVisibility::HitTestInvisible);
	Overlay->AddToViewport(27);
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
}

void ACountyOpeningSequence::BuildSets()
{
	Sets = CreateSet(*GetWorld(), *this, SetOrigin);
	Coach = CreateSet(*GetWorld(), *this, SetOrigin + FVector(2500, 1700, 0));
	FActorSpawnParameters AirportSpawn;
	AirportSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CinematicAirport = GetWorld()->SpawnActor<ACountyRegionalAirport>(SecondAirportOrigin, FRotator::ZeroRotator,
		AirportSpawn);
	if (!Sets || !Coach || !CinematicAirport)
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
	UMaterialInterface* Wood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Walnut.MI_TownHall_Walnut"));
	UMaterialInterface* Stone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Limestone.MI_TownHall_Limestone"));
	UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Materials/MI_CountyDarkMetal.MI_CountyDarkMetal"));
	UMaterialInterface* White = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Porcelain.MI_TownHall_Porcelain"));
	UMaterialInterface* Brass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/County/Environment/TownHall/MI_TownHall_Brass.MI_TownHall_Brass"));
	UMaterialInterface* Asphalt = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/SM_Roads_05/Materials/Roads_05/MT00036-Asphalt/MI_MT00036_Asphalt.MI_MT00036_Asphalt"));
	UMaterialInterface* GrassGround = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/County/Materials/M_CountyGrassGround.M_CountyGrassGround"));
	UMaterialInterface* Glow = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));
	UStaticMesh* Flowers = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Foliage_Vol01/Meshs/SM_Bush_Flower1.SM_Bush_Flower1"));
	UAnimSequence* DriverPose = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn.AS_QuaterniusDrivingLoop_Quinn"));

	// Recreate the phone-call bathroom in the cinematic world, so every scene in
	// this film belongs to the dedicated map and is built at ground height.
	HomeBathroom = CreateSet(*GetWorld(), *this, FVector(3000.f, 0.f, 8.f));
	if (HomeBathroom)
	{
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, White, FVector(0, 0, -12), FVector(5, 4, .24));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, White, FVector(0, 180, 150), FVector(5, .25, 3));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(62, 131, 48), FVector(2.5, .82, .96));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, White, FVector(62, 131, 101), FVector(2.59, .91, .1));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Wood, FVector(88, 160, 186), FVector(1.8, .09, 1.48));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(88, 154, 186), FVector(1.69, .04, 1.37));
		ACountyRegionalAirport::AddMesh(*HomeBathroom, Cube, Metal, FVector(-20, 116, 108), FVector(.65, .38, .04),
			FRotator(0, 23, 0));
		UPointLightComponent* BathroomLight = NewObject<UPointLightComponent>(HomeBathroom);
		BathroomLight->SetupAttachment(HomeBathroom->GetRootComponent());
		BathroomLight->SetRelativeLocation(FVector(48, 54, 235));
		BathroomLight->SetIntensity(1650.f);
		BathroomLight->SetAttenuationRadius(490.f);
		BathroomLight->SetLightColor(FLinearColor(.96f, .85f, .70f));
		BathroomLight->RegisterComponent();
	}

	// Stage the accident well away from the map's PlayerStart. The funeral,
	// lawyer, coach, and destination airport each occupy their own film set too.
	const FVector NightSet(-22000.f, 0.f, 8.f);
	AccidentCar = CreateSet(*GetWorld(), *this, NightSet);
	AccidentRoad = CreateSet(*GetWorld(), *this, NightSet);
	AccidentDeer = CreateSet(*GetWorld(), *this, NightSet + FVector(1200, 320, 0));
	AccidentPolice = CreateSet(*GetWorld(), *this, NightSet + FVector(-950, -160, 0));
	if (AccidentCar && AccidentDeer && AccidentPolice && AccidentRoad && SportsCar)
	{
		// The cinematic wreck uses County's existing car body, glazing, and four separate wheel meshes.
		ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCar, nullptr, FVector(0, 0, 18), FVector(1.0));
		ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCar, nullptr, FVector(0, 0, 18), FVector(1.0));
		if (SportsCarGlass)
		{
			ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCarGlass, nullptr, FVector(0, 0, 18), FVector(1.0));
			ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCarGlass, nullptr, FVector(0, 0, 18), FVector(1.0));
		}
		if (SportsCarWheel)
		{
			for (const float X : {-137.f, 137.f})
			{
				for (const float Side : {-1.f, 1.f})
				{
					const FVector WheelLocation(X, Side * 67.f, 35.f);
					const FRotator WheelRotation(0.f, 0.f, 90.f);
					ACountyRegionalAirport::AddMesh(*AccidentCar, SportsCarWheel, SportsCarWheelMaterial,
						WheelLocation, FVector(1.0), WheelRotation);
					ACountyRegionalAirport::AddMesh(*AccidentPolice, SportsCarWheel, SportsCarWheelMaterial,
						WheelLocation, FVector(1.0), WheelRotation);
				}
			}
		}
		AccidentPolice->SetActorHiddenInGame(true);
		for (const float Side : {-60.f, 60.f})
		{
			ACountyRegionalAirport::AddMesh(*AccidentPolice, Cube, Metal,
				FVector(-12.f, Side, 146.f), FVector(.42f, .18f, .07f));
			ACountyRegionalAirport::AddMesh(*AccidentPolice, Cube, Side < 0.f ? Brass : White,
				FVector(-12.f, Side, 156.f), FVector(.20f, .14f, .055f));
		}
		PoliceBeacon = NewObject<UPointLightComponent>(AccidentPolice);
		PoliceBeacon->SetupAttachment(AccidentPolice->GetRootComponent());
		PoliceBeacon->SetRelativeLocation(FVector(-25, 0, 170));
		PoliceBeacon->SetIntensity(0.f);
		PoliceBeacon->SetAttenuationRadius(780.f);
		PoliceBeacon->RegisterComponent();
		for (const float Side : {-63.f, 63.f})
		{
			USpotLightComponent* Headlight = NewObject<USpotLightComponent>(AccidentCar);
			Headlight->SetupAttachment(AccidentCar->GetRootComponent());
			Headlight->SetRelativeLocation(FVector(218, Side, 72));
			Headlight->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f));
			Headlight->SetIntensity(52000.f);
			Headlight->SetAttenuationRadius(2800.f);
			Headlight->SetOuterConeAngle(35.f);
			Headlight->RegisterComponent();
		}
		if (UStaticMesh* Deer = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Opening/Wildlife/SM_OpeningWhiteTail.SM_OpeningWhiteTail")))
		{
			ACountyRegionalAirport::AddMesh(*AccidentDeer, Deer, nullptr, FVector::ZeroVector, FVector(1.0));
		}

		// The driving surface and forest edge use assets already used in County gameplay.
		if (Plane)
		{
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, GrassGround, FVector(-400.f, 0.f, -22.f),
				FVector(16.f, 18.f, 1.f));
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, Asphalt, FVector(0, 0, -10), FVector(15.f, 6.8f, 1.f));
			// The road continues onto a visible 35-degree hillside with its upper lip aligned to the pavement.
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, Asphalt, FVector(2060.f, 0.f, -545.f),
				FVector(19.f, 10.5f, 1.f), FRotator(-35.f, 0.f, 0.f));
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Plane, GrassGround, FVector(2200.f, 0.f, -1160.f),
				FVector(16.f, 18.f, 1.f));
		}
		for (int32 X = -1300; X <= 850; X += 620)
		{
			ACountyRegionalAirport::AddMesh(*AccidentRoad, Cube, White,
				FVector(static_cast<float>(X), 0.f, -1.f), FVector(1.6f, .055f, .02f));
		}
		UStaticMesh* CliffRockA = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock01.SM_CountyForest_Rock01"));
		UStaticMesh* CliffRockB = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock02.SM_CountyForest_Rock02"));
		UStaticMesh* CliffRockC = LoadObject<UStaticMesh>(nullptr,
			TEXT("/Game/County/Environment/Meshes/Foliage/SM_CountyForest_Rock03.SM_CountyForest_Rock03"));
		UStaticMesh* CliffRocks[] = {CliffRockA, CliffRockB, CliffRockC};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float X = 1490.f + Index * 510.f;
			const float Z = -545.f + (2060.f - X) * .70f;
			for (const float Side : {-1.f, 1.f})
			{
				if (CliffRocks[Index])
				{
					ACountyRegionalAirport::AddMesh(*AccidentRoad, CliffRocks[Index], nullptr,
						FVector(X, Side * 1010.f, Z - 60.f), FVector(2.1f + Index * .24f), FRotator(0.f, Index * 37.f, 0.f));
				}
			}
		}
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float X = -1100.f + Index * 450.f;
			const TCHAR* TreePath = (Index % 2 == 0)
				? TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_04.SM_CountyTree_04")
				: TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_07.SM_CountyTree_07");
			if (UStaticMesh* Tree = LoadObject<UStaticMesh>(nullptr, TreePath))
			{
				for (const float Side : {-1.f, 1.f})
				{
					const float Scale = 1.05f + static_cast<float>(Index % 3) * .08f;
					ACountyRegionalAirport::AddMesh(*AccidentRoad, Tree, nullptr,
						FVector(X, Side * (1120.f + static_cast<float>(Index % 3) * 90.f), -8.f),
						FVector(Scale), FRotator(0.f, Index * 13.f, 0.f));
				}
			}
		}
		for (const FVector Position : {FVector(110, -400, 330), FVector(540, 180, 220), FVector(1020, 610, 260)})
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(AccidentRoad);
			Light->SetupAttachment(AccidentRoad->GetRootComponent());
			Light->SetRelativeLocation(Position);
			Light->SetIntensity(850.f);
			Light->SetAttenuationRadius(1350.f);
			Light->SetLightColor(FLinearColor(.40f, .53f, .83f));
			Light->RegisterComponent();
		}
		NightFillLight = NewObject<UPointLightComponent>(AccidentRoad);
		NightFillLight->SetupAttachment(AccidentRoad->GetRootComponent());
		NightFillLight->SetRelativeLocation(FVector(110, -450, 560));
		NightFillLight->SetIntensity(44000.f);
		NightFillLight->SetAttenuationRadius(4800.f);
		NightFillLight->SetLightColor(FLinearColor(.78f, .84f, 1.f));
		NightFillLight->SetCastShadows(false);
		NightFillLight->RegisterComponent();
		NightRimLight = NewObject<UPointLightComponent>(AccidentRoad);
		NightRimLight->SetupAttachment(AccidentRoad->GetRootComponent());
		NightRimLight->SetRelativeLocation(FVector(-1050, 520, 390));
		NightRimLight->SetIntensity(26000.f);
		NightRimLight->SetAttenuationRadius(4200.f);
		NightRimLight->SetLightColor(FLinearColor(1.f, .68f, .42f));
		NightRimLight->SetCastShadows(false);
		NightRimLight->RegisterComponent();

		// Use the project's configured Niagara impact burst, then keep a short, readable
		// emissive flash and burning wreck glow in the dark crash shot.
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
				if (UMaterialInstanceDynamic* FlashMaterial = UMaterialInstanceDynamic::Create(GlowMaterial, ExplosionFlash))
				{
					FlashMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .22f, .025f, 1.f));
					ExplosionFlash->SetMaterial(0, FlashMaterial);
				}
				ExplosionFlash->SetVisibility(false);
			}
			if (WreckFire)
			{
				if (UMaterialInstanceDynamic* FireMaterial = UMaterialInstanceDynamic::Create(GlowMaterial, WreckFire))
				{
					FireMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .065f, .006f, 1.f));
					WreckFire->SetMaterial(0, FireMaterial);
				}
				WreckFire->SetVisibility(false);
			}
		}
		ExplosionLight = NewObject<UPointLightComponent>(AccidentRoad);
		ExplosionLight->SetupAttachment(AccidentRoad->GetRootComponent());
		ExplosionLight->SetIntensity(0.f);
		ExplosionLight->SetAttenuationRadius(1900.f);
		ExplosionLight->SetLightColor(FLinearColor(1.f, .25f, .035f));
		ExplosionLight->SetCastShadows(false);
		ExplosionLight->RegisterComponent();
		WreckFireLight = NewObject<UPointLightComponent>(AccidentRoad);
		WreckFireLight->SetupAttachment(AccidentRoad->GetRootComponent());
		WreckFireLight->SetIntensity(0.f);
		WreckFireLight->SetAttenuationRadius(1250.f);
		WreckFireLight->SetLightColor(FLinearColor(1.f, .18f, .025f));
		WreckFireLight->SetCastShadows(false);
		WreckFireLight->RegisterComponent();
	}
	if (AccidentCar)
	{
		// Father drives on the left; Mother rides in the passenger seat beside him.
		StageSpeaker(*AccidentCar, FVector(-20.f, -30.f, 108.f), FRotator::ZeroRotator, 1, 8, 6, DriverPose);
		StageSpeaker(*AccidentCar, FVector(-20.f, 30.f, 108.f), FRotator::ZeroRotator, 0, 5, 10, DriverPose);
	}

	// The funeral and lawyer's office share a backstage lot, with separate camera sightlines.
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, FVector(-160, 0, -12), FVector(13, 10, .25));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(170, 430, 154), FVector(8.4, .3, 3.4));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, FVector(588, 96, 150), FVector(.24, 6.4, 3.3));
	for (int32 Beam = -220; Beam < 565; Beam += 95)
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(Beam, 404, 161), FVector(.055, .16, 3.f));
	}
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(-8, 267, 50), FVector(.82, .55, 1.f));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(-8, 267, 102), FVector(.96, .71, .1), FRotator(9, 0, 0));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, White, FVector(-8, 264, 109), FVector(.51, .38, .035), FRotator(9, 0, 0));
		StageSpeaker(*Sets, FVector(-8, 324, 110), FRotator(0, -90, 0), 0, 5, 10);
	for (const FVector& LightPosition : {FVector(-130, 270, 235), FVector(95, 210, 185)})
	{
		UPointLightComponent* FuneralLight = NewObject<UPointLightComponent>(Sets);
		FuneralLight->SetupAttachment(Sets->GetRootComponent());
		FuneralLight->SetRelativeLocation(LightPosition);
		FuneralLight->SetIntensity(1050.f);
		FuneralLight->SetAttenuationRadius(900.f);
		FuneralLight->SetLightColor(FLinearColor(1.f, .86f, .71f));
		FuneralLight->SetCastShadows(false);
		FuneralLight->RegisterComponent();
	}
	for (const float X : {-112.f, 112.f})
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal, FVector(X, 21, 17), FVector(.81, 1.71, .32));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(X, 21, 46), FVector(.74, 2.03, .34));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, FVector(X, 21, 67), FVector(.81, 2.13, .105));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, FVector(X, 21, 73), FVector(.81, 2.13, .011));
		ACountyRegionalAirport::AddMesh(*Sets, Sphere, Wood, FVector(X, 21, 73), FVector(.8, 2.12, .36));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, FVector(X, -32, 88), FVector(.32, .17, .014));
		for (const float Side : {-1.f, 1.f})
		{
			for (const float Y : {-50.f, 25.f, 94.f})
			{
				ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, FVector(X + Side * 38, Y, 50), FVector(.045, .23, .115));
				ACountyRegionalAirport::AddMesh(*Sets, Cylinder, Brass, FVector(X + Side * 43, Y, 46), FVector(.05, .05, .4), FacesCamera + FRotator(90, 0, 0));
			}
		}
		ACountyRegionalAirport::AddMesh(*Sets, Flowers, nullptr, FVector(X, 72, 89), FVector(.37, .32, .24));
		ACountyRegionalAirport::AddMesh(*Sets, Flowers, nullptr, FVector(X - 12, 88, 85), FVector(.27, .29, .20), FRotator(0, 35, 0));
	}

	const FVector Office(670, 900, 0);
	// Reuse the already-integrated, attributed courthouse shell as the exterior
	// establishing shot for the estate-law office.
	// Keep the real courthouse facade on its own cinematic pad. The office interior
	// stays at Office so the two sets cannot intersect in the lawyer camera.
	const FVector LawyerExterior = Office + FVector(4700.f, 0.f, 0.f);
	if (UClass* CourthouseClass = LoadClass<AActor>(nullptr,
		TEXT("/Game/Buildings04/Buildings/Bp_Building05.Bp_Building05_C")))
	{
		FActorSpawnParameters BuildingSpawn;
		BuildingSpawn.Owner = this;
		BuildingSpawn.ObjectFlags |= RF_Transient;
		BuildingSpawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LawyerBuilding = GetWorld()->SpawnActor<AActor>(CourthouseClass,
			Sets->GetActorLocation() + LawyerExterior, FRotator(0.f, 90.f, 0.f), BuildingSpawn);
		if (LawyerBuilding)
		{
			LawyerBuilding->SetActorScale3D(FVector(1.4f));
			LawyerBuilding->SetActorEnableCollision(false);
			LawyerBuilding->SetActorHiddenInGame(true);
			ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, LawyerExterior + FVector(0, 0, -12), FVector(16, 18, .24f),
				FRotator::ZeroRotator, false);
			ACountyRegionalAirport::AddSign(*Sets, TEXT("HARRIS & PIKE   |   ESTATE LAW"),
				LawyerExterior + FVector(0, -1050, 405), 30.f, FacesCamera, FColor(53, 48, 39));
			UPointLightComponent* FacadeFill = NewObject<UPointLightComponent>(Sets);
			FacadeFill->SetupAttachment(Sets->GetRootComponent());
			FacadeFill->SetRelativeLocation(LawyerExterior + FVector(0.f, -850.f, 1050.f));
			FacadeFill->SetIntensity(18000.f);
			FacadeFill->SetAttenuationRadius(5200.f);
			FacadeFill->SetLightColor(FLinearColor(1.f, .91f, .77f));
			FacadeFill->SetCastShadows(false);
			FacadeFill->RegisterComponent();
		}
	}
	else
	{
		UE_LOG(LogTP_VehicleAdv, Warning,
			TEXT("CountyOpening: licensed Buildings04 courthouse shell could not be loaded for the lawyer exterior."));
	}
	// A full civic office room with a framed entry, proper side walls, ceiling,
	// windows, steps, and a named estate-law practice replaces the bare box room.
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, 0, -12), FVector(8, 7, .25));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, 0, 326), FVector(8.4, 7.4, .18));
	for (const float Side : {-1.f, 1.f})
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone,
			Office + FVector(Side * 785.f, 0.f, 150.f), FVector(.22f, 7.f, 3.1f));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood,
			Office + FVector(Side * 710.f, -345.f, 150.f), FVector(1.5f, .26f, 3.1f));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone,
			Office + FVector(Side * 400.f, 308.f, 150.f), FVector(4.f, .23f, 3.1f));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal,
			Office + FVector(Side * 250.f, 283.f, 166.f), FVector(1.12f, .035f, 1.23f), FRotator::ZeroRotator, false);
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass,
			Office + FVector(Side * 250.f, 263.f, 166.f), FVector(1.2f, .05f, 1.31f), FRotator::ZeroRotator, false);
	}
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, 308, 20), FVector(4, .23, .4));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, 308, 282), FVector(4, .23, .46));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, Office + FVector(0, -345, 296), FVector(8.25, .27, .28));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal, Office + FVector(0, -355, 184), FVector(2.65, .08, .035), FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, -500, -3), FVector(4.4, .75, .09));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, Office + FVector(0, -625, -9), FVector(5.1, .82, .08));
	ACountyRegionalAirport::AddSign(*Sets, TEXT("WILLOW & PIKE   |   ESTATE LAW"),
		Office + FVector(0, -375, 313), 22.f, FacesCamera, FColor(47, 43, 34));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, Office + FVector(0, 0, 41), FVector(2.1, .84, .86));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, White, Office + FVector(-18, -7, 85), FVector(.42, .27, .015));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, Office + FVector(-1, -19, 88), FVector(.148, .032, .023),
		FRotator(0, -24, 0));
	ACountyRegionalAirport::AddMesh(*Sets, Cylinder, Brass, Office + FVector(-8, -16, 88), FVector(.06, .06, .024));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, Office + FVector(5, -23, 88), FVector(.04, .053, .023));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal, Office + FVector(-65, 20, 106), FVector(.044, .044, .41));
	ACountyRegionalAirport::AddMesh(*Sets, Sphere, Brass, Office + FVector(90, 34, 119), FVector(.15, .15, .12));
	// Client seating, a filing cabinet, certificates, and books give the room
	// enough everyday detail to read as an occupied law practice.
	for (const float Side : {-1.f, 1.f})
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, Office + FVector(Side * 335.f, -35.f, 41.f), FVector(.8f, .72f, .82f));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, Office + FVector(Side * 335.f, -35.f, 88.f), FVector(.86f, .76f, .09f));
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass, Office + FVector(Side * 250.f, 308.f, 275.f), FVector(.72f, .025f, .57f), FRotator::ZeroRotator, false);
	}
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood, Office + FVector(535.f, 228.f, 68.f), FVector(.76f, .42f, 1.3f));
	for (int32 Shelf = 0; Shelf < 3; ++Shelf)
	{
		ACountyRegionalAirport::AddMesh(*Sets, Cube, Brass,
			Office + FVector(535.f, 228.f, 29.f + Shelf * 38.f), FVector(.79f, .44f, .035f));
		for (int32 Book = 0; Book < 5; ++Book)
		{
			const FLinearColor BookColors[] = {FLinearColor(.18f, .29f, .24f), FLinearColor(.44f, .19f, .12f),
				FLinearColor(.22f, .27f, .36f), FLinearColor(.66f, .47f, .22f), FLinearColor(.33f, .25f, .38f)};
			UStaticMeshComponent* BookMesh = ACountyRegionalAirport::AddMesh(*Sets, Cube, Wood,
				Office + FVector(485.f + Book * 22.f, 205.f, 47.f + Shelf * 38.f), FVector(.08f, .22f, .30f),
				FRotator(0.f, 0.f, 0.f), false);
			if (BookMesh)
			{
				if (UMaterialInstanceDynamic* BookMaterial = UMaterialInstanceDynamic::Create(White, BookMesh))
				{
					BookMaterial->SetVectorParameterValue(TEXT("BaseColor"), BookColors[Book]);
					BookMaterial->SetVectorParameterValue(TEXT("Color"), BookColors[Book]);
					BookMesh->SetMaterial(0, BookMaterial);
				}
			}
		}
	}
	ACountyRegionalAirport::AddMesh(*Sets, Cylinder, Brass, Office + FVector(-78.f, -24.f, 89.f),
		FVector(.09f, .09f, .15f), FRotator::ZeroRotator, false);
	StageSpeaker(*Sets, Office + FVector(0, 110, 110), FRotator(0.f, -130.f, 0.f), 1, 8, 6);
	UPointLightComponent* DeskLight = NewObject<UPointLightComponent>(Sets);
	DeskLight->SetupAttachment(Sets->GetRootComponent());
	DeskLight->SetRelativeLocation(Office + FVector(-130, -110, 235));
	DeskLight->SetIntensity(420.f);
	DeskLight->SetAttenuationRadius(1100.f);
	DeskLight->SetLightColor(FLinearColor(1.f, .86f, .72f));
	DeskLight->SetCastShadows(false);
	DeskLight->RegisterComponent();

	// The coach is staged outdoors in daylight: grass and pavement at wheel height,
	// a blue sky horizon, distant County trees, and broad soft fill on the bus.
	ACountyRegionalAirport::AddMesh(*Coach, Plane, GrassGround, FVector(0, 0, -24), FVector(78, 55, 1),
		FRotator::ZeroRotator, false);
	ACountyRegionalAirport::AddMesh(*Coach, Plane, Asphalt, FVector(0, 0, 0), FVector(27, 5.2, 1),
		FRotator::ZeroRotator, false);
	UStaticMeshComponent* DaySky = ACountyRegionalAirport::AddMesh(*Coach, Plane, Glow,
		FVector(0, 3800, 1120), FVector(64, 30, 1), FRotator(90, 0, 0), false);
	if (DaySky && Glow)
	{
		if (UMaterialInstanceDynamic* SkyMaterial = UMaterialInstanceDynamic::Create(Glow, DaySky))
		{
			SkyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(.12f, .31f, .58f, 1.f));
			DaySky->SetMaterial(0, SkyMaterial);
		}
	}
	for (const FVector& TreePosition : {FVector(-1180, 2550, 0), FVector(1260, 2680, 0),
		FVector(-1860, 3060, 0), FVector(1820, 3190, 0)})
	{
		const TCHAR* TreePath = TreePosition.X < 0.f
			? TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_04.SM_CountyTree_04")
			: TEXT("/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_07.SM_CountyTree_07");
		if (UStaticMesh* Tree = LoadObject<UStaticMesh>(nullptr, TreePath))
		{
			ACountyRegionalAirport::AddMesh(*Coach, Tree, nullptr, TreePosition, FVector(1.1f),
				FRotator(0.f, TreePosition.X * .03f, 0.f), false);
		}
	}
	for (const FVector& LightPosition : {FVector(-220, -550, 480), FVector(250, 120, 560), FVector(-260, 1000, 450)})
	{
		UPointLightComponent* DayFill = NewObject<UPointLightComponent>(Coach);
		DayFill->SetupAttachment(Coach->GetRootComponent());
		DayFill->SetRelativeLocation(LightPosition);
		DayFill->SetIntensity(2800.f);
		DayFill->SetAttenuationRadius(3200.f);
		DayFill->SetLightColor(FLinearColor(1.f, .91f, .78f));
		DayFill->SetCastShadows(false);
		DayFill->RegisterComponent();
	}
	ACountyRegionalAirport::AddMesh(*Coach, Cube, Metal, FVector(0, 0, 63), FVector(10.9, 2.35, .56));
	ACountyRegionalAirport::AddMesh(*Coach, Cube, White, FVector(0, 0, 121), FVector(10.75, 2.37, 1.1));
	ACountyRegionalAirport::AddMesh(*Coach, Cube, Metal, FVector(0, 0, 201), FVector(10.67, 2.3, .89));
	ACountyRegionalAirport::AddMesh(*Coach, Sphere, White, FVector(15, 0, 244), FVector(10.75, 2.34, .63));
	ACountyRegionalAirport::AddMesh(*Coach, Cube, White, FVector(8, 0, 182), FVector(10.6, 2.36, .06));
	for (const float X : {-387.f, 350.f})
	{
		for (const float Y : {-101.f, 101.f})
		{
			ACountyRegionalAirport::AddMesh(*Coach, Cylinder, Metal, FVector(X, Y, 47), FVector(1, 1, .36),
				FRotator(0, 0, 90));
		}
	}
	for (int32 Frame = -485; Frame <= 460; Frame += 118)
	{
		ACountyRegionalAirport::AddMesh(*Coach, Cube, White, FVector(Frame, -115, 209), FVector(.07, .06, .75));
	}
	ACountyRegionalAirport::AddMesh(*Coach, Cube, Metal, FVector(375, -121, 116), FVector(.87, .065, 1.31));
	ACountyRegionalAirport::AddSign(*Coach, TEXT("Greyhound"), FVector(-100, -121, 128), 51.f, FacesCamera,
		FColor(36, 67, 119));
	ACountyRegionalAirport::AddSign(*Coach, TEXT("AIRPORT EXPRESS"), FVector(489, -117, 211), 10.f, FacesCamera);
	Coach->SetActorHiddenInGame(true);
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Stone, FVector(1300, 1580, -12), FVector(30, 8, .24));
	ACountyRegionalAirport::AddMesh(*Sets, Cube, Metal, FVector(1570, 2150, 175), FVector(16, .36, 3.5));
	ACountyRegionalAirport::AddSign(*Sets, TEXT("DEPARTURES  /  AIRPORT COACH"), FVector(1480, 2126, 290), 37.f, FacesCamera);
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
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		bMotherDriveLinePlayed = false;
		bFatherDriveLinePlayed = false;
		bDeerReactionPlayed = false;
		bCrashSkidPlayed = false;
		bCrashImpactPlayed = false;
		bCrashBurstPlayed = false;
		break;
	case 1:
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		if (USoundBase* Ring = LoadObject<USoundBase>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_Phone_Ring.SFX_Phone_Ring")))
		{
			UGameplayStatics::PlaySound2D(this, Ring);
		}
		break;
	case 2:
		PlaceVisitor(
			Sets->GetActorLocation() + FVector(-245.f, -155.f, 110.f),
			Sets->GetActorLocation() + FVector(-8.f, 324.f, 145.f),
			true);
		bPlayedGrief = false;
		ShowObjective(LOCTEXT("Eulogist", "Eulogist"), LOCTEXT("EulogyFirst",
			"When the lights went out at the shop, your parents used to leave one lamp burning for anyone stranded on the county road."));
		Voice = TEXT("VO_FuneralEulogy");
		break;
	case 3:
		PlaceVisitor(
			Sets->GetActorLocation() + FVector(420.f, 735.f, 110.f),
			Sets->GetActorLocation() + FVector(670.f, 1010.f, 150.f),
			true);
		ShowObjective(LOCTEXT("Lawyer", "Estate lawyer"), LOCTEXT("LawyerFirst",
			"I’m sorry. Both your parents died before they could finish selling the old shop. The estate is settled."));
		Voice = TEXT("VO_LawyerInheritance");
		break;
	case 4:
		Coach->SetActorHiddenInGame(false);
		Coach->SetActorLocation(Sets->GetActorLocation() + FVector(1070.f, 6000.f, 0.f));
		PlaceVisitor(FVector::ZeroVector, FVector::ZeroVector, false);
		HideOverlay();
		break;
	case 5:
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
	if (!Player || !CinematicAirport || !Camera || !Sets || !Coach)
	{
		FinishFilm();
		return;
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
		const FVector Road = AccidentRoad ? AccidentRoad->GetActorLocation() : FVector(-22000.f, 0.f, 8.f);
		const float Drive = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(T / .58f, 0.f, 1.f));
		const float Fall = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((T - .58f) / .25f, 0.f, 1.f));
		FVector CarPosition = Road + FVector(FMath::Lerp(-1450.f, 1280.f, Drive), 0.f, 0.f);
		if (AccidentCar && AccidentDeer && AccidentPolice)
		{
			const float ContactKick = FMath::Clamp((T - .515f) / .035f, 0.f, 1.f);
			CarPosition += FVector(0.f, ContactKick * 52.f, FMath::Sin(ContactKick * PI) * 34.f);
			if (T < .58f)
			{
				AccidentCar->SetActorLocationAndRotation(CarPosition, FRotator(0.f, 0.f, ContactKick * 9.f));
			}
			else
			{
				const FVector Downhill(FMath::Cos(FMath::DegreesToRadians(35.f)), 0.f,
					-FMath::Sin(FMath::DegreesToRadians(35.f)));
				CarPosition = Road + FVector(1280.f, 0.f, 0.f) + Downhill * (1850.f * Fall);
				AccidentCar->SetActorLocationAndRotation(CarPosition,
					FRotator(35.f + 13.f * FMath::Sin(Fall * PI * 3.f), Fall * 125.f, Fall * 950.f));
			}
			const float DeerCrossing = FMath::SmoothStep(.46f, .56f, T);
			AccidentDeer->SetActorLocationAndRotation(Road + FVector(1200.f,
				FMath::Lerp(330.f, -330.f, DeerCrossing), 0.f), FRotator(0.f, -90.f, 0.f));
			const float PoliceArrival = FMath::Clamp((T - .82f) / .18f, 0.f, 1.f);
			AccidentPolice->SetActorHiddenInGame(PoliceArrival <= 0.f);
			AccidentPolice->SetActorLocation(Road + FVector(FMath::Lerp(-4200.f, -550.f, PoliceArrival), -160.f, 0.f));

			if (!bCrashBurstPlayed && T >= .525f)
			{
				bCrashBurstPlayed = true;
				if (CrashImpactVFX)
				{
					CrashImpactComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, CrashImpactVFX,
						CarPosition + FVector(100.f, 0.f, 125.f));
				}
			}
			const bool bExplosionVisible = T >= .525f && T < .59f;
			if (ExplosionFlash)
			{
				ExplosionFlash->SetWorldLocation(CarPosition + FVector(105.f, 0.f, 105.f));
				ExplosionFlash->SetVisibility(bExplosionVisible);
				const float FlashSize = FMath::Lerp(.15f, 3.6f, FMath::Clamp((T - .525f) / .04f, 0.f, 1.f));
				ExplosionFlash->SetWorldScale3D(FVector(FlashSize));
			}
			if (ExplosionLight)
			{
				ExplosionLight->SetWorldLocation(CarPosition + FVector(80.f, 0.f, 150.f));
				ExplosionLight->SetIntensity(bExplosionVisible
					? 56000.f * (1.f - FMath::Clamp((T - .525f) / .065f, 0.f, 1.f)) : 0.f);
			}
			const bool bWreckBurning = T >= .73f;
			if (WreckFire)
			{
				WreckFire->SetWorldLocation(CarPosition + FVector(45.f, 0.f, 125.f));
				WreckFire->SetVisibility(bWreckBurning);
				const float Flicker = 2.15f + .42f * FMath::Sin(ShotTime * 14.f);
				WreckFire->SetWorldScale3D(FVector(1.4f, 1.05f, Flicker));
			}
			if (WreckFireLight)
			{
				WreckFireLight->SetWorldLocation(CarPosition + FVector(35.f, 0.f, 185.f));
				WreckFireLight->SetIntensity(bWreckBurning ? 7600.f + 1250.f * FMath::Sin(ShotTime * 12.f) : 0.f);
			}
		}
		if (T < .38f)
		{
			// A close front three-quarter view keeps the two parents readable through the windshield.
			// Stay on the driver's-side window so the parents remain visible through
			// the cabin glass instead of staring into the headlight glare.
			Eye = CarPosition + FVector(-150.f, -760.f, 370.f);
			Aim = CarPosition + FVector(-20.f, 0.f, 140.f);
		FieldOfView = 69.f;
		}
		else if (T < .58f)
		{
			Eye = Road + FVector(980.f, -1850.f, 760.f);
			Aim = Road + FVector(FMath::Lerp(450.f, 1200.f, (T - .38f) / .20f), 0.f, 105.f);
			FieldOfView = 62.f;
		}
		else if (T < .83f)
		{
			Eye = Road + FVector(2050.f, -2250.f, 1150.f);
			Aim = CarPosition + FVector(80.f, 0.f, 100.f);
			FieldOfView = 58.f;
		}
		else
		{
			Eye = Road + FVector(2050.f, -2250.f, 1150.f);
			Aim = CarPosition + FVector(-80.f, -40.f, 120.f);
			FieldOfView = 58.f;
		}
		if (PoliceBeacon)
		{
			PoliceBeacon->SetIntensity(T > .82f ? 4200.f : 0.f);
			PoliceBeacon->SetLightColor(FMath::FloorToInt(ShotTime * 5.f) % 2
				? FLinearColor(.09f, .22f, 1.f) : FLinearColor(1.f, .025f, .018f));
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
			ShowObjective(LOCTEXT("DeerReactionSpeaker", "Mother"), LOCTEXT("DeerReactionCaption", "Oh—!") );
			if (USoundBase* Reaction = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_OpeningDeerGasp.SFX_OpeningDeerGasp")))
			{
				UGameplayStatics::PlaySound2D(this, Reaction, .78f);
			}
		}
		if (!bCrashSkidPlayed && ShotTime >= 7.12f)
		{
			bCrashSkidPlayed = true;
			if (USoundBase* Skid = LoadObject<USoundBase>(nullptr,
				TEXT("/Game/County/Audio/SFX/SFX_OpeningCrashSkid.SFX_OpeningCrashSkid")))
			{
				UGameplayStatics::PlaySound2D(this, Skid);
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
		const FVector Counter = HomeBathroom
			? HomeBathroom->GetActorLocation() : FVector(3000.f, 0.f, 8.f);
		Eye = Counter + FVector(-102, -74 + 24 * Move, 186 - 12 * Move);
		Aim = Counter + FVector(-20, 116, 105);
		FieldOfView = 44.f;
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
		Eye = Sets->GetActorLocation() + FMath::Lerp(FVector(-560, -600, 265), FVector(-455, -490, 230), Move);
		Aim = Sets->GetActorLocation() + FVector(-8, 205, 125);
		FieldOfView = 56.f;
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
		const FVector Origin = Sets->GetActorLocation();
		if (IsValid(LawyerBuilding))
		{
			LawyerBuilding->SetActorHiddenInGame(T >= .1225f);
		}
		const FVector BuildingEye = IsValid(LawyerBuilding)
			? LawyerBuilding->GetActorLocation() + FVector(0.f, -2600.f, 560.f)
			: Origin + FVector(670.f, -1700.f, 560.f);
		const FVector BuildingFocus = IsValid(LawyerBuilding)
			? LawyerBuilding->GetActorLocation() + FVector(0.f, 0.f, 260.f)
			: Origin + FVector(670.f, 900.f, 260.f);
		const FVector LawyerOfficeOrigin = Origin + FVector(670.f, 900.f, 0.f);
		const FVector LawyerFocus = LawyerOfficeOrigin + FVector(0.f, 110.f, 148.f);
		const FVector LawyerWideEye = LawyerOfficeOrigin + FVector(-430.f, -210.f, 245.f);
		const FVector LawyerCloseEye = LawyerOfficeOrigin + FVector(-320.f, -100.f, 178.f);
		const FVector PlayerFocus = VisitorPawn.IsValid()
			? VisitorPawn->GetActorLocation() + FVector(0.f, 0.f, 132.f)
			: Origin + FVector(1090.f, 1635.f, 132.f);
		const FVector PlayerEye = LawyerOfficeOrigin + FVector(-350.f, -210.f, 205.f);
		const float ReturnToPlayer = FMath::SmoothStep(.62f, .91f, T);
		if (T < .1225f)
		{
			Eye = BuildingEye;
			Aim = BuildingFocus;
			FieldOfView = 53.f;
		}
		else
		{
			Eye = FMath::Lerp(LawyerWideEye, LawyerCloseEye, FMath::SmoothStep(.14f, .52f, T));
			Aim = LawyerFocus;
		}
		if (T > .62f)
		{
			Eye = FMath::Lerp(LawyerCloseEye, PlayerEye, ReturnToPlayer);
			Aim = FMath::Lerp(LawyerFocus, PlayerFocus, ReturnToPlayer);
		}
		FieldOfView = FMath::Lerp(48.f, 54.f, ReturnToPlayer);
		if (!bAdvancedSubtitle && ShotTime >= 7.f)
		{
			bAdvancedSubtitle = true;
			ShowObjective(LOCTEXT("Lawyer", "Estate lawyer"), LOCTEXT("LawyerSecond",
				"They left you two hundred and fifty thousand dollars, and this key. You don’t have to decide what to do with it today."));
		}
		break;
	}
	case 4:
		Coach->SetActorLocation(Sets->GetActorLocation() + FVector(1070.f + 645.f * Move, 6000.f, 0.f));
		Eye = Coach->GetActorLocation() + FVector(0.f, -2300.f, 320.f);
		Aim = Coach->GetActorLocation() + FVector(0.f, -25.f, 135.f);
		FieldOfView = 65.f;
		break;
	default:
		CinematicAirport->SetAircraftApproach(T);
		Aim = CinematicAirport->GetAircraftPosition();
		Eye = Aim + FMath::Lerp(FVector(1150, 1720, 780), FVector(1580, 1280, 480), Move);
		FieldOfView = 57.f;
		break;
	}
	Camera->SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
	Camera->GetCameraComponent()->SetFieldOfView(FieldOfView);
	Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureBias = true;
	Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias = 0.f;
	Camera->GetCameraComponent()->PostProcessSettings.bOverride_ColorGain = Shot == 0;
	Camera->GetCameraComponent()->PostProcessSettings.ColorGain = FVector4(.72f, .80f, 1.f, 1.f);
	if (Player->PlayerCameraManager)
	{
		float Fade = FMath::Max(1.f - ShotTime / .42f, 1.f - (ShotLengths[Shot] - ShotTime) / .42f);
		if (Shot == 3)
		{
			// Briefly cover the exterior-to-interior cut so it reads as a clean edit.
			Fade = FMath::Max(Fade, 1.f - FMath::Abs(T - .1225f) / .0175f);
		}
		Player->PlayerCameraManager->SetManualCameraFade(FMath::Clamp(Fade, 0.f, 1.f), FLinearColor::Black, false);
	}
}

void ACountyOpeningSequence::FinishFilm()
{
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
	if (Sets)
	{
		TArray<AActor*> Attached;
		Sets->GetAttachedActors(Attached);
		for (AActor* Actor : Attached)
		{
			Actor->Destroy();
		}
		Sets->Destroy();
		Sets = nullptr;
	}
	if (Coach)
	{
		Coach->Destroy();
		Coach = nullptr;
	}
	for (AActor* Actor : {AccidentCar.Get(), AccidentDeer.Get(), AccidentPolice.Get(), AccidentRoad.Get(), HomeBathroom.Get()})
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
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
