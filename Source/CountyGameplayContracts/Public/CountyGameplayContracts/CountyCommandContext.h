// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

// Authenticated server command context (A005). This module owns the Unreal
// bridge between connected actors and the pure CountySimCore command
// contract: server-side identity resolution from the PlayerState chain, a
// server-role guard, and validated command envelopes. Domain services (the
// A004 economy service, construction, future systems) resolve caller
// identity through UCountyCommandContext here instead of accepting
// caller-supplied player/wallet id strings.
//
// Authority rules (CORE_ARCHITECTURE §4/§7, MULTIPLAYER_ARCHITECTURE NET-02/03):
// - Identity comes from the authenticated connection (APlayerState chain),
//   never from a client-supplied id string or display name.
// - Mutations run only where the world has server authority; client-side
//   instances serve cached projections and submit intents via Server RPCs.
// - CountySimCore stays UObject-free (ADR-0002); this bridge translates
//   between reflected Unreal types and county::sim command structs.

#pragma once

#include "CountySimCore/CommandContext.h"
#include "GameFramework/PlayerState.h"
#include "UObject/Object.h"

#include <optional>

#include "CountyCommandContext.generated.h"

class AActor;
class UWorld;

/**
 * Server-side identity of one connected player. Replicated per-player values
 * that survive Pawn replacement/respawn (CORE_ARCHITECTURE §7 PlayerState
 * row). The account id is assigned by the server at login from the
 * authenticated session; clients never choose it. Display name is an
 * untrusted cosmetic claim and is never used as an authority key.
 */
UCLASS(transient, BlueprintType, meta=(ShortName="CountyPS"))
class COUNTYGAMEPLAYCONTRACTS_API ACountyAuthenticatedPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** Stable server-assigned account identity (canonical UUID string). */
	UPROPERTY(BlueprintReadOnly, Category="County|Identity")
	FString AccountId;

	/** Per-connection session id; changes on reconnect (NET-02). */
	UPROPERTY(BlueprintReadOnly, Category="County|Identity")
	FString SessionId;

	/** Untrusted client display claim; never an authority key. */
	UPROPERTY(BlueprintReadOnly, Category="County|Identity")
	FString DisplayName;

	/** Server assigns identity at login; never derived from client input. */
	void SetAuthenticatedIdentity(const FString& InAccountId, const FString& InSessionId);

	/** True when the server has assigned a usable identity to this state. */
	[[nodiscard]] bool HasAuthenticatedIdentity() const
	{
		return !AccountId.IsEmpty() && !SessionId.IsEmpty();
	}

	/** Resolves the pure-domain identity for this player state. */
	[[nodiscard]] county::sim::AuthenticatedActor ToAuthenticatedActor() const;
};

/**
 * Stateless server command context helpers for authoritative systems.
 * All functions are safe to call from any subsystem or component that has
 * resolved a caller actor; they never trust caller-supplied identity.
 */
UCLASS()
class COUNTYGAMEPLAYCONTRACTS_API UCountyCommandContext : public UObject
{
	GENERATED_BODY()

public:
	/** True when this world instance may mutate authoritative state. */
	[[nodiscard]] static bool HasServerAuthority(const UWorld* World);

	/**
	 * Resolves the authenticated actor identity for a command caller from
	 * the server-side PlayerState chain. Returns nullopt when the caller is
	 * null, has no controller/player state, or the player state carries no
	 * server-assigned identity. Never parses client-supplied id strings.
	 */
	[[nodiscard]] static std::optional<county::sim::AuthenticatedActor> ResolveAuthenticatedActor(const AActor* Caller);

	/**
	 * Builds a validated command envelope for a server-side mutation:
	 * resolves identity from the caller, stamps the client command id, and
	 * validates the whole envelope. On success OutCommand carries the
	 * server-resolved actor/session ids; on failure OutError explains the
	 * refusal using the CORE_ARCHITECTURE §4 envelope taxonomy.
	 */
	[[nodiscard]] static county::sim::CommandContextError MakeCommand(
		const AActor* Caller,
		const FString& CommandIdText,
		const FString& Verb,
		county::sim::AuthenticatedCommand& OutCommand,
		county::sim::CommandContextError& OutError);

	/** Parses a canonical UUID string into a domain EntityId; nil on failure. */
	[[nodiscard]] static county::sim::EntityId ParseEntityId(const FString& Text);

	/** Formats a domain EntityId as a canonical UUID string. */
	[[nodiscard]] static FString EntityIdToString(const county::sim::EntityId& Id);
};