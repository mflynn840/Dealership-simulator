---
noteId: "41659460f6ac11f1830d93fc53eec03a"
tags: []

---

# Engineering references

These documents describe the actual UE 5.9 project setup and framework ownership. The design intent and feature scope remain in [`Docs/plan/`](../plan/README.md); verify state against the registry and build/test logs.

- [Dependency registry and adoption states](DEPENDENCIES.md) / [machine-readable manifest](dependencies.json)
- [Framework usage and ownership matrix](FRAMEWORK_USAGE.md)
- [Asset pipeline, provenance and licenses](ASSET_PIPELINE.md)
- [Development tools, MCP and tests](DEVELOPMENT_TOOLS.md)
- [Architecture decision records](ARCHITECTURE_DECISIONS.md)
- [Dependency history](DEPENDENCY_CHANGELOG.md)
- [Gameplay evidence and human review protocol](GAMEPLAY_EVIDENCE_PROTOCOL.md)
- [Machine-readable production quality coverage registers](quality_registers/README.md)
- [AI-assisted content governance](AI_CONTENT_GOVERNANCE.md)

Run `python3 Scripts/audit_dependencies.py` after dependency or Build.cs changes. In the WSL source checkout without an installed engine it passes checked-in metadata validation and reports engine descriptor validation as `NOT RUN`; run `python3 Scripts/audit_dependencies.py --require-engine` on a host with the approved complete engine installation before claiming installed descriptor/module verification. `--metadata-only` is available for CI metadata validation. UBT remains the authority for actual compilation/linkage.
