// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CountyRegionalAirport.generated.h"

class UMaterialInterface;
class USceneCaptureComponent2D;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

UCLASS()
class ACountyRegionalAirport final : public AActor
{
	GENERATED_BODY()

public:
	ACountyRegionalAirport();
	static ACountyRegionalAirport* FindOrCreate(UWorld& World);
	FVector ToWorld(const FVector& Local) const { return GetActorTransform().TransformPosition(Local); }
	FVector GetGateArrival() const { return ToWorld(FVector(690, 2940, 175)); }
	FVector GetMirror() const { return ToWorld(FVector(545, 2174, 162)); }
	FVector GetRunwayCenter() const { return ToWorld(FVector(-3500.f, 4730.f, 4.f)); }
	static float GetRunwaySurfaceLocalZ() { return 4.f; }
	bool IsAtMirror(const FVector& Position) const;
	void UpdateMirror(APawn* Visitor);
	void SetAircraftApproach(float Progress);
	FVector GetAircraftPosition() const;
	static UStaticMeshComponent* AddMesh(AActor& Owner, UStaticMesh* Mesh, UMaterialInterface* Material, const FVector& Local,
		const FVector& Scale, const FRotator& Rotation = FRotator::ZeroRotator, bool bCollision = false);
	static void AddSign(AActor& Owner, const FString& Text, const FVector& Local, float Size,
		const FRotator& Rotation, const FColor& Color = FColor::White);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> Cube;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Sphere;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Basin;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Pavement;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Wall;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Trim;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Floor;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Porcelain;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Brass;
	UPROPERTY()
	TObjectPtr<AActor> Aircraft;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MirrorSurface;
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> MirrorCapture;
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> MirrorTarget;
	double NextMirrorFrame = 0.0;

	void BuildTerminal();
	void BuildAirfield();
	void BuildAircraft();
	void Box(const FVector& Center, const FVector& Size, UMaterialInterface* Material, bool bCollision = true);
	void BoxRot(const FVector& Center, const FVector& Size, const FRotator& Rotation, UMaterialInterface* Material, bool bCollision = false);
};
