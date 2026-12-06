# AndreasWorlds

![Remade in Ecuador](https://img.shields.io/badge/remade_in-ecuador-ffdd00.svg?labelColor=034ea2)

Story-mode co-op for **GTA San Andreas 1.0 US**. Friends play the campaign
together on a server that keeps the world: the server owns the save, every
player loads it on join, and the host's progress goes back to the server.

- **Persistent worlds**: saves, autosave after missions, backups and restore
  ([docs/worlds.md](docs/worlds.md)).
- **Launcher**: lists your servers with live status, checks the game install
  and starts San Andreas already pointed at the chosen world
  ([docs/launcher.md](docs/launcher.md)).
- **In game**: `T` or `F6` opens the chat, `F7` hides it, and `/skin <id>`
  picks the ped other players see you as.
- **Server**: Windows `server.exe`, or Docker on Linux
  ([docs/docker.md](docs/docker.md)).

## Disclaimer

This mod is an unofficial modification for **Grand Theft Auto: San Andreas**
and requires a legitimate copy of the game to function. No original game files
or assets from Rockstar Games are included in this repository, and all content
provided is independently developed. The project is not affiliated with
Rockstar Games or Take-Two Interactive, nor endorsed by the CoopAndreas team.
All rights to the original game, its
assets, and intellectual property belong to Rockstar Games and Take-Two
Interactive. This mod is created solely for educational and non-commercial
purposes. Users must comply with the terms of service and license agreements
of Rockstar Games.

## Playing

Every green run of the `Quality` workflow uploads an `AndreasWorlds` bundle with
the launcher, the server and the game files. How to install it, host a server
and join one: [docs/launcher.md](docs/launcher.md).

## Building (Windows)

```powershell
powershell -File scripts/setup.ps1
```

It turns on the git hooks and lists the missing tools with their `winget`
command: xmake, the MSVC Build Tools (x86), LLVM for clang-format and
Cppcheck. Set `GTA_SA_DIR` to a 1.0 US install.

```powershell
xmake --build client
xmake --build server
xmake --build proxy
```

- `client` builds `AndreasWorlds.dll`. With `GTA_SA_DIR` set, it is copied to
  the game folder.
- `proxy` builds the `eax.dll` that loads the client. In the game folder,
  rename the original `eax.dll` to `eax_orig.dll` first, then copy the proxy
  as `eax.dll`.
- The mission scripts need [Sanny Builder 4](https://github.com/sannybuilder/dev/releases):
  copy `sdk/Sanny Builder 4/` into its install folder to add the
  AndreasWorlds opcodes, compile `scm/main.txt` and copy the output to
  `<GTA_SA_DIR>/AndreasWorlds/`.
- The launcher lives in `desktop/` (Tauri and Svelte): see
  [docs/launcher.md](docs/launcher.md).

`powershell -File scripts/ci.ps1` runs the same checks as the `Quality`
workflow on the tools you have installed.

## Roadmap

What still needs sync and which missions are adapted:
[docs/roadmap.md](docs/roadmap.md).

## License

GPL-3.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).

> [!IMPORTANT]
> **Credits.** The original idea and the co-op foundation AndreasWorlds builds
> on come from [CoopAndreas](https://github.com/Tornamic/CoopAndreas), created
> by [Tornamic](https://github.com/Tornamic) together with its
> [contributors](https://github.com/Tornamic/CoopAndreas/graphs/contributors):
> the client, the server and the adapted story missions. Report AndreasWorlds
> problems in [our issues](https://github.com/notfrancois/AndreasWorlds/issues),
> not to the CoopAndreas team. Their community is on
> [Discord](https://discord.gg/Z3ugSgFJMU) and
> [YouTube](https://www.youtube.com/@CoopAndreas).
