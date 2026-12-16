#!/usr/bin/env python3
"""Minimal Unreal MCP client for orchestrator gate verification.

The Editor exposes an HTTP MCP endpoint on loopback that requires a session
handshake, so plain curl calls fail with "Missing required Mcp-Session-Id".
This keeps one initialized session alive across calls.

Usage:
  ue_mcp.py tools                     # list tool names
  ue_mcp.py call <tool> '<json-args>' # invoke a tool
"""
import json
import sys
import urllib.request

URL = "http://127.0.0.1:8001/mcp"
SESSION = None


def post(payload, session=None):
    headers = {
        "Content-Type": "application/json",
        "Accept": "application/json, text/event-stream",
    }
    if session:
        headers["Mcp-Session-Id"] = session
    req = urllib.request.Request(URL, data=json.dumps(payload).encode(), headers=headers)
    with urllib.request.urlopen(req, timeout=180) as r:
        body = r.read().decode().strip()
        # Notifications return 202 with an empty body.
        return (json.loads(body) if body else {}), r.headers.get("Mcp-Session-Id")


def handshake():
    global SESSION
    _, sid = post({
        "jsonrpc": "2.0", "id": 1, "method": "initialize",
        "params": {"protocolVersion": "2024-11-05", "capabilities": {},
                   "clientInfo": {"name": "ep-orchestrator", "version": "1.0"}},
    })
    SESSION = sid
    post({"jsonrpc": "2.0", "method": "notifications/initialized"}, SESSION)
    return SESSION


def main():
    handshake()
    cmd = sys.argv[1] if len(sys.argv) > 1 else "tools"
    if cmd == "tools":
        res, _ = post({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}}, SESSION)
        names = [t["name"] for t in res["result"]["tools"]]
        print(f"{len(names)} tools")
        for n in names:
            print(" ", n)
    elif cmd == "call":
        args = json.loads(sys.argv[3]) if len(sys.argv) > 3 else {}
        res, _ = post({"jsonrpc": "2.0", "id": 3, "method": "tools/call",
                       "params": {"name": sys.argv[2], "arguments": args}}, SESSION)
        result = res.get("result", res.get("error"))
        limit = int(sys.argv[4]) if len(sys.argv) > 4 else 4000
        print(json.dumps(result, indent=2)[:limit])
    else:
        print(f"unknown command {cmd}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
