# Running the server with Docker

The server also builds for Linux, so a world can live on a machine that is
always on. `docker/server.Dockerfile` compiles it with GCC on Debian and ships
only the binary. Players still use the Windows game and launcher; nothing
changes on their side.

## Layout on the host

```
/srv/andreasworlds/
  compose.yaml
  src/            a clone of this repository
  data/
    server-config.ini
    worlds/<name>/  the world save and its backups
```

`compose.yaml`:

```yaml
services:
  server:
    build:
      context: ./src
      dockerfile: docker/server.Dockerfile
    image: andreasworlds-server
    container_name: andreasworlds
    init: true
    user: "1000:1000"
    restart: unless-stopped
    ports:
      - "6767:6767/udp"
    volumes:
      - ./data:/data
```

The container runs as uid 1000, so `data/` must be writable by that user.
The server reads `server-config.ini` from `/data`, the directory named by
`ANDREASWORLDS_DATA`. If the file is missing it writes the default one there.

## Set a password first

A server reachable from the internet needs a password. Put it in
`data/server-config.ini` before the first start (1 to 32 characters, no
spaces), and give it to your players so they save it in the launcher. See
[worlds.md](worlds.md) for what the password protects and what it does not.

## Start, follow, update

```
docker compose up -d --build
docker compose logs -f
git -C src pull && docker compose up -d --build
```

The game port is UDP 6767; open it in the host's firewall if there is one.
The status query the launcher uses travels on the same port.

## How the Linux build works

The server shares packet headers with the client, and those include
plugin-sdk game headers that only build for 32-bit Windows. The Linux build
puts `server/linux/` first in the include path: small copies of the plain
data types and enums the packets use, with the game's layouts checked by
`VALIDATE_SIZE`. The Windows build never sees that directory.

Chat text travels as UTF-16 units on every platform
(`shared/network/wide_text.h`), because `wchar_t` is 2 bytes on Windows and
4 on Linux. `tests/wire_tests.cpp` pins those bytes.

`docker build --file docker/server.Dockerfile --target test .` builds and
runs the world, query, access and wire tests on Linux. The `linux-server`
job of the Quality workflow runs it, builds the image and checks that the
container answers the status query.
