// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

namespace county::sim
{
	class Bank;
	struct BusinessSnapshot;
}

namespace CountyLedgerCheckpoint
{
	bool Capture(const county::sim::Bank& Bank, uint64 CommandCounter, TArray<uint8>& OutBytes);
	bool Restore(const TArray<uint8>& Bytes, county::sim::Bank& OutBank, uint64& OutCommandCounter,
		const county::sim::BusinessSnapshot* Businesses = nullptr);
}
