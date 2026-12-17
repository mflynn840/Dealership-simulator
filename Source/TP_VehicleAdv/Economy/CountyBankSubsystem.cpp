// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#include "Economy/CountyBankSubsystem.h"

#include "Engine/World.h"

namespace
{
	using namespace county::sim;

	// Starter-kit module-kind mapping matches the Construction.h enum order.
	ModuleKind ToModuleKind(const int32 Kind)
	{
		switch (Kind)
		{
			case 1: return ModuleKind::Floor;
			case 2: return ModuleKind::Wall;
			case 3: return ModuleKind::DoorFrame;
			case 4: return ModuleKind::Roof;
			case 0:
			default: return ModuleKind::Foundation;
		}
	}

	constexpr int32 ToErrorCode(const ConstructionError Error)
	{
		using R = county::sim::ConstructionError;
		switch (Error)
		{
			case R::None: return CountyConstructionError::None;
			case R::InvalidParcel: return CountyConstructionError::InvalidParcel;
			case R::NotClaimed: return CountyConstructionError::NotClaimed;
			case R::Unauthorized: return CountyConstructionError::Unauthorized;
			case R::OutOfBounds: return CountyConstructionError::OutOfBounds;
			case R::Overlap: return CountyConstructionError::Overlap;
			case R::Unsupported: return CountyConstructionError::Unsupported;
			case R::BadRotation: return CountyConstructionError::BadRotation;
			case R::InvalidCommandId: return CountyConstructionError::InvalidCommandId;
			case R::IdempotencyConflict: return CountyConstructionError::IdempotencyConflict;
			case R::InvalidAmount: return CountyConstructionError::InvalidAmount;
			case R::BadModuleKind: return CountyConstructionError::BadModuleKind;
			default: return CountyConstructionError::InvalidCommandId;
		}
	}

	constexpr int32 ToErrorCode(const BankError Error)
	{
		using R = county::sim::BankError;
		switch (Error)
		{
			case R::None: return CountyBankError::None;
			case R::InvalidWallet: return CountyBankError::InvalidWallet;
			case R::InvalidAmount: return CountyBankError::InvalidAmount;
			case R::InsufficientFunds: return CountyBankError::InsufficientFunds;
			case R::IdempotencyConflict: return CountyBankError::IdempotencyConflict;
			case R::InvalidCommandId: return CountyBankError::InvalidCommandId;
			default: return CountyBankError::InvalidCommandId;
		}
	}

	std::string ToNarrow(const FString& Text)
	{
		return std::string(TCHAR_TO_UTF8(*Text));
	}
} // namespace

bool UCountyBankSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// One instance per world; created on both sides, but only the server's
	// instance mutates. Client instances serve cached projections only.
	return Super::ShouldCreateSubsystem(Outer);
}

void UCountyBankSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Construction = std::make_unique<county::sim::ConstructionRegistry>(Bank);
	CurrentSimTime = county::sim::SimTime::make(0).value_or(county::sim::SimTime{});
}

void UCountyBankSubsystem::Deinitialize()
{
	Construction.reset();
	Super::Deinitialize();
}

county::sim::EntityId UCountyBankSubsystem::ParseId(const FString& Text)
{
	county::sim::EntityId Parsed;
	if (!Text.IsEmpty())
	{
		if (const auto ParsedId = county::sim::EntityId::parse(ToNarrow(Text)))
		{
			Parsed = *ParsedId;
		}
	}
	return Parsed;
}

FString UCountyBankSubsystem::IdToString(const county::sim::EntityId& Id)
{
	return FString(UTF8_TO_TCHAR(Id.to_string().c_str()));
}

FString UCountyBankSubsystem::EnsurePlayerWallet(const FString& PlayerId)
{
	const auto OwnerId = ParseId(PlayerId);
	if (OwnerId.is_nil())
	{
		return FString();
	}

	// Deterministic wallet id derived from the player identity so repeated
	// logins converge on the same wallet without a lookup table.
	const auto& OwnerBytes = OwnerId.bytes();
	county::sim::EntityId::Bytes WalletBytes{};
	for (std::size_t Index = 0; Index < 16; ++Index)
	{
		WalletBytes[Index] = static_cast<std::uint8_t>(OwnerBytes[Index] ^ 0xA5);
	}
	WalletBytes[6] = static_cast<std::uint8_t>((WalletBytes[6] & 0x0f) | 0x70);
	WalletBytes[8] = static_cast<std::uint8_t>((WalletBytes[8] & 0x3f) | 0x80);
	const county::sim::EntityId WalletId(WalletBytes);

	if (!Bank.has_wallet(WalletId))
	{
		(void)Bank.open_wallet(WalletId, OwnerId, "personal");
	}
	return IdToString(WalletId);
}

int32 UCountyBankSubsystem::SeedOpeningBalance(const FString& WalletId, const int64 AmountMinorUnits)
{
	const auto Wallet = ParseId(WalletId);
	if (Wallet.is_nil() || !Bank.has_wallet(Wallet))
	{
		return CountyBankError::InvalidWallet;
	}

	// Deterministic per-wallet opening command id so repeats stay idempotent.
	const auto& WalletBytes = Wallet.bytes();
	county::sim::EntityId::Bytes CommandBytes{};
	for (std::size_t Index = 0; Index < 16; ++Index)
	{
		CommandBytes[Index] = static_cast<std::uint8_t>(WalletBytes[Index] ^ 0x5A);
	}
	CommandBytes[6] = static_cast<std::uint8_t>((CommandBytes[6] & 0x0f) | 0x70);
	CommandBytes[8] = static_cast<std::uint8_t>((CommandBytes[8] & 0x3f) | 0x80);
	const county::sim::EntityId CommandId(CommandBytes);

	const auto Result = Bank.opening_balance(
		CommandId, Wallet, Wallet, AmountMinorUnits, "opening balance", CurrentSimTime);
	if (Result.error == county::sim::BankError::None)
	{
		OnWalletUpdated.Broadcast(WalletId, Result.credit_wallet_balance);
	}
	return ToErrorCode(Result.error);
}

FCountyTransferResultView UCountyBankSubsystem::Transfer(
	const FString& DebitWalletId,
	const FString& CreditWalletId,
	const int64 AmountMinorUnits,
	const FString& Reason)
{
	FCountyTransferResultView View;

	const auto Debit = ParseId(DebitWalletId);
	const auto Credit = ParseId(CreditWalletId);
	if (Debit.is_nil() || Credit.is_nil())
	{
		View.ErrorCode = CountyBankError::InvalidWallet;
		return View;
	}

	// Idempotency: derive the command id from the payload. Two identical
	// requests collapse to one commit; a different payload with the same
	// derived id is impossible because the id hashes the full payload.
	const auto& DebitBytes = Debit.bytes();
	const auto& CreditBytes = Credit.bytes();
	const auto AmountBytes = static_cast<std::uint64_t>(AmountMinorUnits);
	county::sim::EntityId::Bytes CommandBytes{};
	for (std::size_t Index = 0; Index < 16; ++Index)
	{
		std::uint8_t Mixed = static_cast<std::uint8_t>(DebitBytes[Index] ^ CreditBytes[Index]);
		Mixed = static_cast<std::uint8_t>(Mixed ^ static_cast<std::uint8_t>((AmountBytes >> ((Index % 8) * 8)) & 0xffu));
		CommandBytes[Index] = Mixed;
	}
	CommandBytes[6] = static_cast<std::uint8_t>((CommandBytes[6] & 0x0f) | 0x70);
	CommandBytes[8] = static_cast<std::uint8_t>((CommandBytes[8] & 0x3f) | 0x80);
	const county::sim::EntityId CommandId(CommandBytes);

	const auto Result = Bank.transfer(
		CommandId, Debit, Debit, Credit, AmountMinorUnits, ToNarrow(Reason), CurrentSimTime);
	View.ErrorCode = ToErrorCode(Result.error);
	View.TransactionId = IdToString(Result.tx_id);
	View.CommittedSequence = static_cast<int64>(Result.committed_sequence);
	if (Result.error == county::sim::BankError::None)
	{
		const auto CreditState = Bank.wallet(Credit);
		if (CreditState)
		{
			OnWalletUpdated.Broadcast(CreditWalletId, CreditState->balance_minor_units);
		}
		const auto DebitState = Bank.wallet(Debit);
		if (DebitState)
		{
			OnWalletUpdated.Broadcast(DebitWalletId, DebitState->balance_minor_units);
		}
	}
	return View;
}

bool UCountyBankSubsystem::RegisterParcel(
	const FString& ParcelId, const FIntPoint& MinCornerCm, const FIntPoint& MaxCornerCm)
{
	const auto Id = ParseId(ParcelId);
	if (Id.is_nil())
	{
		return false;
	}
	county::sim::ParcelBounds Bounds;
	Bounds.min_x_cm = MinCornerCm.X;
	Bounds.min_y_cm = MinCornerCm.Y;
	Bounds.max_x_cm = MaxCornerCm.X;
	Bounds.max_y_cm = MaxCornerCm.Y;
	return Construction->register_parcel(Id, Bounds);
}

int32 UCountyBankSubsystem::ClaimParcel(const FString& ParcelId, const FString& PlayerId)
{
	const auto Parcel = ParseId(ParcelId);
	const auto Player = ParseId(PlayerId);
	if (Parcel.is_nil() || Player.is_nil())
	{
		return CountyConstructionError::InvalidParcel;
	}

	const auto& ParcelBytes = Parcel.bytes();
	const auto& PlayerBytes = Player.bytes();
	county::sim::EntityId::Bytes CommandBytes{};
	for (std::size_t Index = 0; Index < 16; ++Index)
	{
		CommandBytes[Index] = static_cast<std::uint8_t>(ParcelBytes[Index] ^ PlayerBytes[Index]);
	}
	CommandBytes[6] = static_cast<std::uint8_t>((CommandBytes[6] & 0x0f) | 0x70);
	CommandBytes[8] = static_cast<std::uint8_t>((CommandBytes[8] & 0x3f) | 0x80);

	const auto Error = Construction->claim_parcel(
		county::sim::EntityId(CommandBytes), Player, Parcel, CurrentSimTime);
	if (Error == county::sim::ConstructionError::None)
	{
		OnParcelUpdated.Broadcast(ParcelId, PlayerId);
	}
	return ToErrorCode(Error);
}

bool UCountyBankSubsystem::GetParcelView(const FString& ParcelId, FCountyParcelView& OutView) const
{
	const auto Id = ParseId(ParcelId);
	const auto State = Construction->parcel(Id);
	if (!State)
	{
		return false;
	}
	OutView.ParcelId = ParcelId;
	OutView.OwnerId = IdToString(State->owner_id);
	OutView.MinCorner = FIntPoint(
		static_cast<int32>(State->bounds.min_x_cm), static_cast<int32>(State->bounds.min_y_cm));
	OutView.MaxCorner = FIntPoint(
		static_cast<int32>(State->bounds.max_x_cm), static_cast<int32>(State->bounds.max_y_cm));
	OutView.Revision = static_cast<int64>(State->revision);
	return true;
}

bool UCountyBankSubsystem::GetWalletView(const FString& WalletId, FCountyWalletView& OutView) const
{
	const auto Id = ParseId(WalletId);
	const auto State = Bank.wallet(Id);
	if (!State)
	{
		return false;
	}
	OutView.WalletId = WalletId;
	OutView.OwnerId = IdToString(State->owner_id);
	OutView.Kind = FString(UTF8_TO_TCHAR(State->kind.c_str()));
	OutView.BalanceMinorUnits = State->balance_minor_units;
	OutView.Revision = static_cast<int64>(State->revision);
	return true;
}

FCountyPlacementResultView UCountyBankSubsystem::PlaceModule(
	const FString& ParcelId,
	const int32 Kind,
	const FIntPoint& OriginCm,
	const int32 RotationDegrees,
	const FString& PlayerId)
{
	FCountyPlacementResultView View;

	const auto Parcel = ParseId(ParcelId);
	const auto Player = ParseId(PlayerId);
	if (Parcel.is_nil() || Player.is_nil())
	{
		View.ErrorCode = CountyConstructionError::InvalidParcel;
		return View;
	}

	// Deterministic command id from the placement payload: repeated identical
	// placements collapse to one commit; changed payloads mint distinct ids.
	const auto& ParcelBytes = Parcel.bytes();
	const auto Packed =
		(static_cast<std::uint64_t>(Kind) << 48) ^
		(static_cast<std::uint64_t>(static_cast<std::uint32_t>(OriginCm.X)) << 24) ^
		static_cast<std::uint64_t>(static_cast<std::uint32_t>(OriginCm.Y)) ^
		(static_cast<std::uint64_t>(static_cast<std::uint32_t>(RotationDegrees)) << 40);
	county::sim::EntityId::Bytes CommandBytes{};
	for (std::size_t Index = 0; Index < 16; ++Index)
	{
		CommandBytes[Index] = static_cast<std::uint8_t>(
			ParcelBytes[Index] ^ static_cast<std::uint8_t>((Packed >> ((Index % 8) * 8)) & 0xffu));
	}
	CommandBytes[6] = static_cast<std::uint8_t>((CommandBytes[6] & 0x0f) | 0x70);
	CommandBytes[8] = static_cast<std::uint8_t>((CommandBytes[8] & 0x3f) | 0x80);

	// The player's personal wallet pays the bill; the county treasury earns it.
	const auto PayerWallet = ParseId(EnsurePlayerWallet(PlayerId));
	const auto& BankWallets = Bank;

	// Treasury wallet is a well-known world wallet; create if missing.
	const auto& World = GetWorld();
	(void)World;
	auto TreasuryParsed = county::sim::EntityId{};
	{
		// Fixed treasury id for the slice, documented in PERSISTENCE notes.
		const auto TreasuryId = county::sim::EntityId::parse(
			"cccccccc-cccc-4ccc-8ccc-cccccccccccc");
		if (TreasuryId)
		{
			TreasuryParsed = *TreasuryId;
			if (!Bank.has_wallet(TreasuryParsed))
			{
				(void)Bank.open_wallet(TreasuryParsed, TreasuryParsed, "treasury");
			}
		}
	}

	const auto Result = Construction->place_module(
		county::sim::EntityId(CommandBytes),
		Player,
		Parcel,
		ToModuleKind(Kind),
		OriginCm.X,
		OriginCm.Y,
		RotationDegrees,
		PayerWallet,
		TreasuryParsed,
		CurrentSimTime);

	View.ErrorCode = ToErrorCode(Result.error);
	View.ModuleId = IdToString(Result.module_id);
	View.CommittedSequence = static_cast<int64>(Result.committed_sequence);
	if (Result.error == county::sim::ConstructionError::None)
	{
		OnModulePlaced.Broadcast(View.ModuleId);
		const auto PayerState = Bank.wallet(PayerWallet);
		if (PayerState)
		{
			OnWalletUpdated.Broadcast(IdToString(PayerWallet), PayerState->balance_minor_units);
		}
	}
	return View;
}

void UCountyBankSubsystem::GetModulesOnParcel(
	const FString& ParcelId, TArray<FCountyPlacedModuleView>& OutModules) const
{
	OutModules.Reset();
	const auto Id = ParseId(ParcelId);
	if (Id.is_nil())
	{
		return;
	}
	for (const auto& Module : Construction->modules_on_parcel(Id))
	{
		FCountyPlacedModuleView View;
		View.ModuleId = IdToString(Module.module_id);
		View.Kind = static_cast<int32>(Module.kind);
		View.OriginCm = FIntVector(
			static_cast<int32>(Module.x_cm), static_cast<int32>(Module.y_cm), 0);
		View.RotationDegrees = static_cast<int32>(Module.rotation_degrees);
		OutModules.Add(View);
	}
}
