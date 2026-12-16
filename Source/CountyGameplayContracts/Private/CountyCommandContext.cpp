// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement.

#include "CountyGameplayContracts/CountyCommandContext.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

void ACountyAuthenticatedPlayerState::SetAuthenticatedIdentity(const FString& InAccountId, const FString& InSessionId)
{
	// Server-only assignment at login (GameMode PostLogin or an auth
	// adapter). Client replicas receive these values through normal
	// replication; they are never set from client input.
	AccountId = InAccountId;
	SessionId = InSessionId;
}

county::sim::AuthenticatedActor ACountyAuthenticatedPlayerState::ToAuthenticatedActor() const
{
	county::sim::AuthenticatedActor Actor;
	if (const auto ParsedAccount = county::sim::EntityId::parse(TCHAR_TO_UTF8(*AccountId)))
	{
		Actor.actor_id = *ParsedAccount;
	}
	if (const auto ParsedSession = county::sim::EntityId::parse(TCHAR_TO_UTF8(*SessionId)))
	{
		Actor.session_id = *ParsedSession;
	}
	Actor.display_name = std::string(TCHAR_TO_UTF8(*DisplayName));
	return Actor;
}

bool UCountyCommandContext::HasServerAuthority(const UWorld* World)
{
	// A world mutates only where the world itself is authoritative:
	// standalone/listen-server game worlds and dedicated servers. Client-only
	// worlds read projections and route intents through Server RPCs.
	return World && World->IsGameWorld() && World->GetNetMode() != ENetMode::NM_Client;
}

std::optional<county::sim::AuthenticatedActor> UCountyCommandContext::ResolveAuthenticatedActor(const AActor* Caller)
{
	// Identity comes from the authenticated server context, never from a
	// caller-supplied id string (CORE_ARCHITECTURE §4: "Network transport
	// establishes actor identity"). Walk the Owner chain to the actor that
	// owns the connection, then require a PlayerState carrying a
	// server-assigned identity. AI/pawn callers without a controller chain
	// are unauthenticated for player commands.
	if (!Caller)
	{
		return std::nullopt;
	}

	const AActor* IdentitySource = Caller;
	while (const AActor* Owner = IdentitySource->GetOwner())
	{
		IdentitySource = Owner;
	}

	// The connection owner is the PlayerController; its PlayerState carries
	// the server-assigned identity and survives Pawn replacement/respawn.
	const APlayerController* Controller = Cast<APlayerController>(IdentitySource);
	const APlayerState* PlayerState = Controller ? Controller->PlayerState : nullptr;
	if (!PlayerState)
	{
		return std::nullopt;
	}

	const auto* CountyState = PlayerState->GetClass()->IsChildOf(ACountyAuthenticatedPlayerState::StaticClass())
		? static_cast<const ACountyAuthenticatedPlayerState*>(PlayerState)
		: nullptr;
	if (!CountyState || !CountyState->HasAuthenticatedIdentity())
	{
		return std::nullopt;
	}

	const auto Actor = CountyState->ToAuthenticatedActor();
	if (Actor.actor_id.is_nil() || Actor.session_id.is_nil())
	{
		return std::nullopt;
	}
	return Actor;
}

county::sim::CommandContextError UCountyCommandContext::MakeCommand(
	const AActor* Caller,
	const FString& CommandIdText,
	const FString& Verb,
	county::sim::AuthenticatedCommand& OutCommand,
	county::sim::CommandContextError& OutError)
{
	OutCommand = county::sim::AuthenticatedCommand{};
	OutCommand.verb = std::string(TCHAR_TO_UTF8(*Verb));

	const auto Actor = ResolveAuthenticatedActor(Caller);
	if (!Actor)
	{
		OutError = county::sim::CommandContextError::UnauthenticatedActor;
		return OutError;
	}

	const auto CommandId = ParseEntityId(CommandIdText);
	if (CommandId.is_nil())
	{
		OutError = county::sim::CommandContextError::InvalidCommandId;
		return OutError;
	}

	(void)county::sim::CommandContextValidator::stamp_command_id(OutCommand, CommandId);
	(void)county::sim::CommandContextValidator::bind_actor(OutCommand, *Actor);

	OutError = county::sim::CommandContextValidator::validate(OutCommand);
	return OutError;
}

county::sim::EntityId UCountyCommandContext::ParseEntityId(const FString& Text)
{
	county::sim::EntityId Parsed;
	if (!Text.IsEmpty())
	{
		if (const auto ParsedId = county::sim::EntityId::parse(TCHAR_TO_UTF8(*Text)))
		{
			Parsed = *ParsedId;
		}
	}
	return Parsed;
}

FString UCountyCommandContext::EntityIdToString(const county::sim::EntityId& Id)
{
	return FString(UTF8_TO_TCHAR(Id.to_string().c_str()));
}