# Production Quality Coverage Registers

These JSON Schemas define the minimum records required by the master checklist. They are intentionally tool-neutral: the dashboard can export compatible records, CI can validate them, and a future content-management service can ingest them without redefining release evidence.

| Register | Schema | Purpose |
|---|---|---|
| Action to animation | `action_to_animation.schema.json` | Proves every visible action/state has animation, feedback, camera constraints, automated coverage, and review evidence. |
| World detail | `world_detail.schema.json` | Proves district, property, interior, landmark, and environmental-detail coverage. |
| Mechanics coverage | `mechanics_coverage.schema.json` | Proves each promised loop connects authority, UI, persistence, multiplayer, tests, and gameplay evidence. |
| Voice coverage | `voice_coverage.schema.json` | Proves every spoken line has approved script, rights, synthesis, subtitle, fallback, and audio-review evidence. |

Schemas define required fields, not proof of truth. Add a validator to CI before any register is relied on for release approval. Store instances in a versioned non-secret project location, retain immutable evidence identifiers, and never put API keys, personal contact data, raw consent agreements, or unlicensed media in a register.
