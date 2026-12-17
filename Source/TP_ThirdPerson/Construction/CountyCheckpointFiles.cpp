// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyCheckpointFiles.h"

#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Misc/SecureHash.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#else
#include <cstdio>
#endif

namespace
{
	constexpr uint32 FileMagic = 0x45434350;
	constexpr uint32 FileVersion = 1;
	constexpr int64 DigestBytes = 20;
	constexpr int64 HeaderBytes = 3 * sizeof(uint32) + DigestBytes;
	constexpr int64 MaxPayloadBytes = 32 * 1024 * 1024;
	FCriticalSection CheckpointFileLock;

	FString BackupPath(const FString& Path)
	{
		return Path + TEXT(".bak");
	}

	bool ReadEnvelope(const FString& Path, TArray<uint8>& OutEnvelope, TArray<uint8>& OutPayload)
	{
		IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
		const int64 FileSize = Files.FileSize(*Path);
		if (FileSize <= HeaderBytes || FileSize > HeaderBytes + MaxPayloadBytes
			|| !FFileHelper::LoadFileToArray(OutEnvelope, *Path)
			|| OutEnvelope.Num() != FileSize)
		{
			return false;
		}

		FMemoryReader Reader(OutEnvelope, true);
		uint32 Magic = 0;
		uint32 Version = 0;
		uint32 PayloadBytes = 0;
		Reader << Magic << Version << PayloadBytes;
		if (Magic != FileMagic || Version != FileVersion || PayloadBytes != FileSize - HeaderBytes)
		{
			return false;
		}

		FSHAHash Stored;
		FSHAHash Computed;
		Reader.Serialize(Stored.Hash, DigestBytes);
		const uint8* Payload = OutEnvelope.GetData() + HeaderBytes;
		FSHA1::HashBuffer(Payload, PayloadBytes, Computed.Hash);
		if (Stored != Computed)
		{
			return false;
		}
		OutPayload.Reset();
		OutPayload.Append(Payload, PayloadBytes);
		return true;
	}

	bool ReplaceFile(const FString& TempPath, const FString& TargetPath)
	{
		// Both paths are in the same directory. UE's Windows MoveFile cannot replace
		// an existing target and IFileManager::Move can delete it before moving.
#if PLATFORM_WINDOWS
		return ::MoveFileExW(*TempPath, *TargetPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
		return std::rename(TCHAR_TO_UTF8(*TempPath), TCHAR_TO_UTF8(*TargetPath)) == 0;
#endif
	}

	bool WriteAndReplace(const FString& TargetPath, const TArray<uint8>& Envelope)
	{
		IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
		const FString TempPath = TargetPath + TEXT(".tmp.") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		TUniquePtr<IFileHandle> Output(Files.OpenWrite(*TempPath, false, false));
		const bool bWritten = Output && Output->Write(Envelope.GetData(), Envelope.Num()) && Output->Flush(true);
		Output.Reset();
		if (bWritten && ReplaceFile(TempPath, TargetPath))
		{
			return true;
		}
		Files.DeleteFile(*TempPath);
		return false;
	}
}

bool CountyCheckpointFiles::Write(const FString& Path, const TArray<uint8>& Payload)
{
	if (Payload.IsEmpty() || Payload.Num() > MaxPayloadBytes)
	{
		return false;
	}
	FScopeLock Lock(&CheckpointFileLock);
	IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
	if (!Files.CreateDirectoryTree(*FPaths::GetPath(Path)))
	{
		return false;
	}

	TArray<uint8> PreviousEnvelope;
	TArray<uint8> PreviousPayload;
	if (ReadEnvelope(Path, PreviousEnvelope, PreviousPayload) && !WriteAndReplace(BackupPath(Path), PreviousEnvelope))
	{
		return false;
	}

	FSHAHash Digest;
	FSHA1::HashBuffer(Payload.GetData(), Payload.Num(), Digest.Hash);
	TArray<uint8> Envelope;
	FMemoryWriter Writer(Envelope, true);
	uint32 Magic = FileMagic;
	uint32 Version = FileVersion;
	uint32 PayloadBytes = Payload.Num();
	Writer << Magic << Version << PayloadBytes;
	Writer.Serialize(Digest.Hash, DigestBytes);
	Envelope.Append(Payload);
	return WriteAndReplace(Path, Envelope);
}

CountyCheckpointFiles::EReadResult CountyCheckpointFiles::Read(const FString& Path, TArray<uint8>& OutPayload)
{
	FScopeLock Lock(&CheckpointFileLock);
	TArray<uint8> Envelope;
	OutPayload.Reset();
	if (ReadEnvelope(Path, Envelope, OutPayload))
	{
		return EReadResult::Primary;
	}
	return ReadEnvelope(BackupPath(Path), Envelope, OutPayload) ? EReadResult::Backup : EReadResult::MissingOrCorrupt;
}

bool CountyCheckpointFiles::ReadRecovery(const FString& Path, TArray<uint8>& OutPayload)
{
	FScopeLock Lock(&CheckpointFileLock);
	TArray<uint8> Envelope;
	OutPayload.Reset();
	return ReadEnvelope(BackupPath(Path), Envelope, OutPayload);
}

bool CountyCheckpointFiles::Delete(const FString& Path)
{
	FScopeLock Lock(&CheckpointFileLock);
	IPlatformFile& Files = FPlatformFileManager::Get().GetPlatformFile();
	const FString Backup = BackupPath(Path);
	// Remove recovery first so a deleted primary cannot reappear as a recovered slot.
	return (!Files.FileExists(*Backup) || Files.DeleteFile(*Backup))
		&& (!Files.FileExists(*Path) || Files.DeleteFile(*Path));
}
