// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyLedgerCheckpoint.h"

#include "CountySimCore/WorldStore.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#include <set>
#include <type_traits>

namespace
{
	using namespace county::sim;

	constexpr uint32 CurrentVersion = 1;
	constexpr uint32 MaxWallets = 250'000;
	constexpr uint32 MaxJournalEntries = 1'000'000;
	constexpr int64 MaxLedgerBytes = 24 * 1024 * 1024;
	constexpr int32 MaxStringBytes = 4096;

	void SerializeId(FArchive& Archive, EntityId& Id)
	{
		EntityId::Bytes Bytes = Id.bytes();
		Archive.Serialize(Bytes.data(), Bytes.size());
		if (Archive.IsLoading())
		{
			Id = EntityId(Bytes);
		}
	}

	template <typename T>
	void SerializeInteger(FArchive& Archive, T& Value)
	{
		using FWireType = std::conditional_t<std::is_signed_v<T>, int64, uint64>;
		FWireType Wire = Value;
		Archive << Wire;
		Value = static_cast<T>(Wire);
	}

	void SerializeText(FArchive& Archive, std::string& Value)
	{
		if (Archive.IsSaving() && Value.size() > MaxStringBytes)
		{
			Archive.SetError();
			return;
		}
		int32 Size = Archive.IsSaving() ? static_cast<int32>(Value.size()) : 0;
		Archive << Size;
		if (Size < 0 || Size > MaxStringBytes || (Archive.IsLoading() && Size > Archive.TotalSize() - Archive.Tell()))
		{
			Archive.SetError();
			return;
		}
		if (Archive.IsLoading())
		{
			Value.resize(Size);
		}
		Archive.Serialize(Value.data(), Size);
	}

	void SerializeWallet(FArchive& Archive, WalletState& Wallet)
	{
		SerializeId(Archive, Wallet.wallet_id);
		SerializeId(Archive, Wallet.owner_id);
		SerializeText(Archive, Wallet.kind);
		SerializeInteger(Archive, Wallet.balance_minor_units);
		SerializeInteger(Archive, Wallet.revision);
	}

	void SerializeTransaction(FArchive& Archive, JournalTransaction& Transaction, CommandReceipt& Receipt)
	{
		SerializeId(Archive, Transaction.tx_id);
		SerializeId(Archive, Transaction.command_id);
		SerializeText(Archive, Transaction.reason);

		int64 PostedSeconds = Transaction.posted_at.seconds();
		Archive << PostedSeconds;
		const std::optional<SimTime> PostedAt = SimTime::make(PostedSeconds);
		if (!PostedAt)
		{
			Archive.SetError();
			return;
		}
		Transaction.posted_at = *PostedAt;

		uint32 Count = Archive.IsSaving() ? static_cast<uint32>(Transaction.lines.size()) : 0;
		Archive << Count;
		if (Count == 0 || Count > 2)
		{
			Archive.SetError();
			return;
		}
		Transaction.lines.resize(Count);
		for (JournalLine& Line : Transaction.lines)
		{
			SerializeId(Archive, Line.wallet_id);
			SerializeInteger(Archive, Line.signed_amount);
		}

		Receipt.command_id = Transaction.command_id;
		SerializeId(Archive, Receipt.actor_id);
		Archive.Serialize(Receipt.payload_fingerprint.data(), Receipt.payload_fingerprint.size());
		SerializeInteger(Archive, Receipt.committed_sequence);
	}
}

bool CountyLedgerCheckpoint::Capture(const county::sim::Bank& Bank, uint64 CommandCounter, TArray<uint8>& OutBytes)
{
	OutBytes.Reset();
	if (Bank.wallets().size() > MaxWallets || Bank.journal().size() > MaxJournalEntries || CommandCounter == 0)
	{
		return false;
	}

	FMemoryWriter Writer(OutBytes, true);
	uint32 Version = CurrentVersion;
	uint32 WalletCount = static_cast<uint32>(Bank.wallets().size());
	Writer << Version << CommandCounter << WalletCount;
	for (const auto& [Id, Wallet] : Bank.wallets())
	{
		WalletState Copy = Wallet;
		SerializeWallet(Writer, Copy);
	}
	uint32 JournalCount = static_cast<uint32>(Bank.journal().size());
	Writer << JournalCount;
	for (const JournalTransaction& Transaction : Bank.journal())
	{
		std::optional<CommandReceipt> Receipt = Bank.receipt(Transaction.command_id);
		if (!Receipt)
		{
			return false;
		}
		JournalTransaction Copy = Transaction;
		SerializeTransaction(Writer, Copy, *Receipt);
		if (Writer.IsError() || Writer.Tell() > MaxLedgerBytes)
		{
			return false;
		}
	}
	return !Writer.IsError();
}

bool CountyLedgerCheckpoint::Restore(const TArray<uint8>& Bytes, county::sim::Bank& OutBank, uint64& OutCommandCounter,
	const county::sim::BusinessSnapshot* Businesses)
{
	if (Bytes.IsEmpty() || Bytes.Num() > MaxLedgerBytes)
	{
		return false;
	}

	FMemoryReader Reader(Bytes, true);
	uint32 Version = 0;
	uint32 WalletCount = 0;
	uint64 CommandCounter = 0;
	Reader << Version << CommandCounter << WalletCount;
	if (Reader.IsError() || Version != CurrentVersion || CommandCounter == 0 || WalletCount > MaxWallets)
	{
		return false;
	}

	WorldSnapshot Snapshot;
	Snapshot.schema_version = 3;
	std::set<EntityId> SeenWallets;
	for (uint32 Index = 0; Index < WalletCount; ++Index)
	{
		WalletState Wallet;
		SerializeWallet(Reader, Wallet);
		if (Reader.IsError() || Wallet.wallet_id.is_nil() || Wallet.owner_id.is_nil() || Wallet.balance_minor_units < 0
			|| !SeenWallets.insert(Wallet.wallet_id).second)
		{
			return false;
		}
		Snapshot.wallets.push_back(std::move(Wallet));
	}

	uint32 JournalCount = 0;
	Reader << JournalCount;
	if (Reader.IsError() || JournalCount > MaxJournalEntries)
	{
		return false;
	}
	for (uint32 Index = 0; Index < JournalCount; ++Index)
	{
		JournalTransaction Transaction;
		CommandReceipt Receipt;
		SerializeTransaction(Reader, Transaction, Receipt);
		if (Reader.IsError())
		{
			return false;
		}
		Snapshot.journal.push_back(std::move(Transaction));
		Snapshot.bank_receipts.push_back(std::move(Receipt));
	}
	if (Reader.Tell() != Bytes.Num())
	{
		return false;
	}

	if (Businesses)
	{
		Snapshot.businesses = *Businesses;
	}
	RestoredWorld Restored = restore_world(Snapshot);
	if (!Restored.bank)
	{
		return false;
	}
	OutBank = std::move(*Restored.bank);
	OutCommandCounter = CommandCounter;
	return true;
}
