# Privacy

AndreasWorlds sends no crash reports and no telemetry.

## Crash logs

When the game crashes, the client writes to
`Documents\GTA San Andreas User Files\AndreasWorlds_crashes\` on your PC:

* a `.log` with the game and AndreasWorlds versions, the exception, a register
  and stack dump, a backtrace, the loaded modules and the active scripts;
* a `.dmp` with the full memory of the game process, only if you press
  **Save Dump** in the crash window.

Nothing is uploaded. Folder paths are not masked, and the minidump can hold
anything the game had in memory. Look at both files before you share them,
for example when you attach them to an issue.

## Servers

A server you join sees your IP address and nickname, and relays your in-game
state and chat to the other players. A server that hosts a world keeps the
world save its host uploads, with its backups. What a server operator logs or
keeps beyond that is up to them.

## Launcher

The launcher asks the servers in your list for their status over UDP and keeps
its settings in `%APPDATA%\dev.notfrancois.andreasworlds\launcher.json`.

## Discord

If Discord is running, the client shows what you are doing in the game as your
Discord activity, through the Discord app on your PC.
