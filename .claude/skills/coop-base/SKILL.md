---
name: coop-base
description: >-
  Repo context: stack, layout, invariants, fork policy and the work order.
  Invoke first for any code, analysis or PR task in this repo.
---

# coop-base

## What this is

AndreasWorlds is a story-mode co-op mod for GTA San Andreas. This repo is the
`notfrancois/AndreasWorlds` fork of `Tornamic/CoopAndreas`. The fork adds
persistent server-side worlds ("Minecraft-style"): the server owns the save,
everyone loads it on join, and the host's saves land back on the server.

## The real stack

- C++17, x86 only, MSVC through xmake (`xmake.lua` at the root).
- `client/`: `AndreasWorlds.dll`, injected into `gta_sa.exe` **1.0 US** by
  `proxy/` (a fake `eax.dll`). Hooks through plugin-sdk (`third_party/plugin-sdk`)
  and `patch::RedirectCall`/`RedirectJump`.
- `server/`: standalone ENet UDP server, port 6767, 8 players.
- `shared/`: packets (`shared/network/packets/*.h`), config, logger.
- `desktop/`: the launcher players use. Tauri 2 (Rust, `desktop/src-tauri`)
  with a Svelte 5 + TypeScript UI (`desktop/src`). It queries servers over
  the raw UDP status query (`shared/server_query.h`, `docs/server-query.md`)
  and starts `gta_sa.exe --coop -connect -nick [-password]`. `npm run dev`
  previews the UI in a browser with a mock backend.
- `launcher/`: the old Win32 launcher, kept until the new one ships.
- `scm/`: mission scripts for Sanny Builder 4 with the opcodes in `sdk/`.

## Layout map

- Packet = class in `shared/network/packets/<area>.h` with
  `DEFINE_PACKET_TYPE`, an `ePacketType` entry and a `PACKET_HANDLER` in
  `client/src/PacketHandlers/<area>.cpp` and/or `server/src/PacketHandlers/<area>.cpp`.
- The first connected player is the host (`CNetworkPlayerManager::AssignHostToFirstPlayer`).
  The host runs mission scripts; the server relays and stores.
- Client per-frame work hangs from `Events::gameProcessEvent` in `client/src/Main.cpp`.
- Game addresses: plugin-sdk first, then gta-reversed
  (`gta-reversed/gta-reversed` on GitHub) for layouts plugin-sdk leaves unnamed.

## Invariants

- `ePacketType` is append-only, right before `PACKET_ID_MAX`, with the name
  added to `ePacketType_ToString`.
- `PlayerConnected` and `PlayerDisconnected` layouts never change (older
  clients parse them).
- SYSTEM channel packets carry no server time; every other channel does.
- The client touches game state on the game thread only; the network thread
  only moves bytes (`CNetworkThread` queues).
- Every server handler checks its sender and bounds every size it reads.
- The launcher and `shared/server_query.h` share golden bytes: change both
  tests together (`tests/query_tests.cpp`, `desktop/src-tauri/src/query.rs`).
- A save file is valid only when the sum of all bytes but the last four equals
  the last four read as a little-endian `uint32`.
- No comments in code. The why goes into the PR body.

## Fork policy

- `origin` is `notfrancois/AndreasWorlds`; `upstream` is Tornamic, fetch only.
- Sync: `git fetch upstream; git merge upstream/main` on a `chore/sync-upstream-*` branch.
- Fork features live in new files where possible so upstream merges stay clean.
- Pull requests target `notfrancois/AndreasWorlds`. Never open one against
  Tornamic unless the user asks for it.

## Verification

`powershell -File scripts/ci.ps1 fast|full|gate`. Without xmake or MSVC the
build steps are skipped and say so; the `Quality` workflow on GitHub
(windows-latest) is then the build and test verdict. Nothing is "verified in
game" unless someone ran it on a 1.0 US install; say so in the PR.

## Work order

`coop-base → implement → coop-quality → coop-review → /coop-pr`.
Documented, not enforced: a small fix may skip a step and say why.

## The three loops

- Guard: `Stop` hook, always on, runs `scripts/ci.ps1 fast` on a dirty tree.
- Convergence: dynamic `/loop`, on request, converges to green.
- CI watch: `/loop 3m` after a push, on request, watches GitHub Actions.

## Done when

- The stack, layout map and invariants are in context.
- The task has its step in the work order, or says why it skips one.
