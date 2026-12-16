// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

// Reflected contracts for the authoritative bank/construction command path
// (CORE_ARCHITECTURE §3/§4). UI and Blueprint presentation consume these as
// read-only projections; all mutations go through server RPCs that forward to
// CountySimCore. No client may create authoritative balances or ownership.

#pragma once

#include "CoreMinimal.h"
#include "CountyEconomyInterfaces.generated.h"

/** Read-only projection of a wallet balance for UI display. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyWalletView
{
	GENERATED_BODY()

	/** Stable wallet id, canonical UUID string. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString WalletId;

	/** Owner actor id, canonical UUID string. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString OwnerId;

	/** Wallet kind: personal, escrow, treasury, origin. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString Kind;

	/** Balance in minor units (cents). Checked int64 on the authority. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 BalanceMinorUnits = 0;

	/** Optimistic revision for stale-write detection. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 Revision = 0;
};

/** Server-computed result of a transfer command. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyTransferResultView
{
	GENERATED_BODY()

	/** 0 = accepted; otherwise a CountyBankError code. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int32 ErrorCode = 0;

	/** Canonical transaction id when accepted. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString TransactionId;

	/** Authoritative committed sequence for ordering UI updates. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 CommittedSequence = 0;
};

/** Read-only projection of a claimed parcel. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyParcelView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString ParcelId;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString OwnerId;

	/** Parcel bounds in world centimetres (min/max corners). */
	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FIntPoint MinCorner = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FIntPoint MaxCorner = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int64 Revision = 0;
};

/** Read-only projection of a placed starter-kit module. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyPlacedModuleView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString ModuleId;

	/** 0=foundation, 1=floor, 2=wall, 3=door frame, 4=roof. */
	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int32 Kind = 0;

	/** World-space snapped origin in centimetres (Z computed by presenter). */
	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FIntVector OriginCm = FIntVector::ZeroValue;

	/** Structural rotation in 90-degree increments. */
	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int32 RotationDegrees = 0;
};

/** Server-computed placement decision with a presentation-ready reason. */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyPlacementResultView
{
	GENERATED_BODY()

	/** 0 = accepted; otherwise a CountyConstructionError code. */
	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int32 ErrorCode = 0;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString ModuleId;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int64 CommittedSequence = 0;
};

/** Declared error codes shared with CountySimCore::BankError. */
namespace CountyBankError
{
	constexpr int32 None = 0;
	constexpr int32 InvalidWallet = 1;
	constexpr int32 InvalidAmount = 2;
	constexpr int32 InsufficientFunds = 3;
	constexpr int32 IdempotencyConflict = 4;
	constexpr int32 InvalidCommandId = 5;
} // namespace CountyBankError

/** Declared error codes shared with CountySimCore::ConstructionError. */
namespace CountyConstructionError
{
	constexpr int32 None = 0;
	constexpr int32 InvalidParcel = 1;
	constexpr int32 NotClaimed = 2;
	constexpr int32 Unauthorized = 3;
	constexpr int32 OutOfBounds = 4;
	constexpr int32 Overlap = 5;
	constexpr int32 Unsupported = 6;
	constexpr int32 BadRotation = 7;
	constexpr int32 InvalidCommandId = 8;
	constexpr int32 IdempotencyConflict = 9;
	constexpr int32 InvalidAmount = 10;
	constexpr int32 BadModuleKind = 11;
} // namespace CountyConstructionError

/**
 * Command-envelope level errors raised by the server-owned economy service
 * before a command reaches CountySimCore (CORE_ARCHITECTURE §4 taxonomy).
 * These cover authority and identity validation that the pure domain cannot
 * perform because it has no knowledge of network roles or sessions.
 */
namespace CountyEconomyCommandError
{
	constexpr int32 None = 0;
	/** Command arrived on a connection without server authority. */
	constexpr int32 NotAuthoritative = 1;
	/** Caller identity could not be resolved from authenticated server context. */
	constexpr int32 UnauthenticatedActor = 2;
	/** Command id was nil or not a canonical UUID. */
	constexpr int32 InvalidCommandId = 3;
	/** Same command id reused with a different payload fingerprint. */
	constexpr int32 IdempotencyConflict = 4;
} // namespace CountyEconomyCommandError

/**
 * Server receipt for one committed economy command (NET-03: "Server receipt
 * includes sequence, relevant changed revisions"). The client correlates the
 * receipt with its own command id and refreshes projections when the receipt
 * sequence advances past what it has applied.
 */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyCommandReceiptView
{
	GENERATED_BODY()

	/** Client-supplied command UUID echoed back for correlation. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString CommandId;

	/** 0 = accepted; otherwise a CountyBankError/CountyConstructionError/CountyEconomyCommandError code. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int32 ErrorCode = 0;

	/** Authoritative committed sequence for ordering UI updates. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 CommittedSequence = 0;

	/** Revisions of the entities this command changed, for stale-write detection. */
	UPROPERTY(BlueprintReadOnly, Category="Economy")
	TArray<int64> ChangedRevisions;
};

/**
 * Read-only projection of one wallet for a specific authorized client.
 * NET-03: owner-specific wallet projections go only to the authorized
 * client; public price/stock availability is aggregated separately.
 */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyWalletProjection
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString WalletId;

	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString OwnerId;

	UPROPERTY(BlueprintReadOnly, Category="Economy")
	FString Kind;

	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 BalanceMinorUnits = 0;

	UPROPERTY(BlueprintReadOnly, Category="Economy")
	int64 Revision = 0;
};

/**
 * Read-only projection of a claimed parcel for client display. Parcels are
 * public-ish world state; ownership and bounds replicate to all relevant
 * clients so construction presentation can instantiate locally (NET-03).
 */
USTRUCT(BlueprintType)
struct COUNTYGAMEPLAYCONTRACTS_API FCountyParcelProjection
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString ParcelId;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FString OwnerId;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FIntPoint MinCorner = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	FIntPoint MaxCorner = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category="Construction")
	int64 Revision = 0;
};
