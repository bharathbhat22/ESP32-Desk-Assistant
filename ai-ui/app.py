#!/usr/bin/env python3
"""
Local AI chat UI for Ollama, with sandboxed file tools.

- Streams responses from http://127.0.0.1:11434
- Model can list/read/grep files inside WORKSPACE (auto)
- Model can write files only after you click Approve
- Everything stays on this machine; server binds to 127.0.0.1 only

Run:  python app.py --open
"""
from __future__ import annotations

import argparse
import json
import mimetypes
import os
import re
import secrets
import sys
import threading
import time
import urllib.error
import urllib.request
import uuid
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

OLLAMA = os.environ.get("OLLAMA_HOST", "http://127.0.0.1:11434").rstrip("/")
HERE = Path(__file__).resolve().parent
TOKEN = secrets.token_urlsafe(24)
MAX_TOOL_STEPS = 4
MAX_FILE_BYTES = 300_000
MAX_HISTORY_CHARS = 24_000

SESSIONS: dict[str, dict] = {}
SESSIONS_LOCK = threading.Lock()

SYSTEM_PROMPT = """You are a local coding assistant running inside a desktop chat app on the user's PC.

You can inspect files in the user's workspace using tools. To call a tool, output exactly ONE fenced block whose label is the single word `tool`:

```tool
{"tool": "list_dir", "path": "."}
```

Do not use ```json, do not add text after the block, and use one tool per message.

Available tools:
- {"tool":"list_dir","path":"."}                     list a folder (relative path)
- {"tool":"read_file","path":"file.py"}              read a text file
- {"tool":"grep","path":".","query":"pattern"}       regex search inside files
- {"tool":"write_file","path":"new.py","content":"..."}  create/overwrite a file (the user must approve it)

Rules:
- Paths are always relative to the workspace root. Never use absolute paths or "..".
- Read a file before claiming what it contains. Describing a file you have not read is a failure.
- If a folder listing shows a file the user asked about, call read_file on it next.
- Use one tool block per message, then wait for the TOOL RESULT message.
- If no tool is needed, just answer normally in plain language.
- When writing code, prefer complete runnable files. Keep explanations short.
"""


PLAIN_SYSTEM = """You are a concise, expert programming assistant running locally on the user's laptop.
- Give complete, runnable code first, then at most 3 short bullet points explaining it.
- Point to the exact line when fixing a bug.
- Never invent APIs or libraries. If unsure, say so.
- Be brief: this machine generates tokens slowly."""


# ---------------------------------------------------------------- filesystem
def safe_path(root: Path, rel: str) -> Path:
    if rel is None:
        rel = "."
    rel = str(rel).replace("\\", "/").lstrip("/")
    p = (root / rel).resolve()
    if p != root and root not in p.parents:
        raise ValueError(f"path escapes workspace: {rel}")
    return p


def list_dir(root: Path, rel: str) -> str:
    p = safe_path(root, rel)
    if not p.is_dir():
        return f"ERROR: not a directory: {rel}"
    rows = []
    for child in sorted(p.iterdir(), key=lambda c: (not c.is_dir(), c.name.lower())):
        if child.name.startswith(".") and child.name not in {".gitignore"}:
            continue
        if child.is_dir():
            rows.append(f"[dir]  {child.name}/")
        else:
            rows.append(f"[file] {child.name}  ({child.stat().st_size} bytes)")
        if len(rows) >= 300:
            rows.append("... (truncated)")
            break
    return "\n".join(rows) or "(empty directory)"


def read_file(root: Path, rel: str) -> str:
    p = safe_path(root, rel)
    if not p.is_file():
        return f"ERROR: not a file: {rel}"
    if p.stat().st_size > MAX_FILE_BYTES:
        return f"ERROR: file too large ({p.stat().st_size} bytes)"
    try:
        return p.read_text(encoding="utf-8", errors="replace")
    except Exception as e:  # noqa: BLE001
        return f"ERROR: {e}"


def grep(root: Path, rel: str, query: str) -> str:
    try:
        pattern = re.compile(query, re.IGNORECASE)
    except re.error as e:
        return f"ERROR: bad regex: {e}"
    base = safe_path(root, rel)
    if base.is_file():
        files = [base]
    else:
        files = [f for f in base.rglob("*") if f.is_file()]
    hits, scanned = [], 0
    for f in files:
        if scanned >= 400 or len(hits) >= 60:
            hits.append("... (truncated)")
            break
        if f.stat().st_size > MAX_FILE_BYTES:
            continue
        if any(part.startswith(".") for part in f.relative_to(root).parts):
            continue
        scanned += 1
        try:
            for n, line in enumerate(f.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                if pattern.search(line):
                    hits.append(f"{f.relative_to(root)}:{n}: {line.strip()[:200]}")
                    if len(hits) >= 60:
                        break
        except Exception:  # noqa: BLE001
            continue
    return "\n".join(hits) or "(no matches)"


def write_file(root: Path, rel: str, content: str) -> str:
    p = safe_path(root, rel)
    if p.is_dir():
        return f"ERROR: path is a directory: {rel}"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(content, encoding="utf-8")
    return f"Wrote {len(content)} characters to {p.relative_to(root)}"


def run_tool(root: Path, name: str, args: dict) -> str:
    try:
        if name == "list_dir":
            return list_dir(root, args.get("path", "."))
        if name == "read_file":
            return read_file(root, args.get("path", ""))
        if name == "grep":
            return grep(root, args.get("path", "."), args.get("query", ""))
        if name == "write_file":
            return write_file(root, args.get("path", ""), str(args.get("content", "")))
        return f"ERROR: unknown tool {name}"
    except ValueError as e:
        return f"ERROR: {e}"
    except Exception as e:  # noqa: BLE001
        return f"ERROR: {type(e).__name__}: {e}"


FENCE_RE = re.compile(r"```([a-zA-Z0-9_+-]*)[ \t]*\n?(\{.*?\})[ \t]*\n?```", re.DOTALL)
ALIASES = {
    "ls": "list_dir", "list": "list_dir", "dir": "list_dir",
    "read": "read_file", "cat": "read_file", "open": "read_file",
    "search": "grep", "find": "grep", "rg": "grep",
    "write": "write_file", "create": "write_file", "save": "write_file",
}
TOOL_NAMES = set(ALIASES) | {"list_dir", "read_file", "grep", "write_file"}


def _tool_from_obj(obj) -> tuple[str, dict] | None:
    if not isinstance(obj, dict):
        return None
    name = obj.get("tool") or obj.get("name") or obj.get("function")
    if not isinstance(name, str):
        return None
    name = ALIASES.get(name.strip().lower(), name.strip())
    args = obj.get("arguments") if isinstance(obj.get("arguments"), dict) else {}
    merged = {**{k: v for k, v in obj.items() if k not in ("tool", "name", "function", "arguments")}, **args}
    return name, merged


def parse_tool(text: str) -> tuple[str, dict] | None:
    for lang, block in FENCE_RE.findall(text):
        lang = lang.strip().lower()
        try:
            obj = json.loads(block)
        except json.JSONDecodeError:
            obj = None
        if lang in TOOL_NAMES:                      # ```read_file {"path": "x"}```
            name = ALIASES.get(lang, lang)
            return name, obj if isinstance(obj, dict) else {}
        if obj is not None:                         # ```tool {"tool": "read_file", ...}```
            found = _tool_from_obj(obj)
            if found:
                return found
    # fallback: a bare JSON line such as {"tool":"list_dir","path":"."}
    for line in reversed(text.splitlines()):
        line = line.strip().rstrip(",;")
        if line.startswith("{") and line.endswith("}"):
            try:
                found = _tool_from_obj(json.loads(line))
            except json.JSONDecodeError:
                found = None
            if found:
                return found
    return None


# ---------------------------------------------------------------- ollama
def ollama_stream(messages: list[dict], model: str, temperature: float):
    payload = {
        "model": model,
        "messages": messages,
        "stream": True,
        "options": {"temperature": temperature, "num_ctx": 8192, "num_predict": 1024},
    }
    req = urllib.request.Request(
        f"{OLLAMA}/api/chat",
        data=json.dumps(payload).encode(),
        headers={"Content-Type": "application/json"},
    )
    with urllib.request.urlopen(req, timeout=600) as resp:
        for raw in resp:
            raw = raw.strip()
            if not raw:
                continue
            try:
                obj = json.loads(raw)
            except json.JSONDecodeError:
                continue
            if obj.get("error"):
                raise RuntimeError(obj["error"])
            msg = obj.get("message") or {}
            piece = msg.get("content") or ""
            if piece:
                yield piece
            if obj.get("done"):
                break


def ollama_tags() -> list[str]:
    with urllib.request.urlopen(f"{OLLAMA}/api/tags", timeout=10) as r:
        data = json.loads(r.read())
    return [m["name"] for m in data.get("models", [])]


def trim_history(messages: list[dict]) -> None:
    """Keep system prompt + newest turns under a rough character budget."""
    total = sum(len(m.get("content", "")) for m in messages)
    while total > MAX_HISTORY_CHARS and len(messages) > 3:
        for i in range(1, len(messages) - 1):
            if messages[i]["role"] != "system":
                total -= len(messages[i].get("content", ""))
                del messages[i]
                break
        else:
            break


# ---------------------------------------------------------------- turn engine
class Emitter:
    def __init__(self, wfile):
        self.w = wfile
        self.lock = threading.Lock()

    def __call__(self, event: dict) -> None:
        with self.lock:
            self.w.write((json.dumps(event) + "\n").encode())
            self.w.flush()


def continue_turn(sess: dict, emit: Emitter) -> str:
    root: Path = sess["root"]
    model, temp, tools_on = sess["model"], sess["temperature"], sess["tools"]
    seen: set = sess.setdefault("seen", set())
    if not tools_on:
        text = ""
        for piece in ollama_stream(sess["messages"], model, temp):
            text += piece
            emit({"type": "token", "text": piece})
        sess["messages"].append({"role": "assistant", "content": text})
        emit({"type": "done"})
        return "done"

    steps = 0
    while steps < MAX_TOOL_STEPS:
        trim_history(sess["messages"])
        text = ""
        for piece in ollama_stream(sess["messages"], model, temp):
            text += piece
            emit({"type": "token", "text": piece})
        sess["messages"].append({"role": "assistant", "content": text})

        call = parse_tool(text)
        if not call:
            emit({"type": "done"})
            return "done"

        name, args = call
        if name == "write_file":
            sess["pending"] = {"name": name, "args": args}
            emit({
                "type": "approval",
                "path": str(args.get("path", "")),
                "content": str(args.get("content", "")),
            })
            return "awaiting"

        key = (name, json.dumps(args, sort_keys=True))
        if key in seen:
            sess["messages"].append({
                "role": "user",
                "content": ("You already ran this exact tool call; its result is in the conversation. "
                            "Stop calling tools and answer the user now."),
            })
            text = ""
            for piece in ollama_stream(sess["messages"], model, temp):
                text += piece
                emit({"type": "token", "text": piece})
            sess["messages"].append({"role": "assistant", "content": text})
            emit({"type": "done"})
            return "done"
        seen.add(key)

        emit({"type": "tool", "name": name, "args": args})
        result = run_tool(root, name, args)
        emit({"type": "tool_result", "name": name, "text": result[:4000]})
        sess["messages"].append({
            "role": "user",
            "content": (f'TOOL RESULT ({name}):\n{result}\n\n'
                        "Use only the result above. If you still need data, call another tool. "
                        "Never guess file contents."),
        })
        steps += 1

    sess["messages"].append({
        "role": "user",
        "content": "TOOL LIMIT: stop calling tools and answer the user with what you have.",
    })
    text = ""
    for piece in ollama_stream(sess["messages"], model, temp):
        text += piece
        emit({"type": "token", "text": piece})
    sess["messages"].append({"role": "assistant", "content": text})
    emit({"type": "done"})
    return "done"


# ---------------------------------------------------------------- http server
class Handler(BaseHTTPRequestHandler):
    server_version = "LocalAIUI/1.0"
    protocol_version = "HTTP/1.1"

    # --- helpers
    def _send(self, code: int, body: bytes, ctype: str = "application/json") -> None:
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def _json(self, code: int, obj) -> None:
        self._send(code, json.dumps(obj).encode(), "application/json")

    def _read_json(self) -> dict:
        n = int(self.headers.get("Content-Length") or 0)
        if n <= 0 or n > 8_000_000:
            return {}
        try:
            return json.loads(self.rfile.read(n))
        except json.JSONDecodeError:
            return {}

    def _authorized(self) -> bool:
        return secrets.compare_digest(self.headers.get("X-Token", ""), TOKEN)

    def log_message(self, fmt, *args):  # quieter logs
        if "/api/chat" not in (args[0] if args else ""):
            sys.stderr.write("%s\n" % (fmt % args))

    # --- routes
    def do_GET(self):  # noqa: N802
        path = self.path.split("?")[0]
        if path in ("/", "/index.html"):
            html = (HERE / "index.html").read_text(encoding="utf-8").replace("__TOKEN__", TOKEN)
            return self._send(200, html.encode(), "text/html; charset=utf-8")
        if path == "/api/models":
            try:
                return self._json(200, {"models": ollama_tags()})
            except Exception as e:  # noqa: BLE001
                return self._json(503, {"error": f"Ollama not reachable: {e}"})
        if path == "/api/health":
            try:
                with urllib.request.urlopen(f"{OLLAMA}/api/version", timeout=5) as r:
                    ver = json.loads(r.read())
                return self._json(200, {"ok": True, "ollama": ver.get("version"), "root": str(self.server.root)})
            except Exception as e:  # noqa: BLE001
                return self._json(503, {"ok": False, "error": str(e)})
        if path == "/favicon.ico":
            return self._send(204, b"", "image/x-icon")
        self._json(404, {"error": "not found"})

    def do_POST(self):  # noqa: N802
        path = self.path.split("?")[0]
        if not self._authorized():
            return self._json(403, {"error": "bad token"})
        body = self._read_json()
        root: Path = self.server.root

        if path == "/api/files":
            try:
                target = safe_path(root, body.get("path", "."))
                entries = []
                if target.is_dir():
                    for c in sorted(target.iterdir(), key=lambda c: (not c.is_dir(), c.name.lower())):
                        if c.name.startswith("."):
                            continue
                        entries.append({
                            "name": c.name + ("/" if c.is_dir() else ""),
                            "dir": c.is_dir(),
                            "size": 0 if c.is_dir() else c.stat().st_size,
                        })
                return self._json(200, {"path": str(target.relative_to(root)), "entries": entries})
            except Exception as e:  # noqa: BLE001
                return self._json(400, {"error": str(e)})

        if path == "/api/read":
            try:
                p = safe_path(root, body.get("path", ""))
                if not p.is_file():
                    return self._json(404, {"error": "not a file"})
                if p.stat().st_size > MAX_FILE_BYTES:
                    return self._json(413, {"error": "file too large to preview"})
                return self._json(200, {"path": str(p.relative_to(root)),
                                        "content": p.read_text(encoding="utf-8", errors="replace")})
            except Exception as e:  # noqa: BLE001
                return self._json(400, {"error": str(e)})

        if path == "/api/write":
            try:
                msg = write_file(root, body.get("path", ""), str(body.get("content", "")))
                return self._json(200, {"result": msg})
            except Exception as e:  # noqa: BLE001
                return self._json(400, {"error": str(e)})

        if path == "/api/chat":
            return self._chat(body)

        if path == "/api/approve":
            return self._approve(body)

        self._json(404, {"error": "not found"})

    # --- chat plumbing
    def _start_stream(self) -> Emitter:
        self.send_response(200)
        self.send_header("Content-Type", "application/x-ndjson")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Connection", "close")
        self.end_headers()
        return Emitter(self.wfile)

    def _chat(self, body: dict):
        cid = str(body.get("chat_id") or uuid.uuid4())
        model = str(body.get("model") or "")
        message = str(body.get("message") or "").strip()
        if not message:
            return self._json(400, {"error": "empty message"})
        if not model:
            return self._json(400, {"error": "no model selected"})

        root: Path = self.server.root
        tools_on = bool(body.get("tools"))
        with SESSIONS_LOCK:
            sess = SESSIONS.get(cid)
            if sess is None:
                sess = {
                    "messages": [{"role": "system", "content": SYSTEM_PROMPT if tools_on else PLAIN_SYSTEM}],
                    "root": root,
                    "temperature": float(body.get("temperature") or 0.2),
                    "model": model,
                    "tools": tools_on,
                    "pending": None,
                }
                SESSIONS[cid] = sess
            sess["model"] = model
            sess["temperature"] = float(body.get("temperature") or 0.2)
            sess["tools"] = tools_on
            if sess["messages"] and sess["messages"][0]["role"] == "system":
                sess["messages"][0]["content"] = SYSTEM_PROMPT if tools_on else PLAIN_SYSTEM
            sess["seen"] = set()
            sess["messages"].append({"role": "user", "content": message})

        emit = self._start_stream()
        try:
            continue_turn(sess, emit)
        except Exception as e:  # noqa: BLE001
            emit({"type": "error", "error": str(e)})

    def _approve(self, body: dict):
        cid = str(body.get("chat_id") or "")
        with SESSIONS_LOCK:
            sess = SESSIONS.get(cid)
        if not sess or not sess.get("pending"):
            return self._json(400, {"error": "nothing to approve"})
        pending = sess["pending"]
        sess["pending"] = None
        root: Path = sess["root"]
        if body.get("approve"):
            result = run_tool(root, pending["name"], pending["args"])
        else:
            result = "DENIED: the user rejected this write. Do not retry; explain instead."
        sess["messages"].append({
            "role": "user",
            "content": f'TOOL RESULT ({pending["name"]}):\n{result}',
        })
        emit = self._start_stream()
        try:
            continue_turn(sess, emit)
        except Exception as e:  # noqa: BLE001
            emit({"type": "error", "error": str(e)})


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(Path.home() / "AI Workspace"),
                    help="workspace folder the model is allowed to touch")
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--open", action="store_true", help="open the browser on start")
    args = ap.parse_args()

    root = Path(args.root).expanduser().resolve()
    root.mkdir(parents=True, exist_ok=True)
    readme = root / "README.md"
    if not readme.exists():
        readme.write_text(
            "# AI Workspace\n\n"
            "This folder is the only place the local model can read or write.\n"
            "Drop your code here, or point the app elsewhere with `--root`.\n",
            encoding="utf-8",
        )

    srv = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    srv.root = root  # type: ignore[attr-defined]
    url = f"http://127.0.0.1:{args.port}"
    print(f"Local AI UI  ->  {url}")
    print(f"Workspace    ->  {root}")
    print(f"Ollama       ->  {OLLAMA}")
    if args.open:
        threading.Timer(1.0, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("\nbye")


if __name__ == "__main__":
    main()
