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
	const FVector GateParking(120, 3180, 280);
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
	Box(FVector(0, 3310, -10), FVector(4700, 1620, 24), Floor);
	Box(FVector(-3500, 4730, -8), FVector(22800, 950, 23), Pavement);
	Box(FVector(-1300, 4230, -8), FVector(900, 1150, 25), Pavement);
	for (int32 X = -13750; X < 7700; X += 1050)
	{
		Box(FVector(X, 4730, 5), FVector(550, 16, 2), Porcelain, false);
	}
	for (const float Y : {4280.f, 5180.f})
	{
		Box(FVector(-3500, Y, 5), FVector(22300, 12, 2), Porcelain, false);
	}
	for (int32 Step = 0; Step < 6; ++Step)
	{
		const float Height = 13.f + 12.f * Step;
		Box(FVector(690, 2830 + 28 * Step, Height / 2), FVector(132, 30, Height), Trim);
	}
	Box(FVector(690, 3027, 37), FVector(132, 82, 74), Trim);

	// The runway sits on an otherwise empty map. Use broad emissive horizon walls
	// behind the approach and gate so the camera never exposes the empty black world.
	UMaterialInterface* SkyGlow = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));
	for (const TPair<FVector, FVector>& BackdropWall : {
		TPair<FVector, FVector>(FVector(-26000.f, 0.f, 3800.f), FVector(.12f, 340.f, 76.f)),
		TPair<FVector, FVector>(FVector(0.f, -13500.f, 3800.f), FVector(340.f, .12f, 76.f))})
	{
		UStaticMeshComponent* SkyBackdrop = AddMesh(*this, Cube, SkyGlow, BackdropWall.Key, BackdropWall.Value,
			FRotator::ZeroRotator, false);
		if (SkyBackdrop && SkyGlow)
		{
			if (UMaterialInstanceDynamic* SkyMaterial = UMaterialInstanceDynamic::Create(SkyGlow, SkyBackdrop))
			{
				SkyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(.09f, .25f, .48f, 1.f));
				SkyBackdrop->SetMaterial(0, SkyMaterial);
			}
		}
	}
	for (const float X : {-10500.f, -5200.f, -900.f})
	{
		UPointLightComponent* ApproachFill = NewObject<UPointLightComponent>(this);
		ApproachFill->SetupAttachment(GetRootComponent());
		ApproachFill->SetRelativeLocation(FVector(X, 4730.f, 920.f));
		ApproachFill->SetIntensity(9000.f);
		ApproachFill->SetAttenuationRadius(6500.f);
		ApproachFill->SetLightColor(FLinearColor(.82f, .9f, 1.f));
		ApproachFill->SetCastShadows(false);
		ApproachFill->RegisterComponent();
	}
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
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const auto Section = [this](UStaticMesh* Mesh, UMaterialInterface* Material, FVector Local,
		FVector Scale, const FRotator& Rotation = FRotator::ZeroRotator)
	{
		AddMesh(*Aircraft, Mesh, Material, Local, Scale, Rotation);
	};
	Section(Sphere, Porcelain, FVector::ZeroVector, FVector(19, 2.0, 1.8));
	Section(Sphere, Porcelain, FVector(760, 0, 0), FVector(3.1, 1.65, 1.55));
	Section(Sphere, Trim, FVector(760, 0, 48), FVector(2.0, 1.18, .62), FRotator(0, 0, -7));
	for (const float Side : {-1.f, 1.f})
	{
		// Swept wing panels, tailplane, turbofan nacelle and landing gear make
		// the silhouette read as an airliner instead of a cluster of spheres.
		Section(Cube, Porcelain, FVector(-150, Side * 400, -20), FVector(5.4, 4.0, .13),
			FRotator(0, Side * 5.f, 0));
		Section(Cube, Porcelain, FVector(-330, Side * 710, -18), FVector(4.1, 2.2, .10),
			FRotator(0, Side * 8.f, 0));
		Section(Cube, Porcelain, FVector(-780, Side * 190, 55), FVector(1.9, 2.0, .09));
		Section(Sphere, Trim, FVector(15, Side * 390, -112), FVector(2.2, .92, .88));
		if (Cylinder)
		{
			Section(Cylinder, Trim, FVector(-130, Side * 445, -108), FVector(.82, .82, 2.4f), FRotator(90, 0, 0));
			Section(Cylinder, Trim, FVector(105, Side * 445, -108), FVector(.69, .69, .12f), FRotator(90, 0, 0));
			Section(Cylinder, Trim, FVector(-160, Side * 215, -267), FVector(.50, .15, .50), FRotator(0, 0, 90));
		}
		Section(Cube, Trim, FVector(-160, Side * 215, -190), FVector(.10, .10, .72));
		for (int32 Window = 0; Window < 13; ++Window)
		{
			const float X = -587.f + Window * 101.f;
			const float Y = Side * (FMath::Sqrt(1.f - FMath::Square(X / 950.f) - FMath::Square(.3f)) * 100.f + 1.f);
			Section(Sphere, Trim, FVector(X, Y, 38), FVector(.33f, .075f, .42f));
		}
	}
	Section(Cube, Porcelain, FVector(-805, 0, 165), FVector(1.9, .13, 2.45), FRotator(-12, 0, 0));
	Section(Cube, Porcelain, FVector(560, 0, -183), FVector(.09, .09, .64));
	if (Cylinder)
	{
		Section(Cylinder, Trim, FVector(560, 0, -267), FVector(.44, .14, .44), FRotator(0, 0, 90));
	}
	AddSign(*Aircraft, TEXT("ENTERPRISE  AIR"), FVector(270, -142, -7), 25.f, FacesRoad, FColor(65, 116, 142));
	UPointLightComponent* AircraftFill = NewObject<UPointLightComponent>(Aircraft);
	AircraftFill->SetupAttachment(Aircraft->GetRootComponent());
	AircraftFill->SetRelativeLocation(FVector(-140.f, -520.f, 980.f));
	AircraftFill->SetIntensity(18000.f);
	AircraftFill->SetAttenuationRadius(5200.f);
	AircraftFill->SetLightColor(FLinearColor(1.f, .94f, .83f));
	AircraftFill->SetCastShadows(false);
	AircraftFill->RegisterComponent();
	SetAircraftApproach(1.f);
}

void ACountyRegionalAirport::SetAircraftApproach(float Progress)
{
	if (!IsValid(Aircraft))
	{
		return;
	}
	const float T = FMath::Clamp(Progress, 0.f, 1.f);
	const float Flight = FMath::Clamp(T / .68f, 0.f, 1.f);
	const float Taxi = FMath::SmoothStep(.64f, 1.f, T);
	FVector Position = FMath::Lerp(FVector(-12200, 4730, 280), FVector(-2400, 4730, 280), Flight);
	Position.Z += 1390.f * FMath::Square(1.f - Flight);
	Position = FMath::Lerp(Position, GateParking, Taxi);
	const FRotator Attitude(5.f * (1.f - Flight), -25.f * FMath::Sin(Taxi * PI), 0.f);
	Aircraft->SetActorLocationAndRotation(ToWorld(Position), Attitude);
}

FVector ACountyRegionalAirport::GetAircraftPosition() const
{
	return IsValid(Aircraft) ? Aircraft->GetActorLocation() : ToWorld(GateParking);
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
