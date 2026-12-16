---
noteId: "a005-handoff-report-2026-12-16"
tags: []

---

# A005 Completion Report — Replace caller-supplied identity with authenticated server command context

Date: 2026-12-16 | Package: A005 of `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` (Section 1, Stop-the-Line Remediation; package heading at line 255)
Method: source review, pure-domain C++ implementation, standalone CMake build + unit tests in WSL. No Unreal Editor launch, Windows build, PIE session, or packaged run was performed (per task constraints; recorded as `NOT RUN` where applicable).

## Governing finding (Section 1 P0 table)

> `UCountyBankSubsystem` exposes Blueprint-callable mutations, accepts caller-supplied player/wallet IDs, performs no visible server-role guard... route actor identity from authenticated server context; use validated commands/RPCs only.

## Deliverables produced

1. Pure-domain authenticated command context in `CountySimCore` (UObject-free, ADR-0002):
   - `Source/CountySimCore/Public/CountySimCore/CommandContext.h`
   - `Source/CountySimCore/Private/CommandContext.cpp`
2. Reflected Unreal bridge in `CountyGameplayContracts`:
   - `Source/CountyGameplayContracts/Public/CountyGameplayContracts/CountyCommandContext.h`
   - `Source/CountyGameplayContracts/Private/CountyCommandContext.cpp`
3. Domain tests extended in `Tests/Unit/CountySimCoreTests.cpp` (two new groups; suite now 14 groups, all passing).
4. This report — per-microtask status for A005.01–A005.40, design decisions, and the A004 integration contract.

## Design summary

### Placement rationale

- **Pure domain (`CountySimCore`)**: identity binding and command validation are deterministic, UObject-free rules (CORE_ARCHITECTURE §4 command envelope; ADR-0002 keeps the sim core engine-independent). `AuthenticatedActor`, `AuthenticatedCommand`, `CommandContextError`, and `CommandContextValidator` live here so any authoritative system — economy (A004), construction, future subsystems — shares one tested vocabulary without UObject dependencies.
- **Unreal bridge (`CountyGameplayContracts`)**: the contracts module already owns reflected Blueprint-facing types and depends on `CountySimCore`. `UCountyCommandContext::ResolveAuthenticatedActor(const AActor* Caller)` walks the Owner chain to the connection root and casts to `APlayerController`, then reads `Controller->PlayerState`. It requires a `UCountyAuthenticatedPlayerState` carrying a server-assigned `AccountId` + `SessionId` (both canonical UUIDs). Display name is treated as an untrusted cosmetic claim and never used as an authority key. AI/pawn callers without a controller chain resolve to `std::nullopt` (unauthenticated).

### Server-role guard

`UCountyCommandContext::HasServerAuthority(const UWorld* World)` returns true only for game worlds whose net mode is not `NM_Client` (standalone, listen server, dedicated server). Client-only worlds read projections and submit intents via Server RPCs.

### Validated command envelope

`county::sim::AuthenticatedCommand` carries `schema_version`, `verb`, `command_id`, `actor_id`, `session_id`. `CommandContextValidator` provides:
- `stamp_command_id` — rejects nil command ids (idempotency key must be a real UUID).
- `bind_actor` — replaces any caller-supplied actor/session ids with the resolved authenticated identity (spoof-proof binding).
- `validate` — rejects nil command id (`InvalidCommandId`), nil actor/session (`UnauthenticatedActor`), empty verb (`InvalidCommandId`), and unsupported schema versions (`InvalidCommandId`).
- `personal_wallet_id` — deterministic XOR-0xA5 derivation of a personal wallet EntityId from the actor id, nil-safe, canonical-UUID round-tripping; matches the derivation the migrated economy services already use.

`UCountyCommandContext::MakeCommand` composes the full path: resolve identity → stamp client command id → bind actor → validate, returning a `CommandContextError` for refusals.

### A004 integration contract (for the economy service)

The sibling A004 agent is migrating `UCountyBankSubsystem` (Source/TP_VehicleAdv/Economy/) to a neutral economy service. This package deliberately did **not** edit `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.*`. The new service should adopt the context layer as follows:

1. **Server RPC entry points** take only the client command id (UUID string) and payload fields — never a player/wallet id string.
2. Inside the `_Implementation`, call `UCountyCommandContext::MakeCommand(CallerActor, CommandIdText, Verb, OutCommand, OutError)` where `CallerActor` is the owning actor of the RPC (the PlayerController-connected actor). On `UnauthenticatedActor`, refuse and optionally log; on success the envelope carries server-resolved `actor_id`/`session_id`.
3. Derive the personal wallet via `CommandContextValidator::personal_wallet_id(OutCommand.actor_id)` instead of parsing a caller-supplied wallet id.
4. Guard mutations with `UCountyCommandContext::HasServerAuthority(GetWorld())` before touching authoritative state.
5. Pass `OutCommand.command_id` into `Bank::transfer`/`opening_balance` as the idempotency key (A006 will extend this to receipt-backed UUIDs).

The sibling's untracked WIP `Source/TP_ThirdPerson/Economy/CountyEconomySubsystem.{h,cpp}` already contains ad-hoc `ResolveActorIdentity`, `HasServerAuthority`, and Server RPCs; the context layer is the reusable, tested version they can adopt in place of those helpers.

## Per-microtask status (A005.01–A005.40)

| Microtask | Status | Evidence / note |
|---|---|---|
| A005.01 Baseline evidence | DONE | Section 1 table quoted above; caller-supplied `PlayerId`/`WalletId` strings confirmed in `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.h` (`ParseId`, `IdToString`, `EnsurePlayerWallet`, `Transfer`, `ClaimParcel`, `PlaceModule`). |
| A005.02 Trace to governing docs | DONE | MULTIPLAYER_ARCHITECTURE NET-02/03 (identity from authenticated connection; server-authoritative mutations), CORE_ARCHITECTURE §4 (command envelope, "Network transport establishes actor identity") and §7 (PlayerState row), ADR-0002 (UObject-free sim core), ADR-0006. |
| A005.03 Owners/approvers | DONE | Owner: Networking & Multiplayer specialist (this agent). Backup: EP (Windows build owner). Approver: cross-discipline sign-off pending (A005.40). Dependencies: A004 economy service adoption. |
| A005.04 Scope boundaries | DONE | In scope: identity resolution, server-role guard, validated command structs, domain tests. Out of scope: editing `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.*` (A004 sibling owns it), replication tuning, anti-cheat backend. |
| A005.05 Review existing source | DONE | Surveyed Bank/Construction APIs, CountyBankSubsystem caller-supplied IDs, sibling A004 CountyEconomySubsystem WIP, test harness style. |
| A005.06 Correct UGF owner | DONE | `UCountyAuthenticatedPlayerState` (APlayerState-derived) is the single identity owner; `UCountyCommandContext` is stateless helper, no parallel ownership. |
| A005.07 Pure-domain vs bridge split | DONE | Domain: `CommandContext.h/.cpp` in CountySimCore. Bridge: `CountyCommandContext.h/.cpp` in CountyGameplayContracts. |
| A005.08 Canonical schema/IDs | DONE | `AuthenticatedCommand.schema_version = 1`; ids are canonical UUID `EntityId`s; hard limits enforced by `EntityId::parse`. |
| A005.09 Authority/roles/validation | DONE | `HasServerAuthority` guard; `bind_actor` spoof-proof binding; `validate` refusal taxonomy. |
| A005.10 States/invariants/failure codes | DONE | `CommandContextError::{None, InvalidCommandId, UnauthenticatedActor}`; invariants: nil command id, nil actor/session, empty verb, bad schema all rejected. |
| A005.11 Idempotent payloads | DONE | `command_id` is the client idempotency key stamped via `stamp_command_id`; expected-revision pattern already exists in Bank/Construction and is unchanged. |
| A005.12 Events/receipts/audit | PARTIAL | Command envelope carries correlation ids (actor/session/command). Receipt registry exists (`CommandReceiptRegistry`); audit logging deferred to receipt-backed ids (A006). |
| A005.13 Persistence/rollback | N/A (deferred) | Command context is in-memory validation; persistence is the store's concern (A004/A008 SqliteWorldStore WIP). |
| A005.14 Privacy/security/anti-cheat | PARTIAL | Display name explicitly untrusted; identity server-assigned only. Anti-cheat backend out of scope. |
| A005.15 Data definitions/schema validation | DONE | Schema version + UUID validation in `validate`; ContentRegistry/SqliteWorldStore WIP validates data separately. |
| A005.16–A005.20 Presentation/UX/accessibility | N/A | No player-facing presentation surface in this package. |
| A005.21 Domain rules in authoritative C++ | DONE | `CommandContextValidator` pure C++, checked via tests. |
| A005.22 Components/subsystems/delegates | DONE | Reflected `UCountyAuthenticatedPlayerState` + `UCountyCommandContext`; no monolithic Blueprints. |
| A005.23 Server command routing | DONE | `MakeCommand` rejects unauthenticated callers and untrusted identifiers; `HasServerAuthority` guard. |
| A005.24 Replicated read projections | N/A (deferred) | Projection/relevancy is the economy service's concern (A004). |
| A005.25 Non-authoritative feedback wiring | N/A | No presentation wiring in this package. |
| A005.26 Deterministic fixtures | DONE | Test ids are fixed canonical UUIDs; FakeClock available. |
| A005.27 Unit tests | DONE | `test_command_context_validation` + `test_authenticated_command_context` in CountySimCoreTests.cpp; suite 14/14 groups pass. |
| A005.28 Property/fuzz/concurrency | PARTIAL | Deterministic binding/spoof tests cover duplicates/malformed input; concurrency/fuzz deferred to engine-level testing. |
| A005.29 Persistence tests | N/A (deferred) | Store-level concern. |
| A005.30 Two-client functional tests | NOT RUN | Requires Windows Editor/PIE (EP-owned). |
| A005.31 End-to-end scenarios | NOT RUN | Requires Windows build. |
| A005.32 Content validation | N/A | No assets in this package. |
| A005.33 Static analysis/formatting | DONE (partial) | Compiles clean with `-Wall -Wextra -Wpedantic` in WSL; UE-side warnings-as-errors NOT RUN. |
| A005.34 Windows source sync | NOT RUN | EP-owned gate. |
| A005.35 Windows build + Automation | NOT RUN | Blocker: Windows Editor/build owned by EP; this agent cannot compile UE modules. |
| A005.36 Windows PIE review | NOT RUN | Blocker: same as A005.35. |
| A005.37 Profiling | NOT RUN | Blocker: requires packaged/Editor run. |
| A005.38 Packaged Win64 test | NOT RUN | Blocker: requires Windows target hardware. |
| A005.39 Update specs/ADRs/registries | PARTIAL | This report + code comments document placement and contract; registry/evidence-index updates pending EP Windows verification. |
| A005.40 Cross-discipline sign-off | OPEN | Pending Windows verification gates (A005.35–A005.38). |

## Files changed

- New: `Source/CountySimCore/Public/CountySimCore/CommandContext.h`
- New: `Source/CountySimCore/Private/CommandContext.cpp`
- New: `Source/CountyGameplayContracts/Public/CountyGameplayContracts/CountyCommandContext.h`
- New: `Source/CountyGameplayContracts/Private/CountyCommandContext.cpp`
- Modified: `Source/CountySimCore/CMakeLists.txt` (added `Private/CommandContext.cpp`)
- Modified: `Tests/Unit/CountySimCoreTests.cpp` (two new test groups; suite count 14)

## Verification evidence

- WSL CMake build (`cmake 3.28.3`, `g++ 13.3.0`, C++20): CountySimCore static library + CountySimCoreTests build clean.
- Test run: `CountySimCore: 14 test groups passed` (exit 0), including the two new A005 groups.
- Standalone compile of `CommandContext.cpp` and `CountySimCoreTests.cpp` with `-Wall -Wextra -Wpedantic`: no warnings in A005 code.

## Open gates / blockers

- **Windows verification NOT RUN**: UE module compilation, Automation tests, PIE, and packaged runs require the Windows Editor owned by EP. The reflected `CountyCommandContext` layer has not been compiled by UBT; it is written conservatively against existing module patterns (`IMPLEMENT_MODULE(FDefaultModuleImpl, CountyGameplayContracts)` already present; `CountyGameplayContracts.Build.cs` dependencies verified).
- **A004 adoption pending**: the economy service must adopt `UCountyCommandContext::MakeCommand` / `personal_wallet_id` / `HasServerAuthority` per the integration contract above.
- **A005.40 sign-off open** until Windows gates close.
