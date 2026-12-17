// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

namespace CountyCheckpointFiles
{
	// File paths are supplied by the owning slot catalog. This layer handles bytes only.
	enum class EReadResult : uint8 { MissingOrCorrupt, Primary, Backup };

	bool Write(const FString& Path, const TArray<uint8>& Payload);
	EReadResult Read(const FString& Path, TArray<uint8>& OutPayload);
	bool ReadRecovery(const FString& Path, TArray<uint8>& OutPayload);
	bool Delete(const FString& Path);
}
