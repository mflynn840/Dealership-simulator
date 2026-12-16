---
noteId: "77e9a8b0f8ef11f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Blocker Register

> Prioritized register with concrete remediation steps. Blocked work must not
> idle the studio; independent work proceeds around blockers.

| ID | Raised | Affected tasks | Blocker | Remediation | Owner | Status |
|---|---|---|---|---|---|---|
| BLK-001 | 2026-12-16 | A001.* | User-reported Windows Editor "No scene loaded" startup failure; root cause unclassified | Execute A001 diagnostic sequence via Windows MCP bridge; classify per A001.08 taxonomy | Integration & Release | OPEN — first wave |
| BLK-002 | 2026-12-16 | Any Windows build/PIE task | Windows project copy sync state vs WSL revision unverified | A001.02 verification step; record revisions in evidence | Integration & Release | OPEN — first wave |
| BLK-003 | 2026-12-16 | A012 | Committed Android file-server security token in `Config/DefaultEngine.ini` | Rotate token, remove from versioned config, verify shipping listeners (owner action for rotation) | Security & Multiplayer Integrity | OPEN |
