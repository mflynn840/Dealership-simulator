#include "CountySimCore/CommandContext.h"

#include <utility>

namespace county::sim {

namespace {
// First schema version understood by every County authoritative service.
constexpr std::uint16_t SupportedSchemaVersion = 1;
} // namespace

CommandContextError CommandContextValidator::validate(const AuthenticatedCommand& command) noexcept {
    if (command.command_id.is_nil()) return CommandContextError::InvalidCommandId;
    if (command.actor_id.is_nil()) return CommandContextError::UnauthenticatedActor;
    if (command.session_id.is_nil()) return CommandContextError::UnauthenticatedActor;
    if (command.verb.empty()) return CommandContextError::InvalidCommandId;
    if (command.schema_version != SupportedSchemaVersion) return CommandContextError::InvalidCommandId;
    return CommandContextError::None;
}

bool CommandContextValidator::stamp_command_id(AuthenticatedCommand& command, EntityId command_id) noexcept {
    if (command_id.is_nil()) return false;
    command.command_id = command_id;
    return true;
}

bool CommandContextValidator::bind_actor(AuthenticatedCommand& command, const AuthenticatedActor& actor) noexcept {
    if (actor.actor_id.is_nil() || actor.session_id.is_nil()) return false;
    // Server-resolved identity replaces whatever the caller supplied; a
    // command never keeps a client-chosen player or session id.
    command.actor_id = actor.actor_id;
    command.session_id = actor.session_id;
    return true;
}

EntityId CommandContextValidator::personal_wallet_id(const EntityId& actor_id) noexcept {
    if (actor_id.is_nil()) return EntityId{};

    // Deterministic wallet id derived from the authenticated actor identity
    // so repeated logins converge on the same wallet without a lookup table.
    // Same derivation the bank subsystems use, kept here so every migrated
    // service shares one tested rule.
    const auto& OwnerBytes = actor_id.bytes();
    EntityId::Bytes WalletBytes{};
    for (std::size_t Index = 0; Index < WalletBytes.size(); ++Index) {
        WalletBytes[Index] = static_cast<std::uint8_t>(OwnerBytes[Index] ^ 0xA5);
    }
    WalletBytes[6] = static_cast<std::uint8_t>((WalletBytes[6] & 0x0f) | 0x70);
    WalletBytes[8] = static_cast<std::uint8_t>((WalletBytes[8] & 0x3f) | 0x80);
    return EntityId(WalletBytes);
}

} // namespace county::sim