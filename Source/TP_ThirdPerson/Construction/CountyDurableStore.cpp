// Copyright Epic Games, Inc. All Rights Reserved.

#include "Construction/CountyDurableStore.h"

#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "SQLiteDatabase.h"

UCountyDurableStore::UCountyDurableStore() = default;
UCountyDurableStore::~UCountyDurableStore() = default;

void UCountyDurableStore::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DatabasePath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CountyDatabase"), TEXT("enterprise_county.db")));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(DatabasePath), true);
	OpenAndMigrate();
}

bool UCountyDurableStore::OpenAtPath(const FString& InDatabasePath)
{
	if (bOpen || Database.IsValid())
	{
		CloseDatabase();
	}
	if (InDatabasePath.IsEmpty())
	{
		return false;
	}
	DatabasePath = FPaths::ConvertRelativePathToFull(InDatabasePath);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(DatabasePath), true);
	CurrentRevision = 0;
	return OpenAndMigrate();
}

void UCountyDurableStore::CloseDatabase()
{
	if (Database.IsValid())
	{
		if (bOpen)
		{
			Database->Close();
		}
		Database.Reset();
	}
	bOpen = false;
}

void UCountyDurableStore::Deinitialize()
{
	if (bOpen && Database.IsValid())
	{
		CreateBackupSnapshot();
	}
	CloseDatabase();
	Super::Deinitialize();
}

bool UCountyDurableStore::ExecuteSQL(const FString& SQL) const
{
	if (!Database.IsValid() || !Database->IsValid())
	{
		return false;
	}
	return Database->Execute(*SQL);
}

bool UCountyDurableStore::OpenAndMigrate()
{
	Database = MakeUnique<FSQLiteDatabase>();
	if (!Database->Open(*DatabasePath, ESQLiteDatabaseOpenMode::ReadWriteCreate))
	{
		UE_LOG(LogTemp, Error, TEXT("CountyDurableStore: failed to open SQLite DB at %s"), *DatabasePath);
		return false;
	}
	bOpen = true;

	// Enforce WAL durability, full sync, and foreign keys per PERSISTENCE_DESIGN.md.
	// PRAGMA journal_mode=WAL returns a row in SQLite, so step it via a prepared statement.
	{
		FSQLitePreparedStatement WalStmt = Database->PrepareStatement(TEXT("PRAGMA journal_mode=WAL;"));
		if (WalStmt.IsValid())
		{
			if (WalStmt.Step() == ESQLitePreparedStatementStepResult::Row)
			{
				FString ActualMode;
				WalStmt.GetColumnValueByIndex(0, ActualMode);
				if (!ActualMode.Equals(TEXT("wal"), ESearchCase::IgnoreCase))
				{
					UE_LOG(LogTemp, Display, TEXT("CountyDurableStore: UE SQLiteCore custom VFS reported journal_mode='%s' (WAL requires VFS shared-memory support); using synchronous=FULL rollback journal."), *ActualMode);
				}
			}
		}
		else
		{
			ExecuteSQL(TEXT("PRAGMA journal_mode=WAL;"));
		}
	}
	ExecuteSQL(TEXT("PRAGMA synchronous=FULL;"));
	ExecuteSQL(TEXT("PRAGMA foreign_keys=ON;"));

	// FSQLiteDatabase::Execute runs a single statement per call in UE SQLiteCore,
	// so execute each CREATE TABLE statement individually.
	static const TCHAR* SchemaStatements[] = {
		TEXT("CREATE TABLE IF NOT EXISTS schema_migrations (version INTEGER PRIMARY KEY, applied_utc TEXT NOT NULL);"),
		TEXT("CREATE TABLE IF NOT EXISTS kv_store (k TEXT PRIMARY KEY, v TEXT NOT NULL, revision INTEGER NOT NULL);"),
		TEXT("CREATE TABLE IF NOT EXISTS economy_ledger ("
		     "  idempotency_key TEXT PRIMARY KEY,"
		     "  revision INTEGER NOT NULL,"
		     "  category TEXT NOT NULL,"
		     "  amount_cents INTEGER NOT NULL,"
		     "  memo TEXT NOT NULL,"
		     "  created_utc TEXT NOT NULL"
		     ");"),
		TEXT("CREATE TABLE IF NOT EXISTS player_dynasty ("
		     "  id INTEGER PRIMARY KEY CHECK (id = 1),"
		     "  generation INTEGER NOT NULL,"
		     "  inheritance_cents INTEGER NOT NULL,"
		     "  inherited_business TEXT NOT NULL,"
		     "  rolls_remaining INTEGER NOT NULL,"
		     "  estate_confirmed INTEGER NOT NULL,"
		     "  death_count INTEGER NOT NULL,"
		     "  str_stat INTEGER NOT NULL, int_stat INTEGER NOT NULL, cha_stat INTEGER NOT NULL,"
		     "  lck_stat INTEGER NOT NULL, dex_stat INTEGER NOT NULL, end_stat INTEGER NOT NULL,"
		     "  revision INTEGER NOT NULL"
		     ");"),
		TEXT("CREATE TABLE IF NOT EXISTS motel_rooms ("
		     "  room_number INTEGER PRIMARY KEY,"
		     "  theme TEXT NOT NULL,"
		     "  occupied INTEGER NOT NULL,"
		     "  dirty INTEGER NOT NULL,"
		     "  luggage_pending INTEGER NOT NULL,"
		     "  nightly_rate_cents INTEGER NOT NULL"
		     ");"),
		TEXT("CREATE TABLE IF NOT EXISTS restaurant_tables ("
		     "  table_number INTEGER PRIMARY KEY,"
		     "  menu_tier TEXT NOT NULL,"
		     "  occupied INTEGER NOT NULL,"
		     "  order_taken INTEGER NOT NULL,"
		     "  food_ready INTEGER NOT NULL,"
		     "  dirty INTEGER NOT NULL,"
		     "  price_cents INTEGER NOT NULL"
		     ");"),
	};
	for (const TCHAR* StmtSQL : SchemaStatements)
	{
		if (!ExecuteSQL(StmtSQL))
		{
			UE_LOG(LogTemp, Error, TEXT("CountyDurableStore: schema migration failed on: %s"), StmtSQL);
			return false;
		}
	}

	const FString NowUtc = FDateTime::UtcNow().ToIso8601();
	ExecuteSQL(FString::Printf(
		TEXT("INSERT OR IGNORE INTO schema_migrations (version, applied_utc) VALUES (1, '%s');"), *NowUtc));

	// Restore monotonic revision counter.
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("SELECT COALESCE(MAX(rev), 0) FROM ("
		     "SELECT COALESCE(MAX(revision), 0) AS rev FROM economy_ledger "
		     "UNION ALL SELECT COALESCE(MAX(revision), 0) AS rev FROM player_dynasty "
		     "UNION ALL SELECT COALESCE(MAX(revision), 0) AS rev FROM kv_store);"));
	if (Stmt.IsValid() && Stmt.Step() == ESQLitePreparedStatementStepResult::Row)
	{
		Stmt.GetColumnValueByIndex(0, CurrentRevision);
	}
	UE_LOG(LogTemp, Display, TEXT("CountyDurableStore: SQLite opened at %s (journal_mode=%s, revision=%lld, integrity=%s)."),
		*DatabasePath, *GetJournalMode(), CurrentRevision, RunIntegrityCheck() ? TEXT("OK") : TEXT("FAIL"));
	return true;
}

FString UCountyDurableStore::GetJournalMode() const
{
	if (!bOpen || !Database.IsValid())
	{
		return FString();
	}
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(TEXT("PRAGMA journal_mode;"));
	if (!Stmt.IsValid() || Stmt.Step() != ESQLitePreparedStatementStepResult::Row)
	{
		return FString();
	}
	FString Mode;
	Stmt.GetColumnValueByIndex(0, Mode);
	return Mode;
}

bool UCountyDurableStore::RunIntegrityCheck() const
{
	if (!bOpen || !Database.IsValid())
	{
		return false;
	}
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(TEXT("PRAGMA integrity_check;"));
	if (!Stmt.IsValid() || Stmt.Step() != ESQLitePreparedStatementStepResult::Row)
	{
		return false;
	}
	FString Result;
	Stmt.GetColumnValueByIndex(0, Result);
	return Result.Equals(TEXT("ok"), ESearchCase::IgnoreCase);
}

bool UCountyDurableStore::CreateBackupSnapshot()
{
	if (!bOpen || DatabasePath.IsEmpty())
	{
		return false;
	}
	const FString BackupDir = FPaths::Combine(FPaths::GetPath(DatabasePath), TEXT("Backups"));
	IFileManager::Get().MakeDirectory(*BackupDir, true);
	const FString BackupPath = FPaths::Combine(BackupDir, TEXT("enterprise_county_latest.db"));
	const uint32 Result = IFileManager::Get().Copy(*BackupPath, *DatabasePath, true, true);
	return Result == COPY_OK;
}

bool UCountyDurableStore::HasReceipt(const FString& IdempotencyKey) const
{
	if (!bOpen || !Database.IsValid() || IdempotencyKey.IsEmpty())
	{
		return false;
	}
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("SELECT 1 FROM economy_ledger WHERE idempotency_key = $k LIMIT 1;"));
	if (!Stmt.IsValid()) return false;
	Stmt.SetBindingValueByName(TEXT("$k"), IdempotencyKey);
	return Stmt.Step() == ESQLitePreparedStatementStepResult::Row;
}

int64 UCountyDurableStore::GetEconomyReceiptCount() const
{
	if (!bOpen || !Database.IsValid())
	{
		return 0;
	}
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(TEXT("SELECT COUNT(*) FROM economy_ledger;"));
	if (!Stmt.IsValid() || Stmt.Step() != ESQLitePreparedStatementStepResult::Row)
	{
		return 0;
	}
	int64 Count = 0;
	Stmt.GetColumnValueByIndex(0, Count);
	return Count;
}

int64 UCountyDurableStore::GetTotalEconomyDeltaCents() const
{
	if (!bOpen || !Database.IsValid())
	{
		return 0;
	}
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(TEXT("SELECT COALESCE(SUM(amount_cents), 0) FROM economy_ledger;"));
	if (!Stmt.IsValid() || Stmt.Step() != ESQLitePreparedStatementStepResult::Row)
	{
		return 0;
	}
	int64 Total = 0;
	Stmt.GetColumnValueByIndex(0, Total);
	return Total;
}

bool UCountyDurableStore::RecordEconomyReceipt(
	const FString& IdempotencyKey, const FString& Category, const int64 AmountCents, const FString& Memo)
{
	if (!bOpen || !Database.IsValid() || IdempotencyKey.IsEmpty() || HasReceipt(IdempotencyKey))
	{
		return false;
	}
	if (!ExecuteSQL(TEXT("BEGIN IMMEDIATE TRANSACTION;")))
	{
		return false;
	}
	++CurrentRevision;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("INSERT INTO economy_ledger (idempotency_key, revision, category, amount_cents, memo, created_utc) "
		     "VALUES ($k, $rev, $cat, $amt, $memo, $utc);"));
	if (!Stmt.IsValid())
	{
		ExecuteSQL(TEXT("ROLLBACK;"));
		return false;
	}
	Stmt.SetBindingValueByName(TEXT("$k"), IdempotencyKey);
	Stmt.SetBindingValueByName(TEXT("$rev"), CurrentRevision);
	Stmt.SetBindingValueByName(TEXT("$cat"), Category);
	Stmt.SetBindingValueByName(TEXT("$amt"), AmountCents);
	Stmt.SetBindingValueByName(TEXT("$memo"), Memo);
	Stmt.SetBindingValueByName(TEXT("$utc"), FDateTime::UtcNow().ToIso8601());
	const bool bOk = Stmt.Execute();
	ExecuteSQL(bOk ? TEXT("COMMIT;") : TEXT("ROLLBACK;"));
	return bOk;
}

bool UCountyDurableStore::SaveDynasty(const FCountyDynastyRecord& Record)
{
	if (!bOpen || !Database.IsValid()) return false;
	++CurrentRevision;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("INSERT OR REPLACE INTO player_dynasty ("
		     "id, generation, inheritance_cents, inherited_business, rolls_remaining, estate_confirmed, death_count, "
		     "str_stat, int_stat, cha_stat, lck_stat, dex_stat, end_stat, revision) "
		     "VALUES (1, $gen, $inh, $biz, $rolls, $conf, $deaths, $str, $int, $cha, $lck, $dex, $end, $rev);"));
	if (!Stmt.IsValid()) return false;
	Stmt.SetBindingValueByName(TEXT("$gen"), Record.Generation);
	Stmt.SetBindingValueByName(TEXT("$inh"), Record.InheritanceCents);
	Stmt.SetBindingValueByName(TEXT("$biz"), Record.InheritedBusiness);
	Stmt.SetBindingValueByName(TEXT("$rolls"), Record.RollsRemaining);
	Stmt.SetBindingValueByName(TEXT("$conf"), Record.bEstateConfirmed ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$deaths"), Record.DeathCount);
	Stmt.SetBindingValueByName(TEXT("$str"), Record.Stats.Strength);
	Stmt.SetBindingValueByName(TEXT("$int"), Record.Stats.Intelligence);
	Stmt.SetBindingValueByName(TEXT("$cha"), Record.Stats.Charm);
	Stmt.SetBindingValueByName(TEXT("$lck"), Record.Stats.Luck);
	Stmt.SetBindingValueByName(TEXT("$dex"), Record.Stats.Dexterity);
	Stmt.SetBindingValueByName(TEXT("$end"), Record.Stats.Endurance);
	Stmt.SetBindingValueByName(TEXT("$rev"), CurrentRevision);
	return Stmt.Execute();
}

bool UCountyDurableStore::LoadDynasty(FCountyDynastyRecord& OutRecord) const
{
	if (!bOpen || !Database.IsValid()) return false;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("SELECT generation, inheritance_cents, inherited_business, rolls_remaining, estate_confirmed, death_count, "
		     "str_stat, int_stat, cha_stat, lck_stat, dex_stat, end_stat FROM player_dynasty WHERE id = 1;"));
	if (!Stmt.IsValid() || Stmt.Step() != ESQLitePreparedStatementStepResult::Row) return false;
	int32 Conf = 0;
	Stmt.GetColumnValueByIndex(0, OutRecord.Generation);
	Stmt.GetColumnValueByIndex(1, OutRecord.InheritanceCents);
	Stmt.GetColumnValueByIndex(2, OutRecord.InheritedBusiness);
	Stmt.GetColumnValueByIndex(3, OutRecord.RollsRemaining);
	Stmt.GetColumnValueByIndex(4, Conf);
	OutRecord.bEstateConfirmed = Conf != 0;
	Stmt.GetColumnValueByIndex(5, OutRecord.DeathCount);
	Stmt.GetColumnValueByIndex(6, OutRecord.Stats.Strength);
	Stmt.GetColumnValueByIndex(7, OutRecord.Stats.Intelligence);
	Stmt.GetColumnValueByIndex(8, OutRecord.Stats.Charm);
	Stmt.GetColumnValueByIndex(9, OutRecord.Stats.Luck);
	Stmt.GetColumnValueByIndex(10, OutRecord.Stats.Dexterity);
	Stmt.GetColumnValueByIndex(11, OutRecord.Stats.Endurance);
	return true;
}

bool UCountyDurableStore::SaveMotelRoom(const FCountyMotelRoomRecord& Room)
{
	if (!bOpen || !Database.IsValid()) return false;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("INSERT OR REPLACE INTO motel_rooms (room_number, theme, occupied, dirty, luggage_pending, nightly_rate_cents) "
		     "VALUES ($num, $theme, $occ, $dirty, $lug, $rate);"));
	if (!Stmt.IsValid()) return false;
	Stmt.SetBindingValueByName(TEXT("$num"), Room.RoomNumber);
	Stmt.SetBindingValueByName(TEXT("$theme"), Room.Theme);
	Stmt.SetBindingValueByName(TEXT("$occ"), Room.bOccupied ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$dirty"), Room.bDirty ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$lug"), Room.bLuggagePending ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$rate"), Room.NightlyRateCents);
	return Stmt.Execute();
}

TArray<FCountyMotelRoomRecord> UCountyDurableStore::LoadMotelRooms() const
{
	TArray<FCountyMotelRoomRecord> Out;
	if (!bOpen || !Database.IsValid()) return Out;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("SELECT room_number, theme, occupied, dirty, luggage_pending, nightly_rate_cents "
		     "FROM motel_rooms ORDER BY room_number ASC;"));
	if (!Stmt.IsValid()) return Out;
	while (Stmt.Step() == ESQLitePreparedStatementStepResult::Row)
	{
		FCountyMotelRoomRecord R;
		int32 Occ = 0, Dirty = 0, Lug = 0;
		Stmt.GetColumnValueByIndex(0, R.RoomNumber);
		Stmt.GetColumnValueByIndex(1, R.Theme);
		Stmt.GetColumnValueByIndex(2, Occ);
		Stmt.GetColumnValueByIndex(3, Dirty);
		Stmt.GetColumnValueByIndex(4, Lug);
		Stmt.GetColumnValueByIndex(5, R.NightlyRateCents);
		R.bOccupied = Occ != 0;
		R.bDirty = Dirty != 0;
		R.bLuggagePending = Lug != 0;
		Out.Add(R);
	}
	return Out;
}

bool UCountyDurableStore::SaveRestaurantTable(const FCountyRestaurantTableDBRecord& Table)
{
	if (!bOpen || !Database.IsValid()) return false;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("INSERT OR REPLACE INTO restaurant_tables "
		     "(table_number, menu_tier, occupied, order_taken, food_ready, dirty, price_cents) "
		     "VALUES ($num, $tier, $occ, $ord, $rdy, $dirty, $price);"));
	if (!Stmt.IsValid()) return false;
	Stmt.SetBindingValueByName(TEXT("$num"), Table.TableNumber);
	Stmt.SetBindingValueByName(TEXT("$tier"), Table.MenuTier);
	Stmt.SetBindingValueByName(TEXT("$occ"), Table.bOccupied ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$ord"), Table.bOrderTaken ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$rdy"), Table.bFoodReady ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$dirty"), Table.bDirty ? 1 : 0);
	Stmt.SetBindingValueByName(TEXT("$price"), Table.PriceCents);
	return Stmt.Execute();
}

TArray<FCountyRestaurantTableDBRecord> UCountyDurableStore::LoadRestaurantTables() const
{
	TArray<FCountyRestaurantTableDBRecord> Out;
	if (!bOpen || !Database.IsValid()) return Out;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("SELECT table_number, menu_tier, occupied, order_taken, food_ready, dirty, price_cents "
		     "FROM restaurant_tables ORDER BY table_number ASC;"));
	if (!Stmt.IsValid()) return Out;
	while (Stmt.Step() == ESQLitePreparedStatementStepResult::Row)
	{
		FCountyRestaurantTableDBRecord T;
		int32 Occ = 0, Ord = 0, Rdy = 0, Dirty = 0;
		Stmt.GetColumnValueByIndex(0, T.TableNumber);
		Stmt.GetColumnValueByIndex(1, T.MenuTier);
		Stmt.GetColumnValueByIndex(2, Occ);
		Stmt.GetColumnValueByIndex(3, Ord);
		Stmt.GetColumnValueByIndex(4, Rdy);
		Stmt.GetColumnValueByIndex(5, Dirty);
		Stmt.GetColumnValueByIndex(6, T.PriceCents);
		T.bOccupied = Occ != 0;
		T.bOrderTaken = Ord != 0;
		T.bFoodReady = Rdy != 0;
		T.bDirty = Dirty != 0;
		Out.Add(T);
	}
	return Out;
}

bool UCountyDurableStore::SetKeyValue(const FString& Key, const FString& Value)
{
	if (!bOpen || !Database.IsValid() || Key.IsEmpty()) return false;
	++CurrentRevision;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(
		TEXT("INSERT OR REPLACE INTO kv_store (k, v, revision) VALUES ($k, $v, $rev);"));
	if (!Stmt.IsValid()) return false;
	Stmt.SetBindingValueByName(TEXT("$k"), Key);
	Stmt.SetBindingValueByName(TEXT("$v"), Value);
	Stmt.SetBindingValueByName(TEXT("$rev"), CurrentRevision);
	return Stmt.Execute();
}

FString UCountyDurableStore::GetKeyValue(const FString& Key, const FString& DefaultValue) const
{
	if (!bOpen || !Database.IsValid() || Key.IsEmpty()) return DefaultValue;
	FSQLitePreparedStatement Stmt = Database->PrepareStatement(TEXT("SELECT v FROM kv_store WHERE k = $k;"));
	if (!Stmt.IsValid()) return DefaultValue;
	Stmt.SetBindingValueByName(TEXT("$k"), Key);
	if (Stmt.Step() != ESQLitePreparedStatementStepResult::Row) return DefaultValue;
	FString Val;
	Stmt.GetColumnValueByIndex(0, Val);
	return Val;
}
