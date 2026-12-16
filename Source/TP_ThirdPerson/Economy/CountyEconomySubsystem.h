// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

// Neutral, server-owned economy/world service (A004). The subsystem owns the
// single CountySimCore Bank/ConstructionRegistry pair for this world and is
// the only mutation authority for wallets, parcels and starter-kit modules.
// It lives in TP_ThirdPerson, a neutral shared feature module, so neither
// TP_VehicleAdv nor any other feature module owns economy authority.
//
// Authority rules (CORE_ARCHITECTURE §4/§7, MULTIPLAYER_ARCHITECTURE NET-03):
// - Mutations run only where the world has server authority; client-side
//   instances serve cached projections only.
// - Caller identity is resolved from authenticated server context
//   (the calling AActor's Owner chain), never trusted from a caller-supplied
//   player id string.
// - Client callers submit intents through validated Server RPCs; the RPC
//   handler re-resolves identity and validates the command envelope before
//   the domain is touched. Committed results return to the calling client on
//   the reliable channel so UI never confirms currency before acknowledgment.

#pragma once

#include <memory>

#include "CountySimCore/Bank.h"
#include "CountySimCore/Construction.h"
#include "CountyGameplayContracts/CountyEconomyInterfaces.h"
#include "Subsystems/WorldSubsystem.h"
#include "CountyEconomySubsystem.generated.h"

class AActor;
class UWorld;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyWalletUpdated, const FString&, WalletId, int64, NewBalanceMinorUnits);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCountyParcelUpdated, const FString&, ParcelId, const FString&, OwnerId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyModulePlaced, const FString&, ModuleId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCountyCommandReceipt, const FCountyCommandReceiptView&, Receipt);

/**
 * Authoritative bank + parcel/construction state for the world. Lives on the
 * server; the client-side instance carries projections replicated through the
 * owning controller RPCs rather than its own authority.
 */
UCLASS(BlueprintType)
class TP_THIRDPERSON_API UCountyEconomySubsystem : public UWorldSubsystem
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

	/** Committed-command receipts for UI acknowledgement of server state. */
	UPROPERTY(BlueprintAssignable, Category="Economy")
	FCountyCommandReceipt OnCommandReceipt;

	// ---- Server command entry points --------------------------------------
	// Every mutating entry point resolves the caller identity from the
	// authenticated server context (the supplied actor) and rejects commands
	// that arrive without server authority. CommandId is a client-supplied
	// UUID used for idempotent receipt lookup (CORE_ARCHITECTURE §4); an
	// empty id is rejected rather than silently derived.

	/** Creates the caller's personal wallet once per identity. Idempotent. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Wallet Id"))
	FString EnsurePlayerWallet(const AActor* Caller, const FString& CommandId);

	/** Seeds a wallet from the world origin; dev/first-play setup only. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Error Code"))
	int32 SeedOpeningBalance(const AActor* Caller, const FString& WalletId, const FString& CommandId, int64 AmountMinorUnits);

	/** Transfers between two open wallets. Server-authoritative. */
	UFUNCTION(BlueprintCallable, Category="Economy", meta=(ReturnDisplayName="Result"))
	FCountyTransferResultView Transfer(
		const AActor* Caller,
		const FString& CommandId,
		const FString& DebitWalletId,
		const FString& CreditWalletId,
		int64 AmountMinorUnits,
		const FString& Reason);

	// ---- Parcels ----------------------------------------------------------

	/** Registers a claimable parcel at the given corners in centimetres. */
	UFUNCTION(BlueprintCallable, Category="Construction")
	bool RegisterParcel(const AActor* Caller, const FString& ParcelId, const FIntPoint& MinCornerCm, const FIntPoint& MaxCornerCm);

	UFUNCTION(BlueprintCallable, Category="Construction", meta=(ReturnDisplayName="Error Code"))
	int32 ClaimParcel(const AActor* Caller, const FString& CommandId, const FString& ParcelId);

	UFUNCTION(BlueprintPure, Category="Construction")
	bool GetParcelView(const FString& ParcelId, FCountyParcelView& OutView) const;

	UFUNCTION(BlueprintPure, Category="Economy")
	bool GetWalletView(const FString& WalletId, FCountyWalletView& OutView) const;

	// ---- Starter-kit construction -----------------------------------------

	/** Places a module; kind 0..4 = foundation, floor, wall, door frame, roof. */
	UFUNCTION(BlueprintCallable, Category="Construction", meta=(ReturnDisplayName="Result"))
	FCountyPlacementResultView PlaceModule(
		const AActor* Caller,
		const FString& CommandId,
		const FString& ParcelId,
		int32 Kind,
		const FIntPoint& OriginCm,
		int32 RotationDegrees);

	UFUNCTION(BlueprintPure, Category="Construction")
	void GetModulesOnParcel(const FString& ParcelId, TArray<FCountyPlacedModuleView>& OutModules) const;

	// ---- Read projections (A010) ------------------------------------------
	// Client-facing read models built from the authoritative domain state.
	// Wallet projections are owner-scoped: only the authorized client receives
	// a given wallet's projection (NET-03). Parcel projections are world-visible
	// so construction presentation can instantiate locally.

	/** Builds the owner-scoped wallet projection list for one viewer actor. */
	UFUNCTION(BlueprintPure, Category="Economy")
	void GetWalletProjectionsFor(const AActor* Viewer, TArray<FCountyWalletProjection>& OutProjections) const;

	/** Builds the world-visible parcel projection list. */
	UFUNCTION(BlueprintPure, Category="Construction")
	void GetParcelProjections(TArray<FCountyParcelProjection>& OutProjections) const;

	/** True when the viewer is authorized to see the wallet's projection. */
	UFUNCTION(BlueprintPure, Category="Economy")
	bool IsWalletVisibleTo(const FString& WalletId, const AActor* Viewer) const;

	// ---- Native access for C++ callers ------------------------------------

	[[nodiscard]] county::sim::Bank& GetBank() noexcept { return Bank; }
	[[nodiscard]] const county::sim::Bank& GetBank() const noexcept { return Bank; }
	[[nodiscard]] county::sim::ConstructionRegistry& GetConstruction() noexcept { return *Construction; }

	// ---- Client intent helpers --------------------------------------------
	// Blueprint/UI callers on a client submit intents through these; the
	// server re-resolves identity and validates before mutating. On the
	// server these call the authoritative entry points directly.

	/** Submits a wallet-creation intent from any machine. */
	UFUNCTION(BlueprintCallable, Category="Economy")
	void RequestEnsurePlayerWallet(const FString& CommandId, const AActor* Caller);

	/** Submits a transfer intent from any machine. */
	UFUNCTION(BlueprintCallable, Category="Economy")
	void RequestTransfer(
		const FString& CommandId,
		const FString& DebitWalletId,
		const FString& CreditWalletId,
		int64 AmountMinorUnits,
		const FString& Reason,
		const AActor* Caller);

	/** Submits a parcel-claim intent from any machine. */
	UFUNCTION(BlueprintCallable, Category="Construction")
	void RequestClaimParcel(const FString& CommandId, const FString& ParcelId, const AActor* Caller);

	/** Submits a module-placement intent from any machine. */
	UFUNCTION(BlueprintCallable, Category="Construction")
	void RequestPlaceModule(
		const FString& CommandId,
		const FString& ParcelId,
		int32 Kind,
		const FIntPoint& OriginCm,
		int32 RotationDegrees,
		const AActor* Caller);

protected:
	// ---- Validated client command RPCs ------------------------------------
	// Clients submit intents only; the server re-resolves identity from the
	// connected actor and validates the envelope before touching the domain.
	// Each RPC returns its committed result on the reliable server channel so
	// the calling client observes acknowledgements, not silent state changes
	// (NET-03: command results travel on a reliable ordered channel).

	UFUNCTION(Server, Reliable)
	void ServerEnsurePlayerWallet(const FString& CommandId, const AActor* Caller);
	void ServerEnsurePlayerWallet_Return(const FString& WalletId) const;

	UFUNCTION(Server, Reliable)
	void ServerTransfer(
		const FString& CommandId,
		const FString& DebitWalletId,
		const FString& CreditWalletId,
		int64 AmountMinorUnits,
		const FString& Reason,
		const AActor* Caller);
	void ServerTransfer_Return(const FCountyTransferResultView& Result) const;

	UFUNCTION(Server, Reliable)
	void ServerClaimParcel(const FString& CommandId, const FString& ParcelId, const AActor* Caller);
	void ServerClaimParcel_Return(int32 ErrorCode) const;

	UFUNCTION(Server, Reliable)
	void ServerPlaceModule(
		const FString& CommandId,
		const FString& ParcelId,
		int32 Kind,
		const FIntPoint& OriginCm,
		int32 RotationDegrees,
		const AActor* Caller);
	void ServerPlaceModule_Return(const FCountyPlacementResultView& Result) const;

private:
	// ---- Identity and command validation ----------------------------------

	/** Resolves the authenticated actor identity for a command caller. */
	[[nodiscard]] county::sim::EntityId ResolveActorIdentity(const AActor* Caller) const;

	/** Parses and validates a client command UUID; nil ids are rejected. */
	[[nodiscard]] county::sim::EntityId ParseCommandId(const FString& CommandId) const;

	/** True when this world instance may mutate authoritative state. */
	[[nodiscard]] bool HasServerAuthority() const;

	/** Deterministic personal wallet id for an authenticated actor identity. */
	[[nodiscard]] static county::sim::EntityId PersonalWalletId(const county::sim::EntityId& ActorId);

	/** Derives a stable v4-shaped EntityId from a server-side identity key. */
	[[nodiscard]] static county::sim::EntityId DeriveIdentity(const FString& IdentityKey);

	/** Builds one wallet projection from the authoritative domain state. */
	[[nodiscard]] FCountyWalletProjection BuildWalletProjection(const FString& WalletId) const;

	/** Publishes a committed-command receipt to bound UI listeners. */
	void PublishReceipt(const FCountyCommandReceiptView& Receipt) const;

	[[nodiscard]] static county::sim::EntityId ParseId(const FString& Text);
	[[nodiscard]] static FString IdToString(const county::sim::EntityId& Id);

	county::sim::Bank Bank;
	std::unique_ptr<county::sim::ConstructionRegistry> Construction;
	county::sim::SimTime CurrentSimTime;
};