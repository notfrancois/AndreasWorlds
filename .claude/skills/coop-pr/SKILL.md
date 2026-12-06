---
name: coop-pr
description: Builds the branch, commits and pull request for finished work.
disable-model-invocation: true
---

# coop-pr

## Prerequisite

`coop-base` ran, `coop-quality` returned READY, and `coop-review` ran: its
`blocking` findings are fixed, or the PR says why it opens anyway.

## Branch

`feature|fix|chore|refactor/<slug>` in lowercase, from `main` back to `main`
of `notfrancois/AndreasWorlds`. When the work has an issue, its number leads:
`feature/12-world-backups`.

## Commits

Conventional commits in English: `type(scope): subject`, at most 72 ASCII
characters, scope on the piece that changed (`client`, `server`, `shared`,
`world`, `scm`, `harness`, `ci`). No trailers: no `Co-Authored-By`, no tool
mention. `.githooks/commit-msg` rejects them.

## PR body

The repo template, `.github/pull_request_template.md`: What, How it works,
Compatibility and setup, Verification. Verification cites commands and runs
with their result, and names what was not run, in game testing first.

## Size

Target 1 to 300 diff lines. Above that, open stacked PRs (each based on the
previous branch) and list their order in each body.

## Close

1. `gh pr create --repo notfrancois/AndreasWorlds` with the template filled and
   the title equal to the main commit's subject.
2. Reread the published PR.
3. Offer the CI watch loop: `/loop 3m watch the PR's CI`.

## Out of scope

It does not edit the PR template, merge the PR or touch Tornamic/CoopAndreas.

## Done when

- The branch comes from `main` and the PR targets the fork.
- What and Verification are filled; Verification cites results, not promises.
- `blocking` review findings are fixed, or the PR says why it opens anyway.
