---
name: coop-security
description: >-
  Threat surface of the AndreasWorlds server and client protocol, and the loop to
  lock a finding with a test. Invoke when a change touches packets, handlers,
  world storage or anything a remote peer can reach.
---

# coop-security

## What this is

The server listens on UDP to anyone who knows the address. Friends host it on
their own machine, often with a forwarded port, so every handler is internet
facing. This is defensive work on code we own, run against local builds only.

## The threat surface

Three levels of trust, the same the real traffic has:

- **Unauthenticated peer**: may send `PLAYER_CONNECTED` and
  `WORLD_SAVE_REQUEST` only (`CPacketFactory::ReceivePacketNoAuth_ENet`).
- **Player**: authenticated, not host. Must not write world state.
- **Host**: runs missions and uploads the world save.

## What must hold

- Unauthenticated peers get nothing beyond the handshake and the world download.
- Only the current host uploads the world, and only on top of the revision it
  loaded; a stale or non-host upload is rejected without touching disk.
- Every size and offset from the wire is bounded before use; uploads are
  capped and checked (CRC32 and the game's own checksum) before commit.
- World names from config never escape `worlds/`.
- The player count never exceeds `Config::MAX_SERVER_PLAYERS`, whatever ENet allows.

## Add a finding (the loop)

1. **Reproduce** from one of the three trust levels.
2. **Write the test first** in `tests/` (a `*_tests` xmake target), watch it fail.
3. **Fix** at the chokepoint (the factory or the manager, not each caller).
4. **Confirm** the test passes and `scripts/ci.ps1 full` stays green.

## Done when

- Every rule above has a test or a named reason it cannot have one yet.
