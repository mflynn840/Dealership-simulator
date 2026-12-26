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
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Dedicated northeast airfield site, well clear of all county roads:
	// North Midtown road runs at Y=14000 (edge 14700), Enterprise Blvd at X=-10000 (edge -9300),
	// East Industrial ends at Y=2000, Fuel Rack depot sits north at (18000, 29000).
	// Terminal + apron + runway span world X=[-6000..20000], Y=[16900..21950].
	const FVector DedicatedAirportOrigin(10500.f, 16500.f, 585.f);
	const FVector GateParking(-480.f, 3520.f, 0.f);
	constexpr float RunwayCenterY = 4730.f;
	constexpr float RunwayStartX = -16500.f;
	constexpr float RunwayEndX = 9500.f;
	constexpr float RunwayCenterX = (RunwayStartX + RunwayEndX) * 0.5f; // -3500
	constexpr float RunwayLength = RunwayEndX - RunwayStartX;           // 26000
	constexpr float RunwayWidth = 1450.f;
	constexpr float RunwaySurfaceZ = 4.f;
	const FRotator FacesRoad(0, -90, 0);
	const FRotator FacesApron(0, 90, 0);

	UMaterialInterface* MakeAirportTint(UObject* Outer, UMaterialInterface* BaseMat, const FLinearColor& Color)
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

	void AddRunwayLightPost(ACountyRegionalAirport& Owner, UStaticMesh* CubeMesh, UStaticMesh* SphereMesh,
		UMaterialInterface* PostMat, UMaterialInterface* BulbMat, const FVector& BaseLocal, const bool bTall = false)
	{
		const float Height = bTall ? 62.f : 34.f;
		ACountyRegionalAirport::AddMesh(Owner, CubeMesh, PostMat,
			BaseLocal + FVector(0.f, 0.f, Height * 0.5f), FVector(0.08f, 0.08f, Height / 100.f), FRotator::ZeroRotator, false);
		ACountyRegionalAirport::AddMesh(Owner, SphereMesh, BulbMat,
			BaseLocal + FVector(0.f, 0.f, Height + 8.f), FVector(bTall ? 0.24f : 0.18f), FRotator::ZeroRotator, false);
	}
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
	FVector Site = DedicatedAirportOrigin;
	const float FallbackZ = UCountyRadioBroadcastSubsystem::GetDriveInStartTransform().GetLocation().Z - 23.f;
	Site.Z = FallbackZ;
	FHitResult GroundHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CountyAirportGround), false);
	if (World.LineTraceSingleByChannel(GroundHit, Site + FVector(0.f, 0.f, 4500.f), Site - FVector(0.f, 0.f, 4500.f), ECC_Visibility, Params))
	{
		// Use landscape ground Z only when close to county grade so elevated props never skew the airfield.
		if (FMath::Abs(GroundHit.Location.Z - FallbackZ) < 600.f)
		{
			Site.Z = GroundHit.Location.Z + 2.f;
		}
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World.SpawnActor<ACountyRegionalAirport>(Site, FRotator::ZeroRotator, Spawn);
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

void ACountyRegionalAirport::BoxRot(const FVector& Center, const FVector& Size, const FRotator& Rotation, UMaterialInterface* Material, bool bCollision)
{
	AddMesh(*this, Cube, Material, Center, Size / 100.0, Rotation, bCollision);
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
	UMaterialInterface* GrassMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/County/Materials/M_CountyGrassGround.M_CountyGrassGround"));
	UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInterface* GlowMat = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/LevelPrototyping/Interactable/JumpPad/Assets/Materials/M_SimpleGlow.M_SimpleGlow"));

	// Dedicated airfield grass clearing beneath runway/apron so nothing pokes through.
	if (GrassMat && PlaneMesh)
	{
		const bool bCinematicMap = GetWorld() && GetWorld()->GetMapName().EndsWith(TEXT("Lvl_OpeningCinematic"));
		const FVector TurfScale = bCinematicMap ? FVector(800.f, 800.f, 1.f) : FVector(285.f, 70.f, 1.f);
		AddMesh(*this, PlaneMesh, GrassMat, FVector(RunwayCenterX, 3900.f, -20.f), TurfScale, FRotator::ZeroRotator, false);
	}

	UMaterialInterface* StripeWhite = MakeAirportTint(this, BasicMat, FLinearColor(0.95f, 0.95f, 0.93f, 1.f));
	UMaterialInterface* StripeYellow = MakeAirportTint(this, BasicMat, FLinearColor(0.95f, 0.72f, 0.08f, 1.f));
	UMaterialInterface* DarkAsphalt = MakeAirportTint(this, BasicMat, FLinearColor(0.055f, 0.058f, 0.064f, 1.f));
	UMaterialInterface* ShoulderAsphalt = MakeAirportTint(this, BasicMat, FLinearColor(0.09f, 0.095f, 0.10f, 1.f));
	UMaterialInterface* WarmLightMat = MakeAirportTint(this, GlowMat ? GlowMat : BasicMat, FLinearColor(1.f, 0.90f, 0.65f, 1.f));
	UMaterialInterface* GreenLightMat = MakeAirportTint(this, GlowMat ? GlowMat : BasicMat, FLinearColor(0.10f, 0.96f, 0.30f, 1.f));
	UMaterialInterface* RedLightMat = MakeAirportTint(this, GlowMat ? GlowMat : BasicMat, FLinearColor(1.f, 0.12f, 0.08f, 1.f));
	UMaterialInterface* BlueLightMat = MakeAirportTint(this, GlowMat ? GlowMat : BasicMat, FLinearColor(0.12f, 0.45f, 1.f, 1.f));

	// Concrete terminal apron + main dark asphalt runway + subtle paved shoulders.
	Box(FVector(-300.f, 3360.f, -10.f), FVector(5800.f, 1900.f, 24.f), Floor, true);
	Box(FVector(RunwayCenterX, RunwayCenterY, -8.f), FVector(RunwayLength, RunwayWidth, 24.f),
		DarkAsphalt ? DarkAsphalt : Pavement.Get(), true);
	for (const float ShoulderY : {RunwayCenterY - RunwayWidth * 0.5f - 110.f, RunwayCenterY + RunwayWidth * 0.5f + 110.f})
	{
		Box(FVector(RunwayCenterX, ShoulderY, -11.f), FVector(RunwayLength + 400.f, 220.f, 20.f),
			ShoulderAsphalt ? ShoulderAsphalt : Pavement.Get(), false);
	}

	// Connecting taxiways (Taxiway A at west-mid, Taxiway B main gate turnoff).
	Box(FVector(-3200.f, 4120.f, -8.f), FVector(860.f, 1180.f, 24.f), DarkAsphalt ? DarkAsphalt : Pavement.Get(), true);
	Box(FVector(-1000.f, 4120.f, -8.f), FVector(1040.f, 1260.f, 24.f), DarkAsphalt ? DarkAsphalt : Pavement.Get(), true);

	// Solid yellow runway edge stripes along both edges.
	for (const float EdgeY : {RunwayCenterY - RunwayWidth * 0.5f + 65.f, RunwayCenterY + RunwayWidth * 0.5f - 65.f})
	{
		Box(FVector(RunwayCenterX, EdgeY, RunwaySurfaceZ + 1.2f), FVector(RunwayLength - 280.f, 22.f, 1.8f),
			StripeYellow ? StripeYellow : Brass.Get(), false);
	}

	// Piano-key threshold markings at BOTH ends (8 crisp white bars each end).
	for (const float ThreshX : {RunwayStartX + 460.f, RunwayEndX - 460.f})
	{
		for (int32 Bar = 0; Bar < 8; ++Bar)
		{
			const float OffsetFromCenter = (Bar < 4)
				? (-520.f + Bar * 115.f)
				: (175.f + (Bar - 4) * 115.f);
			Box(FVector(ThreshX, RunwayCenterY + OffsetFromCenter, RunwaySurfaceZ + 1.3f),
				FVector(620.f, 68.f, 1.8f), StripeWhite ? StripeWhite : Porcelain.Get(), false);
		}
		// Solid threshold end bar across width.
		const float EndBarX = (ThreshX < RunwayCenterX) ? (RunwayStartX + 105.f) : (RunwayEndX - 105.f);
		Box(FVector(EndBarX, RunwayCenterY, RunwaySurfaceZ + 1.3f),
			FVector(52.f, RunwayWidth - 130.f, 1.8f), StripeWhite ? StripeWhite : Porcelain.Get(), false);
	}

	// Paired aiming-point touchdown zone blocks past each threshold.
	for (const float AimX : {RunwayStartX + 2450.f, RunwayEndX - 2450.f})
	{
		for (const float SideY : {-285.f, 285.f})
		{
			Box(FVector(AimX, RunwayCenterY + SideY, RunwaySurfaceZ + 1.3f),
				FVector(820.f, 185.f, 1.8f), StripeWhite ? StripeWhite : Porcelain.Get(), false);
		}
	}

	// Dashed white runway centerline (cleanly stopping short of piano-key bars).
	for (float X = RunwayStartX + 1180.f; X <= RunwayEndX - 1180.f; X += 1020.f)
	{
		Box(FVector(X, RunwayCenterY, RunwaySurfaceZ + 1.2f), FVector(560.f, 28.f, 1.8f),
			StripeWhite ? StripeWhite : Porcelain.Get(), false);
	}

	// Yellow taxiway centerlines + apron lead-in curve guide to GateParking.
	for (const float TwX : {-3200.f, -1000.f})
	{
		Box(FVector(TwX, 4120.f, RunwaySurfaceZ + 1.4f), FVector(20.f, 1080.f, 1.8f),
			StripeYellow ? StripeYellow : Brass.Get(), false);
	}
	Box(FVector(-1200.f, 3520.f, RunwaySurfaceZ + 1.2f), FVector(1950.f, 20.f, 1.8f),
		StripeYellow ? StripeYellow : Brass.Get(), false);
	BoxRot(FVector(-1000.f, 3780.f, RunwaySurfaceZ + 1.2f), FVector(380.f, 20.f, 1.8f),
		FRotator(0.f, 45.f, 0.f), StripeYellow ? StripeYellow : Brass.Get(), false);

	// Runway edge lights along both sides + green approach threshold + red end lights.
	for (float X = RunwayStartX + 250.f; X <= RunwayEndX - 250.f; X += 1600.f)
	{
		AddRunwayLightPost(*this, Cube, Sphere, Trim, WarmLightMat, FVector(X, RunwayCenterY - RunwayWidth * 0.5f - 45.f, RunwaySurfaceZ));
		AddRunwayLightPost(*this, Cube, Sphere, Trim, WarmLightMat, FVector(X, RunwayCenterY + RunwayWidth * 0.5f + 45.f, RunwaySurfaceZ));
	}
	for (int32 I = -3; I <= 3; ++I)
	{
		const float LY = RunwayCenterY + I * 195.f;
		AddRunwayLightPost(*this, Cube, Sphere, Trim, GreenLightMat, FVector(RunwayStartX - 35.f, LY, RunwaySurfaceZ), true);
		AddRunwayLightPost(*this, Cube, Sphere, Trim, RedLightMat, FVector(RunwayEndX + 35.f, LY, RunwaySurfaceZ), true);
	}
	// Blue taxiway edge lights along both connectors.
	for (const float TwSide : {-540.f, 540.f})
	{
		for (const float TwY : {3760.f, 3960.f})
		{
			AddRunwayLightPost(*this, Cube, Sphere, Trim, BlueLightMat, FVector(-1000.f + TwSide, TwY, RunwaySurfaceZ));
		}
	}

	// Apron & threshold practical glow lights so night/dusk landings read crisply.
	for (const FVector& LightPos : {FVector(RunwayStartX + 600.f, RunwayCenterY, 260.f), FVector(-1200.f, 3700.f, 420.f), FVector(450.f, 3150.f, 420.f)})
	{
		UPointLightComponent* FieldLight = NewObject<UPointLightComponent>(this);
		FieldLight->SetupAttachment(GetRootComponent());
		FieldLight->SetRelativeLocation(LightPos);
		FieldLight->SetIntensity(LightPos.X < -8000.f ? 6000.f : 9000.f);
		FieldLight->SetAttenuationRadius(2600.f);
		FieldLight->SetLightColor(LightPos.X < -8000.f ? FLinearColor(0.65f, 1.f, 0.72f) : FLinearColor(1.f, 0.92f, 0.78f));
		FieldLight->SetCastShadows(false);
		FieldLight->RegisterComponent();
	}

	// Small runway designation sign on the south apron edge.
	Box(FVector(-3200.f, 3890.f, 58.f), FVector(280.f, 18.f, 92.f), Trim, false);
	AddSign(*this, TEXT("RWY  09 / 27"), FVector(-3200.f, 3876.f, 60.f), 26.f, FacesRoad, FColor(255, 224, 110));

	// Boarding stairs beside GateParking right cabin door.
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
	FVector Position(0.f, RunwayCenterY, RunwaySurfaceZ);
	float PitchDeg = 0.f;
	float YawDeg = 0.f;

	if (T < 0.46f)
	{
		// Steady 3-degree final glideslope straight down runway centerline (Y=4730).
		const float U = T / 0.46f;
		Position.X = FMath::Lerp(-17800.f, -9800.f, U);
		Position.Y = RunwayCenterY;
		Position.Z = RunwaySurfaceZ + FMath::Lerp(1480.f, 130.f, FMath::Pow(U, 0.88f));
		PitchDeg = -2.6f;
		YawDeg = 0.f;
	}
	else if (T < 0.56f)
	{
		// Smooth landing flare & touchdown squarely on runway centerline past threshold!
		const float U = (T - 0.46f) / 0.10f;
		const float FlareCurve = FMath::SmoothStep(0.f, 1.f, U);
		Position.X = FMath::Lerp(-9800.f, -7400.f, U);
		Position.Y = RunwayCenterY;
		Position.Z = RunwaySurfaceZ + 130.f * FMath::Square(1.f - U);
		PitchDeg = FMath::Lerp(-2.6f, 3.6f, FlareCurve);
		YawDeg = 0.f;
	}
	else if (T < 0.76f)
	{
		// Centerline rollout & nose-gear derotation with realistic braking deceleration.
		const float U = (T - 0.56f) / 0.20f;
		const float Decel = 1.f - FMath::Square(1.f - U);
		Position.X = FMath::Lerp(-7400.f, -1250.f, Decel);
		Position.Y = RunwayCenterY;
		Position.Z = RunwaySurfaceZ;
		PitchDeg = FMath::Lerp(3.6f, 0.f, FMath::Clamp(U / 0.35f, 0.f, 1.f));
		YawDeg = 0.f;
	}
	else
	{
		// Smooth S-curve taxiway turn from runway centerline onto main apron gate parking facing East (+X).
		const float U = FMath::SmoothStep(0.f, 1.f, (T - 0.76f) / 0.24f);
		const FVector P0(-1250.f, RunwayCenterY, RunwaySurfaceZ);
		const FVector P1(-780.f, RunwayCenterY, RunwaySurfaceZ);
		const FVector P2(-980.f, GateParking.Y, RunwaySurfaceZ);
		const FVector P3(GateParking.X, GateParking.Y, RunwaySurfaceZ);
		const float OneM = 1.f - U;
		Position = (OneM * OneM * OneM) * P0
			+ (3.f * OneM * OneM * U) * P1
			+ (3.f * OneM * U * U) * P2
			+ (U * U * U) * P3;
		const FVector Tangent = 3.f * OneM * OneM * (P1 - P0)
			+ 6.f * OneM * U * (P2 - P1)
			+ 3.f * U * U * (P3 - P2);
		YawDeg = Tangent.SizeSquared2D() > 1.f ? Tangent.GetSafeNormal2D().Rotation().Yaw : 0.f;
		// Ease yaw squarely into parking heading (0 deg East) as plane pulls beside stairs.
		YawDeg = FMath::Lerp(YawDeg, 0.f, FMath::SmoothStep(0.75f, 1.f, U));
		PitchDeg = 0.f;
	}
	Aircraft->SetActorLocationAndRotation(ToWorld(Position), FRotator(PitchDeg, YawDeg, 0.f));
}

FVector ACountyRegionalAirport::GetAircraftPosition() const
{
	return IsValid(Aircraft) ? Aircraft->GetActorLocation() : ToWorld(FVector(GateParking.X, GateParking.Y, RunwaySurfaceZ));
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
