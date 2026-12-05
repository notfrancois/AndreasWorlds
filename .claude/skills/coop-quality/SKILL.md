---
name: coop-quality
description: >-
  PR quality gate: separates NEW debt (blocks) from inherited debt (does not).
  Use when the work is done and the question is whether it is ready for a PR.
---

# coop-quality

## Prerequisite

`coop-base` already ran. Dispatch the `coop-quality` subagent: raw tool output
adds nothing to the conversation, so only the verdict returns.

## The rule

Inherited debt does not block; new debt does. The gate blocks what the diff
introduces (a comment, a file over 5000 tokens, a format break, a cppcheck
warning, a failing build or test) and lists inherited debt apart.

## How it runs

`powershell -File scripts/ci.ps1 gate` locally. Then the `Quality` workflow on
the pushed branch, which builds every target and runs every `*_tests` target.

## Classifying new versus inherited

1. Run the gate: findings over the branch.
2. Files the work touched: `git diff --name-only $(git merge-base origin/main HEAD)`.
3. New debt: the finding sits in a touched file. It blocks.
4. Inherited debt: the rest, including upstream files already over the token
   limit (`pre-commit: warning: ... inherited`). It does not block.

## Degrading

If xmake, MSVC, clang-format or cppcheck is missing, say which and finish the
rest of the battery. A skipped build is not a pass: name it and point to the
`Quality` workflow run that covers it.

## Out of scope

It does not fix findings and never loosens a limit to force green.

## Done when

- Every new-debt item is listed with file:line, rule and why it is new, or
  the list is empty and says so.
- Inherited debt is a separate list of at most 5.
- The verdict is READY FOR PR, or NOT READY with the new debt as the cause.
- Every skipped step is stated with the run that covers it.
