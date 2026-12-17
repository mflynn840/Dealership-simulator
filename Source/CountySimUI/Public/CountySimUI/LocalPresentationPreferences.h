#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LocalPresentationPreferences.generated.h"

struct FActorsInitializedParams;

struct FCountyLocalPreferences
{
	float FieldOfViewDegrees = 90.0f;
	float MouseSensitivity = 1.0f;
	float MasterVolume = 1.0f;
	bool bInvertMouseY = false;

	void ClampToSupportedRange();
};

/** Local preferences shared by the title UI, on-foot camera, input, and audio device. */
UCLASS()
class COUNTYSIMUI_API ULocalPresentationPreferences : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static ULocalPresentationPreferences* Get(const UWorld* World);
	const FCountyLocalPreferences& GetPreferences() const { return Preferences; }
	void ApplyAndSave(FCountyLocalPreferences NewPreferences);

	FSimpleMulticastDelegate OnPreferencesChanged;

private:
	FCountyLocalPreferences Preferences;
	void HandleWorldInitialized(const FActorsInitializedParams& Params);
	void ApplyMasterVolume(const UWorld* World) const;
};
