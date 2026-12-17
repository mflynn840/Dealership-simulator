// Copyright Epic Games, Inc. All Rights Reserved.

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Combat/CountyEquipmentComponent.h"

#include "Combat/CountyFirearm.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "TP_ThirdPersonCharacter.h"

namespace
{
	struct FCountySprintTestWorld
	{
		FCountySprintTestWorld()
		{
			FWorldInitializationValues Values;
			Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
				.CreateNavigation(false).CreateAISystem(false).CreateFXSystem(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("CountySprintEquipmentTestWorld"),
				GetTransientPackage(), true, ERHIFeatureLevel::SM5, &Values);
			if (World)
			{
				GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
				World->InitializeActorsForPlay(FURL());
				World->GetWorldSettings()->NotifyBeginPlay();
			}
		}

		~FCountySprintTestWorld()
		{
			if (World)
			{
				World->EndPlay(EEndPlayReason::Quit);
				World->DestroyWorld(false);
				GEngine->DestroyWorldContext(World);
			}
		}

		UWorld* World = nullptr;
	};

	class FWaitForSprintHolster final : public IAutomationLatentCommand
	{
	public:
		explicit FWaitForSprintHolster(TFunction<bool()> InUpdate) : UpdateTest(MoveTemp(InUpdate)) {}
		bool Update() override { return UpdateTest(); }

	private:
		TFunction<bool()> UpdateTest;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCountySprintEquipmentTest,
	"EnterpriseCounty.Combat.Equipment.SprintHolsterAndInterruptions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCountySprintEquipmentTest::RunTest(const FString& Parameters)
{
	const TSharedRef<FCountySprintTestWorld> Fixture = MakeShared<FCountySprintTestWorld>();
	UWorld* World = Fixture->World;
	if (!TestNotNull(TEXT("Isolated sprint test world"), World))
	{
		return false;
	}
	UClass* CharacterClass = LoadClass<ATP_ThirdPersonCharacter>(nullptr,
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
	if (!TestNotNull(TEXT("County on-foot pawn class"), CharacterClass))
	{
		return false;
	}
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	ATP_ThirdPersonCharacter* Character = World->SpawnActor<ATP_ThirdPersonCharacter>(
		CharacterClass, FVector(0.0, 0.0, 500.0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Controller"), Controller) || !TestNotNull(TEXT("On-foot pawn"), Character))
	{
		return false;
	}
	// The isolated world has no viewport LocalPlayer. Model a local controller so
	// the normal input gate accepts these requests.
	Controller->SetAsLocalPlayerController();
	Controller->Possess(Character);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (!TestTrue(TEXT("The local controller has an eligible sprint pawn"),
		Controller->IsLocalController() && !Controller->IsMoveInputIgnored() && Character->CanStartSprint()))
	{
		return false;
	}
	const float WalkSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
	UCountyEquipmentComponent* Equipment = NewObject<UCountyEquipmentComponent>(Controller);
	Controller->AddInstanceComponent(Equipment);
	Equipment->RegisterComponent();
	if (!TestTrue(TEXT("Catalog pistol equips"), Equipment->EquipWeaponFromCatalog(TEXT("pistol_service_9mm"))))
	{
		return false;
	}
	ACountyFirearm* Weapon = Equipment->GetCurrentWeapon();
	if (!TestNotNull(TEXT("Equipped pistol"), Weapon))
	{
		return false;
	}
	const int32 Magazine = Weapon->GetMagazineAmmo();
	const int32 Reserve = Equipment->GetCurrentWeaponReserveAmmo();
	Equipment->SetAiming(true);
	Equipment->SetSprintingRequested(true);
	TestTrue(TEXT("Shift immediately cancels aiming and enters holster"),
		!Equipment->IsAiming() && Equipment->GetSprintState() == ECountySprintState::Holstering);
	Equipment->StartFire();
	Equipment->ReloadCurrentWeapon();
	Equipment->SelectWeaponSlot(0);
	TestEqual(TEXT("A shot is rejected during holster"), Weapon->GetMagazineAmmo(), Magazine);
	Equipment->SetSprintingRequested(false);
	TestTrue(TEXT("Release leaves the committed holster to finish"),
		Equipment->GetSprintState() == ECountySprintState::Holstering);

	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSprintHolster([this, Fixture, Equipment, Character, Weapon, WalkSpeed, Magazine, Reserve, Attempts = 0]() mutable
	{
		Fixture->World->GetTimerManager().Tick(0.5f);
		if (Equipment->GetSprintState() == ECountySprintState::Holstering && ++Attempts < 8)
		{
			return false;
		}
		TestTrue(TEXT("Released Shift leaves one stored weapon and normal movement"),
			Equipment->GetSprintState() == ECountySprintState::Inactive && !Character->IsSprinting()
			&& Equipment->GetCurrentWeapon() == nullptr && Equipment->GetOwnedWeapons().Num() == 1 && Weapon->IsHidden());
		TestEqual(TEXT("Holster preserves magazine"), Weapon->GetMagazineAmmo(), Magazine);
		TestEqual(TEXT("Holster preserves reserves"), Equipment->GetReserveAmmo(Weapon->GetDefinition()->AmmunitionType), Reserve);
		Equipment->SetSprintingRequested(true);
		Equipment->SetSprintingRequested(true);
		TestTrue(TEXT("Repeated Shift requests start just one unarmed sprint"),
			Character->IsSprinting() && Character->GetCharacterMovement()->MaxWalkSpeed > WalkSpeed);
		Equipment->SelectWeaponSlot(0);
		TestNull(TEXT("The slot cannot be equipped during sprint"), Equipment->GetCurrentWeapon());
		Equipment->SetSprintingRequested(false);
		Equipment->SetSprintingRequested(false);
		TestEqual(TEXT("Sprint exit restores the prior speed"), Character->GetCharacterMovement()->MaxWalkSpeed, WalkSpeed);
		TestNull(TEXT("The weapon stays stored after sprint"), Equipment->GetCurrentWeapon());
		Equipment->SelectWeaponSlot(0);
		TestTrue(TEXT("Explicit selection equips the existing weapon"), Equipment->GetCurrentWeapon() == Weapon && Weapon->IsEquipped());
		return true;
	}));
	return true;
}

#endif
