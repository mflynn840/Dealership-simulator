// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

// World-scoped authoritative bank and construction service. The subsystem
// owns the single CountySimCore Bank/ConstructionRegistry pair for this
// world; all mutations happen on the server through the command path here.
// Clients read projections only. No Blueprint may bypass this authority.

#pragma once

#include <memory>

#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
#include "CountyGameplayContracts/CountyEconomyInterfaces.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyBankSubsystem.generated.h"

class UWorld;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyWalletUpdated, const FString&, WalletId, int64, NewBalanceMinorUnits);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyParcelUpdated, const FString&, ParcelId, const FString&, OwnerId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyModulePlaced, const FString&, ModuleId);

/**
 * Authoritative bank + parcel/construction state for the world. Lives on the
 * server; the client-side instance carries projections replicated through
 * the owning controller RPCs rather than its own authority.
 */
UCLASS(BlueprintType)
class TP_VEHICLEADV_API UCountyBankSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// ---- USubsystem -------------------------------------------------------
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- Delegates for UI -------------------------------------------------
	UPROPERTY(BlueprintAssignable, Category="Economy")
	FCountyWalletUpdated OnWalletUpdated;

	UPROPERTY(BlueprintAssignable, Category="Economy")
	FCountyParcelUpdated OnParcelUpdated;

	UPROPERTY(BlueprintAssignable, Category="Construction")
	FCountyModulePlaced OnModulePlaced;

	// ---- Commands (server-authoritative) ----------------------------------

	/** Creates the player's personal wallet once per identity. Idempotent. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Wallet Id"))
	FString EnsurePlayerWallet(const FString& PlayerId);

	/** Seeds a wallet from the world origin; dev/first-play setup only. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Error Code"))
	int32 SeedOpeningBalance(const FString& WalletId, int64 AmountMinorUnits);

	/** Transfers between two open wallets. Server-authoritative. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Result"))
	FCountyTransferResultView Transfer(
		const FString& DebitWalletId,
		const FString& CreditWalletId,
		int64 AmountMinorUnits,
		const FString& Reason);

	// ---- Parcels ----------------------------------------------------------

	/** Registers a claimable parcel at the given corners in centimetres. */
	UFUNCTION(BlueprintCallable, Category="Construction")
	bool RegisterParcel(const FString& ParcelId, const FIntPoint& MinCornerCm, const FIntPoint& MaxCornerCm);

	UFUNCTION(BlueprintCallable, Category="Construction", meta=(ReturnDisplayName="Error Code"))
	int32 ClaimParcel(const FString& ParcelId, const FString& PlayerId);

	UFUNCTION(BlueprintPure, Category="Construction")
	bool GetParcelView(const FString& ParcelId, FCountyParcelView& OutView) const;

	UFUNCTION(BlueprintPure, Category="Economy")
	bool GetWalletView(const FString& WalletId, FCountyWalletView& OutView) const;

	// ---- Starter-kit construction -----------------------------------------

	/** Places a module; kind 0..4 = foundation, floor, wall, door frame, roof. */
	UFUNCTION(BlueprintCallable, Category="Construction", meta=(ReturnDisplayName="Result"))
	FCountyPlacementResultView PlaceModule(
		const FString& ParcelId,
		int32 Kind,
		const FIntPoint& OriginCm,
		int32 RotationDegrees,
		const FString& PlayerId);

	UFUNCTION(BlueprintPure, Category="Construction")
	void GetModulesOnParcel(const FString& ParcelId, TArray<FCountyPlacedModuleView>& OutModules) const;

	// ---- Native access for C++ callers ------------------------------------

	[[nodiscard]] county::sim::Bank& GetBank() noexcept { return Bank; }
	[[nodiscard]] const county::sim::Bank& GetBank() const noexcept { return Bank; }
	[[nodiscard]] county::sim::ConstructionRegistry& GetConstruction() noexcept { return *Construction; }

private:
	[[nodiscard]] static county::sim::EntityId ParseId(const FString& Text);
	[[nodiscard]] static FString IdToString(const county::sim::EntityId& Id);

	county::sim::Bank Bank;
	std::unique_ptr<county::sim::ConstructionRegistry> Construction;
	county::sim::SimTime CurrentSimTime;
	std::uint64_t NextCommandSequence = 1;
};
