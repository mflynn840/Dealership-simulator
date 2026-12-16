---
noteId: "b1ba85f4f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — LAN Launch and Online Server Readiness

## Locked Initial Topology

`1.0` supports solo and a maximum of 30 concurrent LAN players. The architecture must remain extensible to online dedicated servers, but public online service is not considered implemented until its separate authentication, privacy, moderation, capacity, abuse, and operations requirements pass.

## LAN Release Requirements

- Server authority owns identity/session binding, funds, stock, property, health, custody, cases, task leases, construction, vehicles, and mission rewards.
- All client requests use authenticated command routing, rate limits, idempotent command IDs, expected revisions, permission/range/LOS checks, receipts, and auditable errors.
- Replication supports 30-player LAN tests with relevancy/privacy boundaries for interiors, inventories, companies, evidence, health, and cases.
- Test joins, leaves, reconnects, host migration policy, server restart, vehicle possession, cargo, building, PvP, police/medical response, and long-running economy behavior.
- Host/admin powers are separate from moderation/police gameplay powers and are logged with scope, actor, reason, and reversal/appeal path.

## Online Extension Gate

Before public servers, create an ADR selecting authentication, account recovery, transport/session discovery, regional hosting, privacy policy, incident response, DDoS/abuse assumptions, anti-cheat posture, moderation staffing, cost limits, backups, patch rollout, and customer-support ownership. Do not expose Editor MCP, project files, local development listeners, or LAN-only trust assumptions to the internet.

## Evidence

Automated playlists must run the priority loops with multiple players, capture participant and observer video, and assert no client can mint currency, obtain private state, bypass interaction distance, seize property, duplicate cargo, forge evidence, or execute an unauthorized administrative action.
