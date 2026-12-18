// Copyright Epic Games, Inc. All Rights Reserved.

#include "Phone/CountyPhoneScreenComponent.h"

#include "Camera/CameraComponent.h"
#include "TP_ThirdPersonCharacter.h"

UCountyPhoneScreenComponent::UCountyPhoneScreenComponent()
{
	bReceiveHardwareInput = true;
	SetWidgetSpace(EWidgetSpace::World);
	SetDrawSize(FVector2D(380.f, 760.f));
	SetRedrawTime(0.033f);
	SetBlendMode(EWidgetBlendMode::Opaque);
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetCastShadow(false);
}

FTransform UCountyPhoneScreenComponent::GetDisplayTransform(const ATP_ThirdPersonCharacter& PlayerCharacter)
{
	const UCameraComponent* Camera = PlayerCharacter.GetFirstPersonCamera();
	const FTransform View = Camera->GetComponentTransform();
	const FVector Forward = View.GetUnitAxis(EAxis::X);
	const FVector Up = View.GetUnitAxis(EAxis::Z);
	const FVector ScreenOrigin = View.TransformPositionNoScale(FVector(32.f, 6.f, -4.0f));
	return FTransform(FRotationMatrix::MakeFromXZ(-Forward, Up).ToQuat(), ScreenOrigin, FVector(14.3f / 760.f));
}
