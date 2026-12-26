// Copyright Epic Games, Inc. All Rights Reserved.

#include "Lifecycle/CountyCharacterPreview.h"

#include "Animation/AnimSequence.h"
#include "Character/CountyCharacterAppearanceComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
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
	constexpr int32 PreviewWidth = 768;
	constexpr int32 PreviewHeight = 1024;
	const FVector PreviewLocation(0.0, 0.0, 100000.0);
	const FVector FullCameraOffset(400.0, 82.0, 14.0);
	const FVector FaceCameraOffset(210.0, 20.0, 3.0);
}

ACountyCharacterPreview::ACountyCharacterPreview()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	PrimaryActorTick.TickInterval = 1.0f / 30.0f;
	bReplicates = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StudioRoot")));
	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PreviewCamera"));
	Capture->SetupAttachment(GetRootComponent());
	Capture->ProjectionType = ECameraProjectionMode::Orthographic;
	Capture->OrthoWidth = 165.0f;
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
		Light->SetAttenuationRadius(700.0f);
		Light->SetCastShadows(false);
	};
	AddLight(TEXT("KeyLight"), FVector(210.0, -110.0, 175.0), 22.0f, FLinearColor(1.0f, 0.92f, 0.84f));
	AddLight(TEXT("FillLight"), FVector(180.0, 150.0, 65.0), 12.0f, FLinearColor(0.84f, 0.90f, 1.0f));
	AddLight(TEXT("RimLight"), FVector(-150.0, 35.0, 155.0), 15.0f, FLinearColor(0.88f, 0.93f, 1.0f));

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

UCountyCharacterAppearanceComponent* ACountyCharacterPreview::GetPreviewAppearanceComponent() const
{
	return PreviewBody ? PreviewBody->GetAppearanceComponent() : nullptr;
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
	RenderTarget->ClearColor = FLinearColor(0.05f, 0.065f, 0.09f, 1.0f);
	RenderTarget->InitAutoFormat(PreviewWidth, PreviewHeight);
	Capture->TextureTarget = RenderTarget;

	OwnerWidget = &Widget;
	Widget.OnPreviewSelection.AddUniqueDynamic(this, &ACountyCharacterPreview::UpdateAppearance);
	Widget.OnPreviewClosed.AddUObject(this, &ACountyCharacterPreview::HandlePreviewClosed);
	Widget.OnPreviewFocusChanged.AddUObject(this, &ACountyCharacterPreview::HandleFocusChanged);
	Widget.OnPresetApplied.AddUObject(this, &ACountyCharacterPreview::HandlePresetSelected);
	Widget.OnDetailAppearanceChanged.AddUObject(this, &ACountyCharacterPreview::HandleDetailAppearanceChanged);
	Widget.OnFaceMorphChanged.AddUObject(this, &ACountyCharacterPreview::HandleFaceMorphChanged);
	Widget.OnBodyShapeChanged.AddUObject(this, &ACountyCharacterPreview::HandleBodyShapeChanged);
	Widget.OnPreviewSpinRequested.AddUObject(this, &ACountyCharacterPreview::HandleSpinRequested);

	Widget.PublishPreviewSelection();
	Widget.SetPreviewTexture(RenderTarget);
	return true;
}

void ACountyCharacterPreview::RefreshShowOnlyMeshes()
{
	if (!Capture || !PreviewBody)
	{
		return;
	}
	Capture->ClearShowOnlyComponents();
	TInlineComponentArray<UMeshComponent*> Meshes(PreviewBody);
	for (UMeshComponent* Mesh : Meshes)
	{
		if (!Mesh)
		{
			continue;
		}
		Mesh->SetLightingChannels(false, true, false);
		Mesh->SetVisibleInSceneCaptureOnly(true);
		Mesh->SetCastShadow(false);
		if (USkeletalMeshComponent* SkelMesh = Cast<USkeletalMeshComponent>(Mesh))
		{
			SkelMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		Capture->ShowOnlyComponent(Mesh);
	}
}

void ACountyCharacterPreview::HandleFocusChanged(const int32 FocusMode)
{
	ActiveFocusMode = FocusMode;
	UpdateCameraTarget(0.0f, CurrentFocusPos.IsNearlyZero());
}

void ACountyCharacterPreview::HandlePresetSelected(const int32 PresetIndex)
{
	if (UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent())
	{
		Appearance->ApplyCharacterPreset(PresetIndex, false);
		Appearance->SetCutsceneHeadVisible(true);
		RefreshShowOnlyMeshes();
		UpdateCameraTarget(0.0f, false);
		if (Capture)
		{
			Capture->CaptureScene();
		}
	}
}

void ACountyCharacterPreview::HandleDetailAppearanceChanged(
	const int32 SkinIdx,
	const int32 EyeIdx,
	const int32 FacialHairIdx,
	const int32 MakeupIdx,
	const int32 PiercingIdx)
{
	if (UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent())
	{
		Appearance->ApplyDetailAppearance(SkinIdx, EyeIdx, FacialHairIdx, MakeupIdx, PiercingIdx, false);
		Appearance->SetCutsceneHeadVisible(true);
		RefreshShowOnlyMeshes();
		if (Capture)
		{
			Capture->CaptureScene();
		}
	}
}

void ACountyCharacterPreview::HandleFaceMorphChanged(const FName MorphBaseName, const float SignedValue)
{
	if (UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent())
	{
		Appearance->SetFacialMorphValue(MorphBaseName, SignedValue);
		if (Capture)
		{
			Capture->CaptureScene();
		}
	}
}

void ACountyCharacterPreview::HandleBodyShapeChanged(
	const float Height01,
	const float BodyFat01,
	const float Muscularity01,
	const float Proportions01,
	const float Chest01,
	const float AgeMature01)
{
	if (UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent())
	{
		Appearance->SetBodyShapeValues(Height01, BodyFat01, Muscularity01, Proportions01, Chest01, AgeMature01, false);
		if (Capture)
		{
			Capture->CaptureScene();
		}
	}
}

void ACountyCharacterPreview::HandleSpinRequested(const float DeltaYawDegrees)
{
	TargetPreviewYaw += DeltaYawDegrees;
}

void ACountyCharacterPreview::UpdateAppearance(int32 Body, int32 Face, int32 Hair, int32 Shirt, int32 Pants, int32 Shoes, int32 Hat, int32 Outfit)
{
	UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent();
	if (!Appearance || !Appearance->ApplyCustomizationIndices(Body, Face, Hair, Shirt, Pants, Shoes, Hat, false, Outfit))
	{
		return;
	}
	Appearance->SetCutsceneHeadVisible(true);
	RefreshShowOnlyMeshes();
	UpdateCameraTarget(0.0f, CurrentFocusPos.IsNearlyZero());
	Capture->CaptureScene();
}

void ACountyCharacterPreview::UpdateCameraTarget(const float DeltaSeconds, const bool bSnap)
{
	UCountyCharacterAppearanceComponent* Appearance = GetPreviewAppearanceComponent();
	USkeletalMeshComponent* BodyMesh = Appearance ? Appearance->GetPresentationMesh() : nullptr;
	if (!BodyMesh)
	{
		return;
	}
	BodyMesh->UpdateBounds();
	FVector TargetFocus = BodyMesh->Bounds.Origin;
	float TargetWidth = 165.0f;
	FVector Offset = FullCameraOffset;

	const FVector BoundsMin = BodyMesh->Bounds.GetBox().Min;
	const FVector BoundsMax = BodyMesh->Bounds.GetBox().Max;
	const float Height = FMath::Max(100.0f, BoundsMax.Z - BoundsMin.Z);

	if (ActiveFocusMode == 1) // Tight FACE ZOOM for Modify Face (eyes, makeup, facial hair, 3D piercings!)
	{
		const int32 HeadIdx = BodyMesh->GetBoneIndex(TEXT("head"));
		TargetFocus = (HeadIdx != INDEX_NONE)
			? BodyMesh->GetBoneLocation(TEXT("head")) + FVector(0.0f, 0.0f, 10.0f)
			: FVector(BodyMesh->Bounds.Origin.X, BodyMesh->Bounds.Origin.Y, BoundsMax.Z - Height * 0.11f);
		TargetWidth = 30.0f;
		Offset = FaceCameraOffset;
	}
	else if (ActiveFocusMode == 2) // Upper body / shirt
	{
		TargetFocus.Z = BoundsMin.Z + Height * 0.68f;
		TargetWidth = 86.0f;
		Offset = FullCameraOffset * 0.72f;
	}
	else if (ActiveFocusMode == 3) // Lower body / pants & shoes
	{
		TargetFocus.Z = BoundsMin.Z + Height * 0.30f;
		TargetWidth = 96.0f;
		Offset = FullCameraOffset * 0.76f;
	}

	if (bSnap || DeltaSeconds <= 0.0f)
	{
		CurrentFocusPos = TargetFocus;
		CurrentOrthoWidth = TargetWidth;
	}
	else
	{
		CurrentFocusPos = FMath::VInterpTo(CurrentFocusPos, TargetFocus, DeltaSeconds, 9.0f);
		CurrentOrthoWidth = FMath::FInterpTo(CurrentOrthoWidth, TargetWidth, DeltaSeconds, 9.0f);
	}
	Capture->OrthoWidth = CurrentOrthoWidth;
	const FVector ViewLocation = CurrentFocusPos + Offset;
	Capture->SetWorldLocationAndRotation(ViewLocation, (CurrentFocusPos - ViewLocation).Rotation());
}

void ACountyCharacterPreview::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UCharacterCustomizationWidget* Widget = OwnerWidget.Get();
	if (Widget && Widget->IsInViewport())
	{
		bWasDisplayed = true;
		if (PreviewBody && !FMath::IsNearlyEqual(CurrentPreviewYaw, TargetPreviewYaw, 0.05f))
		{
			CurrentPreviewYaw = FMath::FInterpTo(CurrentPreviewYaw, TargetPreviewYaw, DeltaSeconds, 10.0f);
			PreviewBody->SetActorRotation(FRotator(0.0f, CurrentPreviewYaw, 0.0f));
		}
		UpdateCameraTarget(DeltaSeconds, false);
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
		Widget->OnPreviewFocusChanged.RemoveAll(this);
		Widget->OnPresetApplied.RemoveAll(this);
		Widget->OnDetailAppearanceChanged.RemoveAll(this);
		Widget->OnFaceMorphChanged.RemoveAll(this);
		Widget->OnBodyShapeChanged.RemoveAll(this);
		Widget->OnPreviewSpinRequested.RemoveAll(this);
		Widget->SetPreviewTexture(nullptr);
	}
	if (IsValid(PreviewBody) && EndPlayReason == EEndPlayReason::Destroyed)
	{
		PreviewBody->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
