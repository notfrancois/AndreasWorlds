---
name: coop-review
description: >-
  Diff review with blast radius and findings refuted before they are reported.
  Use after the quality gate and before opening the PR.
---

# coop-review

## Prerequisite

`coop-base` already ran. Dispatch the `coop-review` subagent.

## Blast radius first

Grep the class, packet or hook that changed and read every call site outside
the diff before forming an opinion:

```powershell
git grep -n "CNetworkPlayerManager::GetHost" -- client server shared
```

A packet change reaches both sides of the wire and every older client.

## Priority, in order

1. Correctness: game addresses and calling conventions (`__fastcall` with
   `SKIP_EDX` for thiscall), struct offsets against gta-reversed, game-thread
   versus network-thread access, packet compatibility, the `coop-base` invariants.
2. Security: unauthenticated packets, host-only actions, sizes and offsets
   read from the wire, paths built from config or player input.
3. Fit: `PACKET_HANDLER` registration, managers instead of globals, new files
   for fork features.
4. Maintainability: duplication against existing helpers, files that grew
   past the token limit, state stored twice.
5. Style: clang-format owns it. A recurring miss is a missing rule.

## Refute before reporting

Each finding faces three questions: does the caller validate first? does the
type or the protocol prevent it? does a test cover it? What survives is
reported with its scenario: concrete inputs, state, wrong output.

## Output format

```
[blocking|suggestion|question|nit] file:line - statement
Scenario: <inputs -> wrong output>
```

Sorted by severity. A `blocking` finding always carries a reproducible scenario.

## Done when

- Every modified file has its blast radius run, or says why it has no symbol.
- The five priority levels were walked in order over the whole diff.
- Every reported finding survived the three questions and has a scenario.
- The report counts the findings dropped during refutation and why.
