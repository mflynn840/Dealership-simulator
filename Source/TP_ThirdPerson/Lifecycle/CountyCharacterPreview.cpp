// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyCharacterPreview.h"

#include "Animation/AnimSequence.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CountySimUI/CharacterCustomizationWidget.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/App.h"
#include "TP_ThirdPersonCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 PreviewWidth = 512;
	constexpr int32 PreviewHeight = 768;
	const FVector PreviewLocation(0.0, 0.0, 100000.0);
	const FVector CameraOffset(410.0, 88.0, 18.0);
}

ACountyCharacterPreview::ACountyCharacterPreview()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	PrimaryActorTick.TickInterval = 1.0f / 20.0f;
	bReplicates = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StudioRoot")));
	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PreviewCamera"));
	Capture->SetupAttachment(GetRootComponent());
	Capture->ProjectionType = ECameraProjectionMode::Orthographic;
	Capture->OrthoWidth = 145.0f;
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Capture->CaptureSource = SCS_FinalColorLDR;
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->ShowFlags.SetAtmosphere(false);
	Capture->ShowFlags.SetFog(false);
	Capture->ShowFlags.SetMotionBlur(false);
	Capture->PostProcessSettings.bOverride_AutoExposureMethod = true;
	Capture->PostProcessSettings.AutoExposureMethod = AEM_Manual;
	Capture->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Capture->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
	Capture->PostProcessSettings.bOverride_DynamicGlobalIlluminationMethod = true;
	Capture->PostProcessSettings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	Capture->PostProcessSettings.bOverride_ReflectionMethod = true;
	Capture->PostProcessSettings.ReflectionMethod = EReflectionMethod::None;

	const auto AddLight = [this](const FName Name, const FVector& Offset, float Intensity, const FLinearColor& Color)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
		Light->SetupAttachment(GetRootComponent());
		Light->SetRelativeLocation(Offset);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetLightingChannels(false, true, false);
		Light->SetLightColor(Color);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Intensity);
		Light->SetAttenuationRadius(600.0f);
		Light->SetCastShadows(false);
	};
	AddLight(TEXT("KeyLight"), FVector(190.0, -125.0, 185.0), 78.0f, FLinearColor(1.0f, 0.93f, 0.85f));
	AddLight(TEXT("FillLight"), FVector(160.0, 160.0, 40.0), 44.0f, FLinearColor(0.77f, 0.87f, 1.0f));
	AddLight(TEXT("RimLight"), FVector(-160.0, 40.0, 156.0), 56.0f, FLinearColor(0.83f, 0.92f, 1.0f));

	static ConstructorHelpers::FClassFinder<ATP_ThirdPersonCharacter> GameCharacter(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (GameCharacter.Succeeded())
	{
		if (const USkeletalMeshComponent* Source = GetDefault<ATP_ThirdPersonCharacter>(GameCharacter.Class)->GetMesh())
		{
			PoseSourceMesh = Source->GetSkeletalMeshAsset();
			PoseSourceTransform = Source->GetRelativeTransform();
		}
	}
	static ConstructorHelpers::FObjectFinder<UAnimSequence> GameIdle(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	IdlePose = GameIdle.Object;
}

ACountyCharacterPreview* ACountyCharacterPreview::CreateFor(UCharacterCustomizationWidget* Widget)
{
	if (!IsValid(Widget))
	{
		return nullptr;
	}
	Widget->SetCreationMode();
	UWorld* World = Widget->GetWorld();
	if (!World || !FApp::CanEverRender() || World->GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACountyCharacterPreview* Studio = World->SpawnActor<ACountyCharacterPreview>(
		StaticClass(), PreviewLocation, FRotator::ZeroRotator, Spawn);
	if (Studio && !Studio->Initialize(*Widget))
	{
		Studio->Destroy();
		Studio = nullptr;
	}
	return Studio;
}

bool ACountyCharacterPreview::Initialize(UCharacterCustomizationWidget& Widget)
{
	if (!PoseSourceMesh)
	{
		return false;
	}

	FActorSpawnParameters Spawn;
	Spawn.Owner = this;
	Spawn.ObjectFlags |= RF_Transient;
	Spawn.bDeferConstruction = true;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PreviewBody = GetWorld()->SpawnActor<ATP_ThirdPersonCharacter>(
		ACountyPreviewBody::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Spawn);
	if (!PreviewBody)
	{
		return false;
	}
	PreviewBody->AutoPossessAI = EAutoPossessAI::Disabled;
	PreviewBody->SetReplicates(false);
	PreviewBody->SetActorEnableCollision(false);
	PreviewBody->Tags.Remove(TEXT("Player"));
	PreviewBody->GetCharacterMovement()->DisableMovement();
	PreviewBody->GetMesh()->SetSkeletalMeshAsset(PoseSourceMesh);
	PreviewBody->GetMesh()->SetRelativeTransform(PoseSourceTransform);
	PreviewBody->FinishSpawning(FTransform(GetActorLocation()));
	if (IdlePose)
	{
		PreviewBody->GetMesh()->PlayAnimation(IdlePose, true);
	}
	PreviewBody->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	RenderTarget = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	RenderTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
	RenderTarget->ClearColor = FLinearColor::Black;
	RenderTarget->InitAutoFormat(PreviewWidth, PreviewHeight);
	Capture->TextureTarget = RenderTarget;

	OwnerWidget = &Widget;
	Widget.OnPreviewSelection.AddUniqueDynamic(this, &ACountyCharacterPreview::UpdateAppearance);
	Widget.OnPreviewClosed.AddUObject(this, &ACountyCharacterPreview::HandlePreviewClosed);
	Widget.PublishPreviewSelection();
	Widget.SetPreviewTexture(RenderTarget);
	return true;
}

void ACountyCharacterPreview::UpdateAppearance(int32 Body, int32 Face, int32 Hair, int32 Shirt, int32 Pants, int32 Shoes, int32 Hat, int32 Outfit)
{
	UCountyCharacterAppearanceComponent* Appearance = PreviewBody ? PreviewBody->GetAppearanceComponent() : nullptr;
	if (!Appearance || !Appearance->ApplyCustomizationIndices(Body, Face, Hair, Shirt, Pants, Shoes, Hat, false, Outfit))
	{
		return;
	}
	Capture->ClearShowOnlyComponents();
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(PreviewBody);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		Mesh->SetLightingChannels(false, true, false);
		Mesh->SetVisibleInSceneCaptureOnly(true);
		Mesh->SetCastShadow(false);
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Capture->ShowOnlyComponent(Mesh);
	}

	FVector Focus = GetActorLocation();
	if (USkeletalMeshComponent* BodyMesh = Appearance->GetPresentationMesh())
	{
		BodyMesh->UpdateBounds();
		Focus = BodyMesh->Bounds.Origin;
	}
	const FVector ViewLocation = Focus + CameraOffset;
	Capture->SetWorldLocationAndRotation(ViewLocation, (Focus - ViewLocation).Rotation());
}

void ACountyCharacterPreview::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UCharacterCustomizationWidget* Widget = OwnerWidget.Get();
	if (Widget && Widget->IsInViewport())
	{
		bWasDisplayed = true;
		Capture->CaptureSceneDeferred();
	}
	else if (!Widget || bWasDisplayed)
	{
		Destroy();
	}
}

void ACountyCharacterPreview::HandlePreviewClosed()
{
	Destroy();
}

void ACountyCharacterPreview::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCharacterCustomizationWidget* Widget = OwnerWidget.Get())
	{
		Widget->OnPreviewSelection.RemoveDynamic(this, &ACountyCharacterPreview::UpdateAppearance);
		Widget->OnPreviewClosed.RemoveAll(this);
		Widget->SetPreviewTexture(nullptr);
	}
	if (IsValid(PreviewBody) && EndPlayReason == EEndPlayReason::Destroyed)
	{
		PreviewBody->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
