#if WITH_DEV_AUTOMATION_TESTS

#include "CountySimUI/GraphicsSettingsWidget.h"
#include "CountySimUI/LocalPresentationPreferences.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyDisplaySettingsPreviewTest,
	"EnterpriseCounty.UI.Settings.DisplayPreviewStaging",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyDisplaySettingsPreviewTest::RunTest(const FString& Parameters)
{
	UGameUserSettings* Settings = NewObject<UGameUserSettings>();
	const FIntPoint PreviousResolution(1280, 720);
	const FIntPoint NewResolution(1920, 1080);
	TestTrue(TEXT("Valid windowed configuration is staged"),
		UGraphicsSettingsWidget::StageDisplayOptions(Settings, PreviousResolution, EWindowMode::Windowed));
	Settings->ConfirmVideoMode();
	TestFalse(TEXT("Invalid dimensions do not modify settings"),
		UGraphicsSettingsWidget::StageDisplayOptions(Settings, FIntPoint::ZeroValue, EWindowMode::Fullscreen));
	TestEqual(TEXT("Invalid change leaves the previous resolution"), Settings->GetScreenResolution(), PreviousResolution);
	TestTrue(TEXT("Valid fullscreen configuration is staged"),
		UGraphicsSettingsWidget::StageDisplayOptions(Settings, NewResolution, EWindowMode::Fullscreen));
	TestEqual(TEXT("Staged resolution is distinct from the last confirmed resolution"),
		Settings->GetLastConfirmedScreenResolution(), PreviousResolution);
	Settings->RevertVideoMode();
	TestEqual(TEXT("Revert restores the last confirmed resolution"), Settings->GetScreenResolution(), PreviousResolution);
	TestTrue(TEXT("Revert restores windowed mode"), Settings->GetFullscreenMode() == EWindowMode::Windowed);
	TestTrue(TEXT("Valid borderless configuration is staged"),
		UGraphicsSettingsWidget::StageDisplayOptions(Settings, NewResolution, EWindowMode::WindowedFullscreen));
	Settings->ConfirmVideoMode();
	TestEqual(TEXT("Confirmation records the new resolution"), Settings->GetLastConfirmedScreenResolution(), NewResolution);
	TestTrue(TEXT("Confirmation records borderless mode"), Settings->GetLastConfirmedFullscreenMode() == EWindowMode::WindowedFullscreen);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCountyLocalPreferenceBoundsTest,
	"EnterpriseCounty.UI.Settings.LocalPreferenceBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountyLocalPreferenceBoundsTest::RunTest(const FString& Parameters)
{
	FCountyLocalPreferences Preferences;
	Preferences.FieldOfViewDegrees = 200.0f;
	Preferences.MouseSensitivity = -1.0f;
	Preferences.MasterVolume = -0.1f;
	Preferences.bInvertMouseY = true;
	Preferences.ClampToSupportedRange();
	TestEqual(TEXT("Field of view stays within the supported range"), Preferences.FieldOfViewDegrees, 110.0f);
	TestEqual(TEXT("A configured sensitivity cannot disable all mouse look"), Preferences.MouseSensitivity, 0.1f);
	TestEqual(TEXT("Master audio can be muted but cannot become negative"), Preferences.MasterVolume, 0.0f);
	TestTrue(TEXT("Inverted Y setting is preserved"), Preferences.bInvertMouseY);
	return true;
}

#endif
