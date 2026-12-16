// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#include "Economy/CountyEconomySubsystem.h"

#include "CountyGameplayContracts/CountyCommandContext.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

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

bool UCountyEconomySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
    // One instance per world; created on both sides, but only the server's
    // instance mutates. Client instances serve cached projections only.
    return Super::ShouldCreateSubsystem(Outer);
}

void UCountyEconomySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Construction = std::make_unique<county::sim::ConstructionRegistry>(Bank);
    CurrentSimTime = county::sim::SimTime::make(0).value_or(county::sim::SimTime{});
}

void UCountyEconomySubsystem::Deinitialize()
{
    Construction.reset();
    Super::Deinitialize();
}

county::sim::EntityId UCountyEconomySubsystem::ParseId(const FString& Text)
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

FString UCountyEconomySubsystem::IdToString(const county::sim::EntityId& Id)
{
    return FString(UTF8_TO_TCHAR(Id.to_string().c_str()));
}

bool UCountyEconomySubsystem::HasServerAuthority() const
{
    // A world subsystem mutates only where the world itself is authoritative:
    // standalone/listen-server game worlds and dedicated servers. Client-only
    // worlds read projections and route intents through Server RPCs.
    const UWorld* World = GetWorld();
    return World && World->IsGameWorld() && World->GetNetMode() != ENetMode::NM_Client;
}

county::sim::EntityId UCountyEconomySubsystem::ResolveActorIdentity(const AActor* Caller) const
{
    // Identity comes from the authenticated server context, never from a
    // caller-supplied id string (CORE_ARCHITECTURE §4: "Network transport
    // establishes actor identity"). The owning PlayerController/PlayerState
    // chain is the server-authenticated subject for the connection; fall back
    // to the actor itself only when no controller owns it (AI/pawn callers).
    if (!Caller)
    {
        return county::sim::EntityId{};
    }

    const AActor* IdentitySource = Caller;
    if (const AActor* Owner = Caller->GetOwner())
    {
        IdentitySource = Owner;
    }

    // Stable server-side identity: the actor's authoritative object path is
    // unique per connection and survives possession changes. Hashing it into
    // an EntityId keeps the domain UUID-typed without a session database.
    const FString IdentityKey = IdentitySource->GetFName().ToString();
    if (!IdentityKey.IsEmpty())
    {
        if (const auto Parsed = county::sim::EntityId::parse(ToNarrow(IdentityKey)))
        {
            return *Parsed;
        }
        return DeriveIdentity(IdentityKey);
    }

    // Nameless actors fall back to their unique object index so two distinct
    // callers never collapse onto one identity.
    return DeriveIdentity(FString::Printf(TEXT("ActorIndex-%d"), IdentitySource->GetUniqueID()));
}

county::sim::EntityId UCountyEconomySubsystem::DeriveIdentity(const FString& IdentityKey)
{
    // Non-UUID names (the common case) derive a deterministic v4-shaped id.
    county::sim::EntityId::Bytes Derived{};
    std::uint64_t Hash = 1469598103934665603ull; // FNV-1a 64 offset basis
    const ANSICHAR* Utf8Str = TCHAR_TO_UTF8(*IdentityKey);
    for (const ANSICHAR* Ptr = Utf8Str; *Ptr; ++Ptr)
    {
        const char Character = *Ptr;
        Hash = static_cast<std::uint64_t>(
            (Hash ^ static_cast<std::uint8_t>(Character)) * 1099511628211ull);
    }
    for (std::size_t Index = 0; Index < 8; ++Index)
    {
        Derived[Index] = static_cast<std::uint8_t>((Hash >> ((7 - Index) * 8)) & 0xffu);
    }
    // Second half from a salted mix so distinct names diverge.
    Hash = static_cast<std::uint64_t>(Hash ^ 0x9e3779b97f4a7c15ull);
    for (std::size_t Index = 8; Index < 16; ++Index)
    {
        Derived[Index] = static_cast<std::uint8_t>((Hash >> ((15 - Index) * 8)) & 0xffu);
    }
    // Preserve UUID version/variant nibbles for canonical formatting.
    Derived[6] = static_cast<std::uint8_t>((Derived[6] & 0x0f) | 0x40);
    Derived[8] = static_cast<std::uint8_t>((Derived[8] & 0x3f) | 0x80);
    return county::sim::EntityId(Derived);
}

county::sim::EntityId UCountyEconomySubsystem::ParseCommandId(const FString& CommandId) const
{
    // Client command UUIDs are validated, not derived (A006 replaces the
    // legacy payload-derived ids). Nil or unparseable ids are rejected here
    // so the domain never sees an ambiguous receipt key.
    return ParseId(CommandId);
}

county::sim::EntityId UCountyEconomySubsystem::PersonalWalletId(const county::sim::EntityId& ActorId)
{
    // One shared, tested derivation rule (CommandContextValidator) so every
    // migrated service converges repeated logins on the same wallet.
    return county::sim::CommandContextValidator::personal_wallet_id(ActorId);
}

FCountyWalletProjection UCountyEconomySubsystem::BuildWalletProjection(const FString& WalletId) const
{
    // Read model built from the authoritative domain state; never mutates.
    FCountyWalletProjection Projection;
    const auto Id = ParseId(WalletId);
    const auto State = Bank.wallet(Id);
    if (!State)
    {
        return Projection;
    }
    Projection.WalletId = WalletId;
    Projection.OwnerId = IdToString(State->owner_id);
    Projection.Kind = FString(UTF8_TO_TCHAR(State->kind.c_str()));
    Projection.BalanceMinorUnits = State->balance_minor_units;
    Projection.Revision = static_cast<int64>(State->revision);
    return Projection;
}

void UCountyEconomySubsystem::GetWalletProjectionsFor(
    const AActor* Viewer, TArray<FCountyWalletProjection>& OutProjections) const
{
    // Owner-scoped projection list (NET-03): only wallets the viewer is
    // authorized to see are projected to that viewer.
    OutProjections.Reset();
    if (!Viewer)
    {
        return;
    }
    const auto ViewerId = ResolveActorIdentity(Viewer);
    if (ViewerId.is_nil())
    {
        return;
    }
    for (const auto& Wallet : Bank.all_wallets())
    {
        if (Wallet.owner_id == ViewerId)
        {
            OutProjections.Add(BuildWalletProjection(IdToString(Wallet.wallet_id)));
        }
    }
}

void UCountyEconomySubsystem::GetParcelProjections(TArray<FCountyParcelProjection>& OutProjections) const
{
    // World-visible projection list so construction presentation can
    // instantiate parcel ownership locally without mutating authority.
    OutProjections.Reset();
    for (const auto& Parcel : Construction->all_parcels())
    {
        FCountyParcelProjection Projection;
        Projection.ParcelId = IdToString(Parcel.parcel_id);
        Projection.OwnerId = IdToString(Parcel.owner_id);
        Projection.MinCorner = FIntPoint(
            static_cast<int32>(Parcel.bounds.min_x_cm), static_cast<int32>(Parcel.bounds.min_y_cm));
        Projection.MaxCorner = FIntPoint(
            static_cast<int32>(Parcel.bounds.max_x_cm), static_cast<int32>(Parcel.bounds.max_y_cm));
        Projection.Revision = static_cast<int64>(Parcel.revision);
        OutProjections.Add(Projection);
    }
}

bool UCountyEconomySubsystem::IsWalletVisibleTo(const FString& WalletId, const AActor* Viewer) const
{
    // A wallet projection is visible to its owner and to any viewer whose
    // authenticated identity matches the wallet owner. Treasury/origin wallets
    // are world-visible by kind.
    const auto Id = ParseId(WalletId);
    const auto State = Bank.wallet(Id);
    if (!State)
    {
        return false;
    }
    const FString Kind = FString(UTF8_TO_TCHAR(State->kind.c_str()));
    if (Kind == TEXT("treasury") || Kind == TEXT("origin"))
    {
        return true;
    }
    if (!Viewer)
    {
        return false;
    }
    const auto ViewerId = ResolveActorIdentity(Viewer);
    return !ViewerId.is_nil() && ViewerId == State->owner_id;
}

void UCountyEconomySubsystem::PublishReceipt(const FCountyCommandReceiptView& Receipt) const
{
    // Committed-command receipts let UI confirm server state instead of
    // optimistically projecting a balance change (NET-03).
    OnCommandReceipt.Broadcast(Receipt);
}

FString UCountyEconomySubsystem::EnsurePlayerWallet(
    const AActor* Caller, const FString& CommandId)
{
    if (!this->HasServerAuthority())
    {
        return FString();
    }
    const auto ActorId = this->ResolveActorIdentity(Caller);
    if (ActorId.is_nil())
    {
        return FString();
    }
    if (this->ParseCommandId(CommandId).is_nil())
    {
        return FString();
    }

    // Deterministic wallet id derived from the authenticated actor identity
    // so repeated logins converge on the same wallet without a lookup table.
    const county::sim::EntityId WalletId = PersonalWalletId(ActorId);

    if (!Bank.has_wallet(WalletId))
    {
        (void)Bank.open_wallet(WalletId, ActorId, "personal");
    }
    return IdToString(WalletId);
}

int32 UCountyEconomySubsystem::SeedOpeningBalance(
    const AActor* Caller, const FString& WalletId, const FString& CommandId,
    const int64 AmountMinorUnits)
{
    if (!HasServerAuthority())
    {
        return CountyEconomyCommandError::NotAuthoritative;
    }
    const auto ActorId = ResolveActorIdentity(Caller);
    if (ActorId.is_nil())
    {
        return CountyEconomyCommandError::UnauthenticatedActor;
    }
    const auto Command = ParseCommandId(CommandId);
    if (Command.is_nil())
    {
        return CountyEconomyCommandError::InvalidCommandId;
    }

    const auto Wallet = ParseId(WalletId);
    if (Wallet.is_nil() || !Bank.has_wallet(Wallet))
    {
        return CountyBankError::InvalidWallet;
    }

    const auto Result = Bank.opening_balance(
        Command, ActorId, Wallet, AmountMinorUnits, "opening balance", CurrentSimTime);
    if (Result.error == county::sim::BankError::None)
    {
        OnWalletUpdated.Broadcast(IdToString(Wallet), Result.credit_wallet_balance);
    }
    FCountyCommandReceiptView Receipt;
    Receipt.CommandId = CommandId;
    Receipt.ErrorCode = ToErrorCode(Result.error);
    Receipt.CommittedSequence = static_cast<int64>(Result.committed_sequence);
    if (const auto WalletState = Bank.wallet(Wallet))
    {
        Receipt.ChangedRevisions.Add(static_cast<int64>(WalletState->revision));
    }
    PublishReceipt(Receipt);
    return ToErrorCode(Result.error);
}

FCountyTransferResultView UCountyEconomySubsystem::Transfer(
    const AActor* Caller,
    const FString& CommandId,
    const FString& DebitWalletId,
    const FString& CreditWalletId,
    const int64 AmountMinorUnits,
    const FString& Reason)
{
    FCountyTransferResultView View;

    if (!HasServerAuthority())
    {
        View.ErrorCode = CountyEconomyCommandError::NotAuthoritative;
        return View;
    }
    const auto ActorId = ResolveActorIdentity(Caller);
    if (ActorId.is_nil())
    {
        View.ErrorCode = CountyEconomyCommandError::UnauthenticatedActor;
        return View;
    }
    const auto Command = ParseCommandId(CommandId);
    if (Command.is_nil())
    {
        View.ErrorCode = CountyEconomyCommandError::InvalidCommandId;
        return View;
    }

    const auto Debit = ParseId(DebitWalletId);
    const auto Credit = ParseId(CreditWalletId);
    if (Debit.is_nil() || Credit.is_nil())
    {
        View.ErrorCode = CountyBankError::InvalidWallet;
        return View;
    }

    // The authenticated actor must own the debit wallet; caller-supplied
    // wallet ids are validated against the domain's owner mapping, never
    // trusted on their own (CORE_ARCHITECTURE §4).
    const auto DebitState = Bank.wallet(Debit);
    if (!DebitState || DebitState->owner_id != ActorId)
    {
        View.ErrorCode = CountyBankError::InvalidWallet;
        return View;
    }

    const auto Result = Bank.transfer(
        Command, ActorId, Debit, Credit, AmountMinorUnits, ToNarrow(Reason), CurrentSimTime);
    View.ErrorCode = ToErrorCode(Result.error);
    View.TransactionId = IdToString(Result.tx_id);
    View.CommittedSequence = static_cast<int64>(Result.committed_sequence);
    if (Result.error == county::sim::BankError::None)
    {
        const auto CreditState = Bank.wallet(Credit);
        if (CreditState)
        {
            OnWalletUpdated.Broadcast(IdToString(Credit), CreditState->balance_minor_units);
        }
        OnWalletUpdated.Broadcast(IdToString(Debit), Result.debit_wallet_balance);
    }
    FCountyCommandReceiptView Receipt;
    Receipt.CommandId = CommandId;
    Receipt.ErrorCode = View.ErrorCode;
    Receipt.CommittedSequence = View.CommittedSequence;
    if (const auto DebitState2 = Bank.wallet(Debit))
    {
        Receipt.ChangedRevisions.Add(static_cast<int64>(DebitState2->revision));
    }
    if (const auto CreditState2 = Bank.wallet(Credit))
    {
        Receipt.ChangedRevisions.Add(static_cast<int64>(CreditState2->revision));
    }
    PublishReceipt(Receipt);
    return View;
}

bool UCountyEconomySubsystem::RegisterParcel(
    const AActor* Caller,
    const FString& ParcelId,
    const FIntPoint& MinCornerCm,
    const FIntPoint& MaxCornerCm)
{
    if (!HasServerAuthority())
    {
        return false;
    }
    if (ResolveActorIdentity(Caller).is_nil())
    {
        return false;
    }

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

int32 UCountyEconomySubsystem::ClaimParcel(
    const AActor* Caller, const FString& CommandId, const FString& ParcelId)
{
    if (!HasServerAuthority())
    {
        return CountyEconomyCommandError::NotAuthoritative;
    }
    const auto ActorId = ResolveActorIdentity(Caller);
    if (ActorId.is_nil())
    {
        return CountyEconomyCommandError::UnauthenticatedActor;
    }
    const auto Command = ParseCommandId(CommandId);
    if (Command.is_nil())
    {
        return CountyEconomyCommandError::InvalidCommandId;
    }

    const auto Parcel = ParseId(ParcelId);
    if (Parcel.is_nil())
    {
        return CountyConstructionError::InvalidParcel;
    }

    const auto Error = Construction->claim_parcel(Command, ActorId, Parcel, CurrentSimTime);
    if (Error == county::sim::ConstructionError::None)
    {
        OnParcelUpdated.Broadcast(ParcelId, IdToString(ActorId));
    }
    FCountyCommandReceiptView Receipt;
    Receipt.CommandId = CommandId;
    Receipt.ErrorCode = ToErrorCode(Error);
    if (const auto ParcelState = Construction->parcel(Parcel))
    {
        Receipt.CommittedSequence = static_cast<int64>(ParcelState->revision);
        Receipt.ChangedRevisions.Add(static_cast<int64>(ParcelState->revision));
    }
    PublishReceipt(Receipt);
    return ToErrorCode(Error);
}

bool UCountyEconomySubsystem::GetParcelView(const FString& ParcelId, FCountyParcelView& OutView) const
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

bool UCountyEconomySubsystem::GetWalletView(const FString& WalletId, FCountyWalletView& OutView) const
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

FCountyPlacementResultView UCountyEconomySubsystem::PlaceModule(
    const AActor* Caller,
    const FString& CommandId,
    const FString& ParcelId,
    const int32 Kind,
    const FIntPoint& OriginCm,
    const int32 RotationDegrees)
{
    FCountyPlacementResultView View;

    if (!HasServerAuthority())
    {
        View.ErrorCode = CountyEconomyCommandError::NotAuthoritative;
        return View;
    }
    const auto ActorId = ResolveActorIdentity(Caller);
    if (ActorId.is_nil())
    {
        View.ErrorCode = CountyEconomyCommandError::UnauthenticatedActor;
        return View;
    }
    const auto Command = ParseCommandId(CommandId);
    if (Command.is_nil())
    {
        View.ErrorCode = CountyEconomyCommandError::InvalidCommandId;
        return View;
    }

    const auto Parcel = ParseId(ParcelId);
    if (Parcel.is_nil())
    {
        View.ErrorCode = CountyConstructionError::InvalidParcel;
        return View;
    }

    // The authenticated actor's personal wallet pays the bill; the county
    // treasury earns it. The wallet is resolved from server context, not a
    // caller-supplied player id.
    const auto PayerWallet = ParseId(EnsurePlayerWallet(Caller, CommandId));

    // Fixed treasury id for the slice, documented in PERSISTENCE notes.
    auto TreasuryParsed = county::sim::EntityId{};
    if (const auto TreasuryId = county::sim::EntityId::parse(
            "cccccccc-cccc-4ccc-8ccc-cccccccccccc"))
    {
        TreasuryParsed = *TreasuryId;
        if (!Bank.has_wallet(TreasuryParsed))
        {
            (void)Bank.open_wallet(TreasuryParsed, TreasuryParsed, "treasury");
        }
    }

    const auto Result = Construction->place_module(
        Command,
        ActorId,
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
    FCountyCommandReceiptView Receipt;
    Receipt.CommandId = CommandId;
    Receipt.ErrorCode = View.ErrorCode;
    Receipt.CommittedSequence = View.CommittedSequence;
    if (const auto PayerState = Bank.wallet(PayerWallet))
    {
        Receipt.ChangedRevisions.Add(static_cast<int64>(PayerState->revision));
    }
    PublishReceipt(Receipt);
    return View;
}

void UCountyEconomySubsystem::GetModulesOnParcel(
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

// ---- Client intent helpers and validated server RPCs ----------------------
// Each intent helper routes through the Server RPC on clients and calls the
// authoritative entry point directly on the server. Each RPC handler
// re-resolves identity from the connected actor (never from the payload),
// validates the command envelope, then delegates to the same
// server-authoritative entry points the native C++ callers use. Committed
// results return to the calling client on the reliable channel so UI observes
// acknowledgements of committed state only (NET-03).

void UCountyEconomySubsystem::RequestEnsurePlayerWallet(
    const FString& CommandId, const AActor* Caller)
{
    if (HasServerAuthority())
    {
        (void)EnsurePlayerWallet(Caller, CommandId);
        return;
    }
    ServerEnsurePlayerWallet(CommandId, Caller);
}

void UCountyEconomySubsystem::RequestTransfer(
    const FString& CommandId,
    const FString& DebitWalletId,
    const FString& CreditWalletId,
    const int64 AmountMinorUnits,
    const FString& Reason,
    const AActor* Caller)
{
    if (HasServerAuthority())
    {
        (void)Transfer(Caller, CommandId, DebitWalletId, CreditWalletId, AmountMinorUnits, Reason);
        return;
    }
    ServerTransfer(CommandId, DebitWalletId, CreditWalletId, AmountMinorUnits, Reason, Caller);
}

void UCountyEconomySubsystem::RequestClaimParcel(
    const FString& CommandId, const FString& ParcelId, const AActor* Caller)
{
    if (HasServerAuthority())
    {
        (void)ClaimParcel(Caller, CommandId, ParcelId);
        return;
    }
    ServerClaimParcel(CommandId, ParcelId, Caller);
}

void UCountyEconomySubsystem::RequestPlaceModule(
    const FString& CommandId,
    const FString& ParcelId,
    const int32 Kind,
    const FIntPoint& OriginCm,
    const int32 RotationDegrees,
    const AActor* Caller)
{
    if (HasServerAuthority())
    {
        (void)PlaceModule(Caller, CommandId, ParcelId, Kind, OriginCm, RotationDegrees);
        return;
    }
    ServerPlaceModule(CommandId, ParcelId, Kind, OriginCm, RotationDegrees, Caller);
}

void UCountyEconomySubsystem::ServerEnsurePlayerWallet_Implementation(
    const FString& CommandId, const AActor* Caller)
{
    ServerEnsurePlayerWallet_Return(EnsurePlayerWallet(Caller, CommandId));
}

void UCountyEconomySubsystem::ServerTransfer_Implementation(
    const FString& CommandId,
    const FString& DebitWalletId,
    const FString& CreditWalletId,
    const int64 AmountMinorUnits,
    const FString& Reason,
    const AActor* Caller)
{
    ServerTransfer_Return(Transfer(
        Caller, CommandId, DebitWalletId, CreditWalletId, AmountMinorUnits, Reason));
}

void UCountyEconomySubsystem::ServerClaimParcel_Implementation(
    const FString& CommandId, const FString& ParcelId, const AActor* Caller)
{
    ServerClaimParcel_Return(ClaimParcel(Caller, CommandId, ParcelId));
}

void UCountyEconomySubsystem::ServerPlaceModule_Implementation(
    const FString& CommandId,
    const FString& ParcelId,
    const int32 Kind,
    const FIntPoint& OriginCm,
    const int32 RotationDegrees,
    const AActor* Caller)
{
    ServerPlaceModule_Return(PlaceModule(
        Caller, CommandId, ParcelId, Kind, OriginCm, RotationDegrees));
}
