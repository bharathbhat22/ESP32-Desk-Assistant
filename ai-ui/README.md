# Local AI Coder — tiny offline UI

A single-page chat UI for the local Ollama model, with sandboxed file tools.
No frameworks, no build step, no internet.

```
start-ui.cmd          double-click to run
app.py                server (Python stdlib only)
index.html            the whole UI
```

## Run

```powershell
cd "C:\Users\bhatb\OneDrive\Documents\Default Project\ai-ui"
python app.py --open
```

Options:

| flag | meaning | default |
|---|---|---|
| `--root` | folder the model may read/write | `C:\Users\bhatb\AI Workspace` |
| `--port` | local port | `8765` |
| `--open` | open the browser | off |

The server listens on **127.0.0.1 only** and every POST needs a random token that is
embedded in the page, so other websites cannot drive it.

## What it can do

| Action | How it is protected |
|---|---|
| List folders / read files / grep | only inside the workspace root, path traversal blocked |
| Write or overwrite a file | model only *proposes* it — you must click **Approve & write** |
| Everything else (shell, network, files outside root) | **not available** |

## Why the model can't "just" touch your PC

A language model only produces text. Reading or writing files is done by the
app around it (`app.py`), which decides what is allowed. That is why this UI
exists: it gives the model four narrow tools and no more.

The 3B model is also still small. It sometimes repeats a tool call or forgets to read
a file before describing it. If you need steadier agent behaviour, pull a bigger
model and select it in the dropdown:

```powershell
ollama pull qwen2.5-coder:7b     # ~4.7 GB, ~2-4 tok/s on this laptop
```

## Notes

- Responses stream token by token; context is 8192 tokens.
- Chat history lives in the server process memory (lost on restart).
- "＋ New" starts a fresh conversation.
