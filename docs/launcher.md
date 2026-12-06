# Launcher

`desktop/` is the AndreasWorlds launcher: the window players open first. It
lists their servers with live status, checks the game install, then starts
San Andreas already pointed at the chosen world. It asks for no beta key:
neither the launcher nor the client has a key check.

![Launcher with a server selected](images/launcher-home.png)

The screenshots use the placeholder art of the browser preview. The real
launcher shows the loading screens of your own game.

## Getting the files

Every run of the Quality workflow on GitHub (Actions, a green run, then
Artifacts) uploads an `AndreasWorlds` bundle, kept for 14 days:

```
AndreasWorldsLauncher.exe
server/server.exe
game/AndreasWorlds.dll
game/eax.dll
game/AndreasWorlds/main.scm
game/AndreasWorlds/script.img
```

- **Server**: put `server/server.exe` in any folder and run it. The first
  start writes `server-config.ini` (port 6767) and `worlds/default/`. Allow
  UDP 6767 through the firewall, and forward it on the router or use a
  virtual LAN for friends outside your network. A server open to the
  internet needs a `password` (`docs/worlds.md`).
- **Game**: in the GTA San Andreas 1.0 US folder, first rename the
  original `eax.dll` to `eax_orig.dll`. Then copy everything in `game/`
  there. Copying first overwrites the original `eax.dll`, and the game
  loses its audio library.

## For players

1. Install the game files as above.
2. Run `AndreasWorldsLauncher.exe` from anywhere. It finds the game through the
   folder it runs from, the Rockstar registry keys or the usual install
   paths. You can also pick the folder in Settings.
3. Add your crew's server (`host:port`, port 6767 if left out), pick a
   nickname and press Play.

The builds are not code-signed yet. On Windows 11 with Smart App Control on,
Windows blocks the launcher and the mod's DLLs, and allows no per-app
exception. Turn it off in Windows Security, App & browser control, Smart App
Control settings. On some Windows versions it cannot be turned back on
without resetting the PC.

The game skips the connect screen. It downloads the world and loads it
directly. In game, `T` or `F6` opens the chat and `F7` shows or hides it. By
default the launcher closes once the game starts, so it uses no memory while
you play. "Reduce effects" in Settings stops the slideshow and
the fades for integrated graphics.

`/skin <id>` in the chat picks the ped other players see you as: `0` is CJ,
any other id must be a ped listed in `data\peds.ide` (7 to 288, with gaps).
You keep seeing CJ yourself. The choice is saved in `andreasworlds.ini`, can
only change between missions, and reaches the others at most once a second.

## Artwork and colors

The big panel is a slideshow of the San Andreas loading screens, read from
the player's own install: `models\txd\loadscs.txd`, the textures `title_pc_*`
and `loadsc1` onwards, the same ones `CLoadingScreen::LoadSplashes`
(0x5900B0) loads. `desktop/src-tauri/src/art.rs` decodes the RenderWare
texture dictionary (DXT1/3/5, 8888, 888, 565, 1555, 4444, PAL8) and scales
each screen to 4:3, as the game draws it. The launcher ships no Rockstar art.

Every panel takes its color from the slide on screen: `desktop/src/lib/palette.ts`
samples the image, keeps a light flat tone, a mid tone, a dark tone and the
most saturated accent, and picks ink or paper text by contrast. Without art
the launcher uses a sand, sage and lowrider orange palette.

Type is Pirata One for headings and Barlow and Barlow Condensed for the
rest, all under the SIL Open Font License. Pricedown is not used: its
license does not allow embedding it in software.

Settings live in `%APPDATA%\dev.notfrancois.andreasworlds\launcher.json`.

![First run](images/launcher-welcome.png)

![Settings](images/launcher-settings.png)

## What it checks before Play

| Check | Where |
|---|---|
| `gta_sa.exe` is 14,383,616 bytes (1.0 US). Another size warns but still launches; the Steam `gta-sa.exe` blocks | `desktop/src-tauri/src/game.rs` |
| `AndreasWorlds.dll`, `eax.dll` and `eax_orig.dll` are present | same |
| Nickname uses letters, digits, `_`, `[`, `]` (up to 24) | `settings.rs` |
| Server runs the same version. A server that does not answer the query only warns, since the game can still join it | `query.rs`, `docs/server-query.md` |

## For developers

```powershell
cd desktop
npm install
npm run dev
npm run tauri dev
```

`npm run dev` shows only the UI, in a browser, with a mock backend. `npm run
tauri dev` opens the real window and needs Rust and the MSVC build tools.

The browser preview runs at `http://127.0.0.1:1420`. Add `?fresh` to the URL to see
the first-run screen. Images dropped in `desktop/preview-art/` (ignored by
git) stand in for the game art; without them the preview draws placeholders. `scripts/ci.ps1 fast` runs svelte-check, the Vite
build and `cargo fmt`. `full` also runs clippy, `cargo test` and a release
build. The Quality workflow then uploads the bundle described in Getting
the files.

Windows Smart App Control or an Application Control policy can block
unsigned programs you build yourself, including Cargo build scripts. If
`cargo` fails with `os error 4551`, build on CI or on a machine without
that policy.
