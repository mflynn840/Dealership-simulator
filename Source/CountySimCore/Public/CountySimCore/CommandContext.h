// Authenticated server command context for the authoritative command path
// (A005). Pure C++20; no UObject or engine dependencies (ADR-0002). The
// Unreal adapter layer resolves a caller actor into an ActorCommandContext
// and hands validated commands to domain services through this contract.
#pragma once

#include "CountySimCore/RuntimeContracts.h"
#include "CountySimCore/Types.h"

#include <cstdint>
#include <string>

namespace county::sim {

// Why an authenticated command was refused before any domain rule ran.
// Mirrors the CORE_ARCHITECTURE §4 failure taxonomy at envelope level.
enum class CommandContextError : std::uint8_t {
    None,
    NotAuthoritative,     // command arrived where the world lacks server authority
    UnauthenticatedActor, // caller identity could not be resolved from server context
    InvalidCommandId,     // command id was nil or not a canonical UUID
    IdempotencyConflict,  // same command id reused with a different payload
};

// Server-side identity of one connected player, resolved from the
// authenticated connection context (PlayerState chain), never from a
// caller-supplied id string (CORE_ARCHITECTURE §4: "Network transport
// establishes actor identity").
struct AuthenticatedActor {
    EntityId actor_id;      // stable identity for this connection/session
    EntityId session_id;    // per-connection session; changes on reconnect
    std::string display_name; // untrusted client claim; never an authority key
};

// Validated command envelope handed to a domain service. The actor fields
// are filled by the server from AuthenticatedActor; a command struct never
// carries a caller-chosen player or wallet identity.
struct AuthenticatedCommand {
    EntityId command_id;    // client-supplied UUID, validated non-nil
    EntityId actor_id;      // resolved from authenticated server context
    EntityId session_id;    // session the command arrived on
    std::string verb;       // domain verb, e.g. "Transfer", "ClaimParcel"
    std::uint16_t schema_version = 1;
};

// Resolves an authenticated actor for a server-side command caller. The
// Unreal bridge implements this over APlayerState; tests and the pure
// domain provide deterministic fakes. Implementations must never derive
// identity from client-supplied strings.
class IAuthenticatedActorResolver {
public:
    virtual ~IAuthenticatedActorResolver() = default;
    // Returns the authenticated context for the caller, or nullopt when the
    // caller cannot be authenticated from server-side state.
    [[nodiscard]] virtual std::optional<AuthenticatedActor> resolve(
        const void* caller_context) const = 0;
};

// Validates and stamps command envelopes before a domain service touches
// state. Validation is pure: no world, clock, or IO access, so it is fully
// unit-testable and reusable by every authoritative system (A005.23).
class COUNTYSIMCORE_API CommandContextValidator {
public:
    // Checks the envelope shape: non-nil command id, non-nil actor and
    // session ids, non-empty verb, and a supported schema version.
    [[nodiscard]] static CommandContextError validate(const AuthenticatedCommand& command) noexcept;

    // Stamps a raw command id from a client string into an envelope. Returns
    // false when the id is nil or not a canonical UUID (A006 replaces
    // payload-derived ids with receipt-backed client UUIDs).
    [[nodiscard]] static bool stamp_command_id(AuthenticatedCommand& command, EntityId command_id) noexcept;

    // Binds an authenticated actor onto an envelope, replacing any
    // caller-supplied identity fields. Returns false when the actor context
    // is incomplete (nil actor or session id).
    [[nodiscard]] static bool bind_actor(AuthenticatedCommand& command, const AuthenticatedActor& actor) noexcept;

    // Deterministic personal-wallet id derived from the authenticated actor
    // identity so repeated logins converge on the same wallet without a
    // lookup table. Mirrors the existing subsystem derivation (XOR 0xA5 with
    // UUID v4 nibble repair) so migrated services keep wallet continuity.
    [[nodiscard]] static EntityId personal_wallet_id(const EntityId& actor_id) noexcept;
};

} // namespace county::sim