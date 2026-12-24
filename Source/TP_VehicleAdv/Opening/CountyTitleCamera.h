// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Camera/CameraActor.h"
#include "CountyTitleCamera.generated.h"

/** The local title screen uses the live county and a continuous camera move over Civic Plaza. */
UCLASS()
class ACountyTitleCamera final : public ACameraActor
{
	GENERATED_BODY()

public:
	ACountyTitleCamera();
	static FTransform GetScenicTransform(double Seconds);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	double ElapsedSeconds = 0.0;
};
