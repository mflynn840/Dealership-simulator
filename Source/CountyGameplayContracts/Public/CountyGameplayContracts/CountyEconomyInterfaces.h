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
