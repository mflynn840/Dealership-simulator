#include "CountySimUI/LocalPresentationPreferences.h"

#include "AudioDevice.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	constexpr TCHAR PreferenceSection[] = TEXT("/Script/CountySimUI.LocalPresentationPreferences");
}

void FCountyLocalPreferences::ClampToSupportedRange()
{
	FieldOfViewDegrees = FMath::IsFinite(FieldOfViewDegrees) ? FMath::Clamp(FieldOfViewDegrees, 70.0f, 110.0f) : 90.0f;
	MouseSensitivity = FMath::IsFinite(MouseSensitivity) ? FMath::Clamp(MouseSensitivity, 0.1f, 3.0f) : 1.0f;
	MasterVolume = FMath::IsFinite(MasterVolume) ? FMath::Clamp(MasterVolume, 0.0f, 1.0f) : 1.0f;
}

void ULocalPresentationPreferences::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GConfig)
	{
		GConfig->GetFloat(PreferenceSection, TEXT("FieldOfViewDegrees"), Preferences.FieldOfViewDegrees, GGameUserSettingsIni);
		GConfig->GetFloat(PreferenceSection, TEXT("MouseSensitivity"), Preferences.MouseSensitivity, GGameUserSettingsIni);
		GConfig->GetFloat(PreferenceSection, TEXT("MasterVolume"), Preferences.MasterVolume, GGameUserSettingsIni);
		GConfig->GetBool(PreferenceSection, TEXT("bInvertMouseY"), Preferences.bInvertMouseY, GGameUserSettingsIni);
	}
	Preferences.ClampToSupportedRange();
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ULocalPresentationPreferences::HandleWorldInitialized);
	ApplyMasterVolume(GetWorld());
}

void ULocalPresentationPreferences::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	Super::Deinitialize();
}

ULocalPresentationPreferences* ULocalPresentationPreferences::Get(const UWorld* World)
{
	UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<ULocalPresentationPreferences>() : nullptr;
}

void ULocalPresentationPreferences::ApplyAndSave(FCountyLocalPreferences NewPreferences)
{
	NewPreferences.ClampToSupportedRange();
	Preferences = NewPreferences;
	if (GConfig)
	{
		GConfig->SetFloat(PreferenceSection, TEXT("FieldOfViewDegrees"), Preferences.FieldOfViewDegrees, GGameUserSettingsIni);
		GConfig->SetFloat(PreferenceSection, TEXT("MouseSensitivity"), Preferences.MouseSensitivity, GGameUserSettingsIni);
		GConfig->SetFloat(PreferenceSection, TEXT("MasterVolume"), Preferences.MasterVolume, GGameUserSettingsIni);
		GConfig->SetBool(PreferenceSection, TEXT("bInvertMouseY"), Preferences.bInvertMouseY, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	ApplyMasterVolume(GetWorld());
	OnPreferencesChanged.Broadcast();
}

void ULocalPresentationPreferences::HandleWorldInitialized(const FActorsInitializedParams& Params)
{
	if (Params.World && Params.World->GetGameInstance() == GetGameInstance())
	{
		ApplyMasterVolume(Params.World);
	}
}

void ULocalPresentationPreferences::ApplyMasterVolume(const UWorld* World) const
{
	if (World && World->IsGameWorld() && World->GetNetMode() != NM_DedicatedServer)
	{
		if (FAudioDeviceHandle Device = World->GetAudioDevice(); Device.IsValid())
		{
			Device->SetTransientPrimaryVolume(Preferences.MasterVolume);
		}
	}
}
