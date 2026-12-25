// Copyright Epic Games, Inc. All Rights Reserved.

#include "Opening/CountyRegionalAirport.h"

#include "Combat/CountyRadioBroadcastSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FVector GateParking(-480, 3380, 0);
	const FRotator FacesRoad(0, -90, 0);
	const FRotator FacesApron(0, 90, 0);
}

ACountyRegionalAirport::ACountyRegionalAirport()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("AirportRoot")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SinkAsset(
		TEXT("/Game/County/Environment/TownHall/Fixtures/SM_TownHallBasin/StaticMeshes/SM_TownHallBasin.SM_TownHallBasin"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> AsphaltAsset(TEXT("/Game/County/Materials/MI_CountyRoadAsphalt.MI_CountyRoadAsphalt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PlasterAsset(TEXT("/Game/County/Environment/TownHall/MI_TownHall_Plaster.MI_TownHall_Plaster"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalAsset(TEXT("/Game/County/Materials/MI_CountyDarkMetal.MI_CountyDarkMetal"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FloorAsset(TEXT("/Game/County/Materials/MI_CountyInteriorFloor.MI_CountyInteriorFloor"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PorcelainAsset(TEXT("/Game/County/Environment/TownHall/MI_TownHall_Porcelain.MI_TownHall_Porcelain"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BrassAsset(TEXT("/Game/County/Environment/TownHall/MI_TownHall_Brass.MI_TownHall_Brass"));
	Cube = CubeAsset.Object;
	Sphere = SphereAsset.Object;
	Basin = SinkAsset.Object;
	Pavement = AsphaltAsset.Object;
	Wall = PlasterAsset.Object;
	Trim = MetalAsset.Object;
	Floor = FloorAsset.Object;
	Porcelain = PorcelainAsset.Object;
	Brass = BrassAsset.Object;
}

ACountyRegionalAirport* ACountyRegionalAirport::FindOrCreate(UWorld& World)
{
	for (TActorIterator<ACountyRegionalAirport> It(&World); It; ++It)
	{
		return *It;
	}
	const FVector Road = UCountyRadioBroadcastSubsystem::GetDriveInStartTransform().GetLocation();
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World.SpawnActor<ACountyRegionalAirport>(Road - FVector(0, 0, 23), FRotator::ZeroRotator, Spawn);
}

void ACountyRegionalAirport::BeginPlay()
{
	Super::BeginPlay();
	BuildTerminal();
	BuildAirfield();
	BuildAircraft();
}

UStaticMeshComponent* ACountyRegionalAirport::AddMesh(AActor& Owner, UStaticMesh* Mesh, UMaterialInterface* Material,
	const FVector& Local, const FVector& Scale, const FRotator& Rotation, bool bCollision)
{
	if (!Mesh)
	{
		return nullptr;
	}
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(&Owner);
	Component->SetupAttachment(Owner.GetRootComponent());
	Component->SetStaticMesh(Mesh);
	if (Material)
	{
		Component->SetMaterial(0, Material);
	}
	Component->SetRelativeLocationAndRotation(Local, Rotation);
	Component->SetRelativeScale3D(Scale);
	Component->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	Component->SetCanEverAffectNavigation(false);
	Component->RegisterComponent();
	return Component;
}

void ACountyRegionalAirport::AddSign(AActor& Owner, const FString& Text, const FVector& Local, float Size,
	const FRotator& Rotation, const FColor& Color)
{
	UTextRenderComponent* Sign = NewObject<UTextRenderComponent>(&Owner);
	Sign->SetupAttachment(Owner.GetRootComponent());
	Sign->SetRelativeLocationAndRotation(Local, Rotation);
	Sign->SetText(FText::FromString(Text));
	Sign->SetWorldSize(Size);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetTextRenderColor(Color);
	Sign->RegisterComponent();
}

void ACountyRegionalAirport::Box(const FVector& Center, const FVector& Size, UMaterialInterface* Material, bool bCollision)
{
	AddMesh(*this, Cube, Material, Center, Size / 100.0, FRotator::ZeroRotator, bCollision);
}

void ACountyRegionalAirport::BuildTerminal()
{
	Box(FVector(0, 426, -10), FVector(1520, 690, 24), Pavement);
	Box(FVector(0, 1520, -10), FVector(1640, 1560, 24), Floor);
	Box(FVector(0, 2550, -10), FVector(1640, 550, 24), Pavement);
	Box(FVector(0, 1516, 350), FVector(1710, 1640, 38), Trim);
	Box(FVector(0, 675, 295), FVector(1540, 250, 29), Trim);
	for (const float Side : {-1.f, 1.f})
	{
		const float Outer = Side * 810.f;
		Box(FVector(Outer, 1520, 166), FVector(24, 1560, 332), Wall);
		Box(FVector(Side * 490, 746, 162), FVector(641, 34, 324), Wall);
		Box(FVector(Side * 490, 2280, 162), FVector(641, 34, 324), Wall);
		Box(FVector(Side * 335, 561, 134), FVector(32, 34, 268), Trim);
		Box(FVector(Side * 175, 746, 126), FVector(28, 42, 253), Trim);
		Box(FVector(Side * 175, 2280, 126), FVector(28, 42, 253), Trim);
		Box(FVector(Side * 490, 735, 211), FVector(600, 12, 88), Trim, false);
		Box(FVector(Side * 680, 1320, 50), FVector(175, 51, 13), Trim);
		Box(FVector(Side * 680, 1340, 78), FVector(177, 11, 55), Trim);
	}
	for (const float DoorY : {745.f, 2280.f})
	{
		Box(FVector(0, DoorY, 290), FVector(320, 38, 78), Trim);
	}
	AddSign(*this, TEXT("ENTERPRISE COUNTY  REGIONAL"), FVector(0, 546, 297), 24.f, FacesRoad);
	AddSign(*this, TEXT("ARRIVALS"), FVector(0, 2304, 286), 36.f, FacesApron);
	AddSign(*this, TEXT("TAXI  /  GROUND TRANSPORT"), FVector(0, 770, 279), 16.f, FacesApron,
		FColor(209, 229, 242));

	Box(FVector(317, 1860, 149), FVector(22, 776, 298), Wall);
	Box(FVector(564, 2188, 146), FVector(510, 26, 292), Wall);
	Box(FVector(442, 1490, 147), FVector(264, 22, 294), Wall);
	Box(FVector(718, 1490, 271), FVector(188, 22, 47), Trim);
	AddSign(*this, TEXT("RESTROOM"), FVector(711, 1476, 272), 19.f, FacesRoad);
	AddSign(*this, TEXT("RESTROOM  >"), FVector(3, 1920, 240), 19.f, FacesApron, FColor(209, 229, 242));

	Box(FVector(545, 2172, 169), FVector(174, 8, 141), Brass, false);
	MirrorSurface = AddMesh(*this, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")),
		Trim, FVector(545, 2159, 169), FVector(1.64, 1.31, 1), FRotator(0, 0, -90));
	Box(FVector(545, 2136, 87), FVector(194, 93, 7), Porcelain);
	Box(FVector(545, 2154, 42), FVector(166, 46, 87), Trim);
	AddMesh(*this, Basin, nullptr, FVector(545, 2131, 93), FVector(0.8f), FRotator(0, 180, 0));
	for (const FVector& Location : {FVector(0, 1050, 320), FVector(0, 1880, 320), FVector(545, 2070, 313)})
	{
		Box(Location + FVector(0, 0, 11), FVector(198, 24, 7), Porcelain, false);
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(GetRootComponent());
		Light->SetRelativeLocation(Location);
		Light->SetAttenuationRadius(920.f);
		Light->SetIntensity(2900.f);
		Light->SetLightColor(FLinearColor(0.82f, 0.91f, 1.0f));
		Light->RegisterComponent();
	}
	AddSign(*this, TEXT("TAXI"), FVector(315, 352, 137), 28.f, FacesApron, FColor(241, 199, 108));
	Box(FVector(315, 352, 62), FVector(13, 13, 143), Trim);
}

void ACountyRegionalAirport::BuildAirfield()
{
	// Only add wide horizon grass when staged on the dedicated opening cinematic map;
	// on the main county map, the landscape already surrounds the regional terminal.
	if (GetWorld() && GetWorld()->GetMapName().EndsWith(TEXT("Lvl_OpeningCinematic")))
	{
		if (UMaterialInterface* Grass = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/County/Materials/M_CountyGrassGround.M_CountyGrassGround")))
		{
			if (UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
			{
				AddMesh(*this, Plane, Grass, FVector(-2000.f, 4000.f, -20.f), FVector(800.f, 800.f, 1.f),
					FRotator::ZeroRotator, false);
			}
		}
	}

	Box(FVector(0, 3310, -10), FVector(5200, 1800, 24), Floor);
	Box(FVector(-3500, 4730, -8), FVector(26000, 1400, 23), Pavement);
	Box(FVector(-1300, 4230, -8), FVector(1100, 1350, 25), Pavement);
	for (int32 X = -15000; X < 8200; X += 1050)
	{
		Box(FVector(X, 4730, 5), FVector(550, 18, 2), Porcelain, false);
	}
	for (const float Y : {4080.f, 5380.f})
	{
		Box(FVector(-3500, Y, 5), FVector(25500, 14, 2), Porcelain, false);
	}
	for (int32 Step = 0; Step < 6; ++Step)
	{
		const float Height = 13.f + 12.f * Step;
		Box(FVector(690, 2830 + 28 * Step, Height / 2), FVector(132, 30, Height), Trim);
	}
	Box(FVector(690, 3027, 37), FVector(132, 82, 74), Trim);
}

void ACountyRegionalAirport::BuildAircraft()
{
	Aircraft = GetWorld()->SpawnActor<AActor>();
	if (!Aircraft)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Aircraft, TEXT("Airframe"));
	Aircraft->SetRootComponent(Root);
	Root->RegisterComponent();

	UStaticMesh* AirlinerMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/County/Opening/Vehicles/SM_CountyAirliner.SM_CountyAirliner"));
	if (AirlinerMesh)
	{
		// Blender-authored regional twin-jet (2355 x 2198 x 785 cm, +X forward, wheels at Z=0).
		AddMesh(*Aircraft, AirlinerMesh, nullptr, FVector::ZeroVector, FVector(1.0f), FRotator::ZeroRotator, false);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("CountyRegionalAirport: missing Blender airliner mesh SM_CountyAirliner."));
		AddMesh(*Aircraft, Sphere, Porcelain, FVector(0, 0, 265), FVector(19, 2.0, 1.8));
	}
	SetAircraftApproach(1.f);
}

void ACountyRegionalAirport::SetAircraftApproach(float Progress)
{
	if (!IsValid(Aircraft))
	{
		return;
	}
	const float T = FMath::Clamp(Progress, 0.f, 1.f);
	const float Flight = FMath::Clamp(T / .62f, 0.f, 1.f);
	const float Rollout = FMath::SmoothStep(.58f, 1.f, T);
	// Touch down cleanly on the runway centerline (Y=4730, Z=3.5 above pavement top),
	// flare gently nose-up during descent, then taxi smoothly toward the terminal gate.
	FVector Position = FMath::Lerp(FVector(-14500.f, 4730.f, 4.f), FVector(-1800.f, 4730.f, 4.f), Flight);
	Position.Z += 1650.f * FMath::Square(1.f - Flight);
	Position = FMath::Lerp(Position, FVector(GateParking.X, GateParking.Y, 4.f), Rollout);
	// Smooth approach (-2.8 deg), gentle flare right before touchdown (+3.2 deg), level rollout (0 deg)!
	float PitchDeg = 0.f;
	if (Flight < 0.80f) { PitchDeg = -2.8f; }
	else if (Flight < 0.98f) { PitchDeg = FMath::Lerp(-2.8f, 3.2f, (Flight - 0.80f) / 0.18f); }
	else { PitchDeg = FMath::Lerp(3.2f, 0.f, FMath::Clamp(Rollout / 0.30f, 0.f, 1.f)); }
	const float TurnYawDeg = -18.f * FMath::Sin(Rollout * PI);
	Aircraft->SetActorLocationAndRotation(ToWorld(Position), FRotator(PitchDeg, TurnYawDeg, 0.f));
}

FVector ACountyRegionalAirport::GetAircraftPosition() const
{
	return IsValid(Aircraft) ? Aircraft->GetActorLocation() : ToWorld(FVector(GateParking.X, GateParking.Y, 4.f));
}

bool ACountyRegionalAirport::IsAtMirror(const FVector& Position) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(Position);
	return Local.X > 420.f && Local.X < 670.f && Local.Y > 1910.f && Local.Y < 2160.f
		&& FMath::Abs(Local.Z - 98.f) < 110.f;
}

void ACountyRegionalAirport::UpdateMirror(APawn* Visitor)
{
	if (!IsValid(Visitor) || !MirrorSurface || !IsAtMirror(Visitor->GetActorLocation())
		|| GetWorld()->GetTimeSeconds() < NextMirrorFrame)
	{
		return;
	}
	NextMirrorFrame = GetWorld()->GetTimeSeconds() + .055;
	if (!MirrorCapture)
	{
		UMaterialInterface* Screen = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
		if (!Screen)
		{
			return;
		}
		MirrorTarget = NewObject<UTextureRenderTarget2D>(this);
		MirrorTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
		MirrorTarget->InitAutoFormat(480, 384);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Screen, this);
		Material->SetTextureParameterValue(TEXT("SlateUI"), MirrorTarget);
		MirrorSurface->SetMaterial(0, Material);

		MirrorCapture = NewObject<USceneCaptureComponent2D>(this);
		MirrorCapture->SetupAttachment(GetRootComponent());
		MirrorCapture->SetRelativeLocationAndRotation(FVector(545, 2150, 171), FacesRoad);
		MirrorCapture->FOVAngle = 58.f;
		MirrorCapture->CaptureSource = SCS_FinalColorLDR;
		MirrorCapture->TextureTarget = MirrorTarget;
		MirrorCapture->bCaptureEveryFrame = false;
		MirrorCapture->bCaptureOnMovement = false;
		MirrorCapture->ShowFlags.SetMotionBlur(false);
		MirrorCapture->ShowFlags.SetLumenGlobalIllumination(false);
		MirrorCapture->ShowFlags.SetLumenReflections(false);
		MirrorCapture->HideComponent(MirrorSurface);
		MirrorCapture->RegisterComponent();
	}
	MirrorCapture->CaptureSceneDeferred();
}
