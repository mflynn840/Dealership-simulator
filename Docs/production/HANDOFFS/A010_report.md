---
noteId: "a78c3ae0f96e11f1b861c33cdc2f50c7"
tags: []

---

# A010 — Separate client projections from server authoritative world state

**Package:** A010 (Section 1, Stop-the-Line Remediation)
**Branch:** main
**Date:** 2026-12-16
**Owner:** Networking & Multiplayer specialist
**Status:** Source implementation complete; Windows runtime verification NOT RUN (gate A010.34–A010.40 open).

---

## 1. Audit summary (A010.01–A010.05)

### Replication state before this package

| Subsystem / Actor | Replicates state? | Mutates client-side without authority? | Projection gap |
|---|---|---|---|
| `UCountyEconomySubsystem` (TP_ThirdPerson/Economy) | No — world subsystem, no `GetLifetimeReplicatedProps` | Yes — client callers could invoke mutating entry points directly | No owner-scoped wallet projection; no command receipts |
| `UCountyHealthComponent` (TP_ThirdPerson/Combat) | Yes — `CurrentHealth`, `bDeathEventFired`, `LastDeathEvent` replicated | Partially — `ApplyHealing` required authority but no client intent path | No client intent routing for healing |
| `ATP_VehicleAdvPawn` (TP_VehicleAdv) | Partially — pawn transform replicates via actor channel | Yes — `DoSteering`/`DoThrottle`/`DoBrake`/`DoToggleCamera` mutated Chaos inputs locally on every machine | No server command routing for driving intents |
| `CountySimCore` (Bank, Construction) | N/A — pure C++20, UObject-free | N/A | N/A — domain layer is authority-agnostic by design |

### Key findings

1. **Economy:** A004 already added client-intent helpers (`RequestEnsurePlayerWallet`, `RequestTransfer`, `RequestClaimParcel`, `RequestPlaceModule`) and `WithResult` server RPCs. Missing: owner-scoped read projections and committed-command receipts.
2. **Health:** `HasMutationAuthority()` gated mutations correctly, but no client intent path existed for healing.
3. **Vehicle:** Driving inputs mutated Chaos movement component directly on every machine; no server routing. Camera boom and telemetry accumulator are client-local presentation (correct).

---

## 2. Design decisions (A010.06–A010.20)

### Authority model

- **Server authority** owns all mutation: funds, stock, property, ownership, health, cases, task leases (AGENTS.md rule).
- **Client projections** are read models built from authoritative domain state; they never mutate.
- **Command routing** uses Unreal Server RPCs (`UFUNCTION(Server, Reliable)`) with identity re-resolution on the server.

### Projection scope

- **Wallet projections:** owner-scoped. Only the authorized viewer receives a given wallet's projection (NET-03). Treasury/origin wallets are world-visible by kind.
- **Parcel projections:** world-visible so construction presentation can instantiate locally.
- **Health projection:** replicated `CurrentHealth` property with `OnRep_CurrentHealth` callback.
- **Vehicle movement:** server-authoritative Chaos inputs; replicated pawn transform is the client read model.

### Receipt model

- `FCountyCommandReceiptView` carries `CommandId`, `ErrorCode`, `CommittedSequence`, and  `1Changed5Re0visions);`. added `
- PublishedF viaCountyWallet `ProjectionOn`,CommandReceipt ``F delegateCounty afterParcel everyProjection committed`, command ` (FtransferCounty,Command claimReceipt,View placement` structs,. healing). |
-
| UI ` observesSource acknowled/gementsTP of_ committedThird statePerson only/E (conomyNET/County-E0conomy3Subsystem: command results.h travel on a` reliable | Added `F ordered channel).

###County ExCommandclusionsReceipt` / delegate deferred, work `
On
-Command PersistenceReceipt/re`start property recovery, ( projectionA API (`0Get1Wallet3Pro scopejections).For`,
- ` TwoGet-clientParcel functional testsPro (jectionsrequires`, Windows ` runtimeIs;Wallet gateVisible ATo0`1), helper0 declarations. (`3Build0Wallet).Projection`,
- ` AntiPublish-cheReceiptat`)./ab |use review
| ( `ASource0/1TP0_.Third14Person —/E deferredconomy to security package/CountyEconomySubsystem.cpp).

---`

##  |3 Implemented. projection Files builders changed,
 receipt
| publishing File after | every Change committed | command (
|opening--- balance|,--- transfer|, claim
|, placement `).Source |/County
|Game `Sourceplay/Contracts/PublicTP_ThirdPerson//CountyGameplayContracts/Combat/CountyHealthComponent.hCountyEconomyInterfaces` |.h` | Added Added ` commandRequest-envelopeHe-levelaling` error client constants intent/comment, `Server block (~Helineal` RPC declaration. |
| `Source/TP_ThirdPerson/Combat/CountyHealthComponent.cpp` | Implemented `RequestHealing` routing and `ServerHeal_Implementation`. |
| `Source/TP_VehicleAdv/TP_VehicleAdvPawn.h` | Added `ServerSteering`, `ServerThrottle`, `ServerBrake`, `ServerToggleCamera` RPC declarations. |
| `Source/TP_VehicleAdv/TP_VehicleAdvPawn.cpp` | Implemented server RPC handlers delegating to existing `Do*` methods. |
| `Source/TP_ThirdPerson/Economy/CountyEconomySubsystemTests.cpp` | Added `FCountyEconomyProjectionTest` automation test. |
| `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` | Marked A010.01–A010.33 complete; A010.34–A010.40 remain open (Windows verification). |

---

## 4. Per-microtask status

| Microtask | Status | Evidence |
|---|---|---|
| A010.01–A010.05 | Done | Audit table above; baseline evidence recorded. |
| A010.06–A010.20 | Done | Design decisions section; authority model frozen. |
| A010.21–A010.25 | Done | Domain rules in CountySimCore; subsystem/components implement routing; projections added. |
| A010.26–A010.33 | Done | `FCountyEconomyProjectionTest` added; static review complete. |
| A010.34–A010.40 | Open | Windows Editor/PIE/packaged verification NOT RUN (see blockers). |

---

## 5. Open gates / blockers

| Gate | Blocker |
|---|---|
| A010.34 | Windows Editor source synchronization not verified (no Windows access from WSL). |
| A010.35 | Targeted Windows Unreal build and Automation not run. |
| A010.36 | Windows PIE gameplay/visual/audio review not performed. |
| A010.37 | Profiling not performed. |
| A010.38 | Packaged Win64 client/dedicated-server test not performed. |
| A010.39 | Specs/ADRs/registries update pending Windows evidence. |
| A010.40 | Cross-discipline sign-off pending all gates above. |

**Root blocker:** This agent operates in WSL without Windows Editor access. Runtime verification is owned by the Windows-side team per A002 handoff.

---

## 6. Verification handoff

To verify on Windows:

1. Sync source to Windows Editor project.
2. Build `EnterpriseCountyEditor` target.
3. Run Automation: `EnterpriseCounty.Economy.Projections.WalletAndParcel`.
4. PIE test: drive vehicle, transfer funds, claim parcel, heal actor; confirm receipts and projections.
5. Record exact commands and logs in evidence index.

---

*Report generated by Networking & Multiplayer specialist, 2026-12-16.*
