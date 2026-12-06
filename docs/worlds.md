# Persistent worlds

The server keeps one story-mode world on disk. Every player loads that world
when connecting, and the host's saves become the world's next revision. It
works like a Minecraft server: whoever starts the server holds the world, and
anyone can be the host.

## Server

`server-config.ini` (missing keys fall back to these defaults):

```ini
world = default
world_backups = 10
world_autosave = 1
password =
```

`password` stays empty on a server for friends at home. Set it before the
server faces the internet, for example on a VPS: the first player to join
becomes the host, and the host's saves replace the world.

- 1 to 32 characters: letters, digits and symbols, no spaces or accents.
  The server refuses to start with anything else.
- Players type it once in the launcher (edit the server). The launcher
  shows a lock next to servers that ask for one.
- It guards both the world download and the join. A wrong or missing
  password gets "Wrong or missing server password" in the game.
- Five wrong passwords from one IP lock that IP out for a minute.
- It keeps strangers out; it does not encrypt the game traffic. The
  launcher keeps it in plain text in `launcher.json`, so do not reuse a
  password from another account.

Files, next to `server.exe`:

```
worlds/
  default/
    world.b          current save (a regular GTA SA save file)
    world.ini        revision, size, crc, saved_by, saved_at
    backups/
      world-41.b     the previous revisions, newest kept
```

- **New world**: point `world` at a new name, or delete the folder.
- **Restore**: stop the server and copy a `backups/world-<rev>.b` over
  `world.b`. Then delete the `crc` line from `world.ini`, or set it to the
  file's CRC32.
- **Seed from an existing save**: start the server with an empty world.
  The first player to connect gets the Start Game menu and picks Load Game
  or New Game. About ten seconds after they join as host, once they are on
  foot, outside interiors, with no mission and no wanted level, the client
  saves and uploads it as revision 1, even with `world_autosave = 0`: an
  empty world has no progress to protect. Players who ask for the world
  before that wait in the menu, up to two minutes, and get it as soon as it
  exists; after that they get the Start Game menu as for an empty world.
- If `world.b` is corrupt on start, the newest valid backup is used.

## Client

1. Press Play in the launcher (`docs/launcher.md`), or in the game choose
   Start Game, fill in nickname, IP and port, then Connect.
2. The world downloads before the game starts and loads by itself. The
   game then stays paused on a black screen, with no script running, until
   the server has sent the other players and decided who hosts. Scripts
   that check `Coop.IsHost()` once at start, like the intro, need that.
3. Coop saves live in `Documents\GTA San Andreas User Files\AndreasWorlds\`,
   so single-player saves are never touched. Slot 8 there holds the last
   downloaded world. If that path is too long for the game, world download
   and autosave are refused instead of falling back to the regular folder.
4. When the host saves at a save point, the save goes to the server. The
   host also autosaves about five seconds after a mission is passed,
   once they are on foot, outside interiors, with no wanted level and no
   gang war.
5. Saves from other players stay local.

## Rules that protect progress

- Only the current host can upload, and only on top of the revision they
  loaded. If someone else saved in between, the upload is refused and the
  chat says to reconnect (Start Game, then Connect) to load the latest world.
- Every upload is checked: size, CRC32 and the game's own checksum.
- A server without world support still works. The client falls back to the
  regular New Game / Load Game menu.
