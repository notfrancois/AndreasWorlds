# CoopAndreas (notfrancois fork)

Read @AGENTS.md first. Hard rules:

- English first: code, docs, commits and PRs. Chat with the user in their language.
- Commits `type(scope): subject`, at most 72 ASCII characters, with no
  `Co-Authored-By` trailer and no mention of the tool. `.githooks/` enforces
  it (`powershell -File scripts/setup.ps1` installs them).
- No comments in code (C++, PowerShell, Lua, YAML). The why goes in the PR
  body. `.githooks/pre-commit` enforces it on added lines.
- No text file passes 5000 tokens (bytes / 4). Upstream files already over it
  are inherited debt and must not grow; new files must stay under it.
- Windows first: scripts are Windows PowerShell 5.1 (`powershell.exe`), no
  bash-only tooling in the workflow.
- Game addresses come from plugin-sdk or gta-reversed and are cited in the PR.
- Pull requests target `notfrancois/CoopAndreas`, never Tornamic.
- `scripts/ci.ps1` green before declaring anything done; a skipped build is
  named, with the Quality workflow run that covers it.
