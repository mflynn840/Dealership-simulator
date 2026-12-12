---
noteId: "23227fb2f5e711f1a30b47a8b5ed7f95"
tags: []

---

# Persistence, testing, and protocol references

These sources support the design pack's deterministic simulation and durable-world requirements. They do not replace project acceptance tests.

## C++ tests and Unreal automation

- [Epic automation framework](https://dev.epicgames.com/documentation/en-us/unreal-engine/automation-test-framework-in-unreal-engine?application_version=5.9)
- [Epic functional tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/functional-testing-in-unreal-engine?application_version=5.9)
- [GoogleTest documentation](https://google.github.io/googletest/)
- [Property-based testing with RapidCheck](https://github.com/emil-e/rapidcheck)

Use native C++ tests for pure simulation contracts and Unreal Automation/Functional tests for engine integration. Keep test hooks out of production gameplay paths and use disposable worlds.

## SQLite and data formats

- [SQLite documentation](https://www.sqlite.org/docs.html)
- [SQLite transactions](https://www.sqlite.org/lang_transaction.html)
- [SQLite write-ahead logging](https://www.sqlite.org/wal.html)
- [SQLite backup API](https://www.sqlite.org/backup.html)
- [JSON Schema](https://json-schema.org/learn/getting-started-step-by-step)
- [Python 3 documentation](https://docs.python.org/3/)

The design uses one authoritative writer and explicit transactional receipts. Verify the exact SQLite library/build that will ship and test crash/recovery behavior on copies of test worlds.

## Networking and local MCP protocol

- [Unreal networking and multiplayer](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-and-multiplayer-in-unreal-engine?application_version=5.9)
- [Model Context Protocol specification](https://modelcontextprotocol.io/specification/2025-11-25)
- [Codex MCP configuration](https://developers.openai.com/codex/mcp/)

Validate actual engine/editor behavior against UE 5.9. Network gameplay uses server authority; MCP is editor automation and must remain a separate, local development interface.
