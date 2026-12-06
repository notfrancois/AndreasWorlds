# AndreasWorlds

Story-mode co-op for GTA San Andreas 1.0 US: a client DLL injected into the
game, an ENet server, a launcher, a proxy loader and adapted mission scripts.
AndreasWorlds is a fork of CoopAndreas by Tornamic that adds persistent
worlds: the server owns the save, every player loads it on join, and the
host's saves go back to the server. Product names say AndreasWorlds; the
CoopAndreas name stays only where it credits upstream (README, NOTICE,
copyright lines, the launcher footer, the server banner).

## How work happens here

For any code, analysis or PR task: invoke the `coop-base` skill first.

| I need to... | Skill |
|---|---|
| Know the stack, the layout, the invariants and the work order | `coop-base` |
| Decide whether the work is ready for a PR | `coop-quality` |
| Review the diff | `coop-review` |
| Check a change a remote peer can reach | `coop-security` |
| Open the PR | `/coop-pr` (typed by a person; never fires on its own) |

## Sources of truth

- Verification: `powershell -File scripts/ci.ps1 [fast|full|gate]` and the
  `Quality` workflow on GitHub (windows-latest).
- Game internals: `third_party/plugin-sdk`, then gta-reversed on GitHub.
- Upstream: `Tornamic/CoopAndreas` as the `upstream` remote, fetch only.

## Local setup (Windows)

```powershell
powershell -File scripts/setup.ps1
```

It turns on the git hooks, adds the `upstream` remote and lists missing tools
with their `winget` command: xmake, MSVC Build Tools (x86), LLVM for
clang-format, Cppcheck, and `GTA_SA_DIR` pointing at a 1.0 US install.

## Rules that are not negotiated

- English first: code, docs, commits and PRs.
- Commits are `type(scope): subject`, with no AI trailer. `.githooks/` enforces it.
- No comments in code.
- Packet IDs are append-only; `PlayerConnected` and `PlayerDisconnected`
  layouts never change.
- Nothing ships as "works in game" unless it ran on a 1.0 US install.
