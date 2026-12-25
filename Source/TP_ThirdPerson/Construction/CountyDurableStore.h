// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SQLiteDatabase.h"
#include "CountyDurableStore.generated.h"


USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyPlayerStatsRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Strength = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Intelligence = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Charm = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Luck = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Dexterity = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stats")
	int32 Endurance = 5;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyDynastyRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	int32 Generation = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	int64 InheritanceCents = 2500000;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	FString InheritedBusiness = TEXT("None");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	int32 RollsRemaining = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	bool bEstateConfirmed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	int32 DeathCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dynasty")
	FCountyPlayerStatsRecord Stats;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyMotelRoomRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	int32 RoomNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	FString Theme = TEXT("Standard");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	bool bOccupied = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	bool bDirty = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	bool bLuggagePending = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Motel")
	int32 NightlyRateCents = 8500;
};

USTRUCT(BlueprintType)
struct TP_THIRDPERSON_API FCountyRestaurantTableDBRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 TableNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	FString MenuTier = TEXT("DinerClassics");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	bool bOccupied = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	bool bOrderTaken = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	bool bFoodReady = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	bool bDirty = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Restaurant")
	int32 PriceCents = 2800;
};

/**
 * Authoritative SQLite 3 + WAL durable store for Enterprise County.
 * Enforces schema migrations, idempotent economy receipts, monotonic revisions,
 * integrity checks, and rotating backups to satisfy PERSISTENCE_DESIGN.md.
 */
UCLASS()
class TP_THIRDPERSON_API UCountyDurableStore : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UCountyDurableStore();
	virtual ~UCountyDurableStore() override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Opens (or re-opens) the SQLite store at an explicit path, e.g. for isolated automation tests. */
	bool OpenAtPath(const FString& InDatabasePath);
	void CloseDatabase();

	bool IsDatabaseOpen() const { return bOpen; }
	FString GetJournalMode() const;
	FString GetDatabasePath() const { return DatabasePath; }
	int64 GetCurrentRevision() const { return CurrentRevision; }
	bool RunIntegrityCheck() const;
	bool CreateBackupSnapshot();

	/** Records an atomic, idempotent economy receipt. Returns false if duplicate key already committed. */
	bool RecordEconomyReceipt(const FString& IdempotencyKey, const FString& Category, int64 AmountCents, const FString& Memo);
	bool HasReceipt(const FString& IdempotencyKey) const;
	int64 GetEconomyReceiptCount() const;
	int64 GetTotalEconomyDeltaCents() const;

	bool SaveDynasty(const FCountyDynastyRecord& Record);
	bool LoadDynasty(FCountyDynastyRecord& OutRecord) const;

	bool SaveMotelRoom(const FCountyMotelRoomRecord& Room);
	TArray<FCountyMotelRoomRecord> LoadMotelRooms() const;

	bool SaveRestaurantTable(const FCountyRestaurantTableDBRecord& Table);
	TArray<FCountyRestaurantTableDBRecord> LoadRestaurantTables() const;

	bool SetKeyValue(const FString& Key, const FString& Value);
	FString GetKeyValue(const FString& Key, const FString& DefaultValue = FString()) const;

private:
	bool OpenAndMigrate();
	bool ExecuteSQL(const FString& SQL) const;

	TUniquePtr<FSQLiteDatabase> Database;
	FString DatabasePath;
	bool bOpen = false;
	int64 CurrentRevision = 0;
};
