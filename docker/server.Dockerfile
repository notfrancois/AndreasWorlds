FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY server server
COPY shared shared
COPY third_party third_party

ENV CFLAGS="-O2 -Ithird_party -DHAS_FCNTL=1 -DHAS_POLL=1 -DHAS_GETADDRINFO=1 -DHAS_GETNAMEINFO=1 -DHAS_INET_PTON=1 -DHAS_INET_NTOP=1 -DHAS_MSGHDR_FLAGS=1 -DHAS_SOCKLEN_T=1"
ENV CXXFLAGS="-std=c++17 -O2 -DNDEBUG -DCOOP_SERVER -DNOMINMAX -DGTASA -Iserver/linux -Iserver/src -Ishared -Ithird_party -Ithird_party/plugin-sdk/shared -Ithird_party/plugin-sdk/shared/game -Ithird_party/plugin-sdk/plugin_sa -Ithird_party/plugin-sdk/plugin_sa/game_sa -include server/src/stdafx.h"

RUN mkdir -p /out/obj \
    && for f in third_party/enet/*.c third_party/INIReader/ini.c; do gcc $CFLAGS -c "$f" -o "/out/obj/c_$(basename "$f").o" || exit 1; done \
    && (find server/src -name '*.cpp'; echo third_party/INIReader/cpp/INIReader.cpp) \
       | xargs -P "$(nproc)" -I{} sh -c 'g++ $CXXFLAGS -c "$1" -o "/out/obj/$(echo "$1" | tr / _).o"' _ {} \
    && g++ -o /out/server /out/obj/*.o -pthread -static-libstdc++ -static-libgcc

FROM build AS test

COPY tests tests
ENV TESTFLAGS="-std=c++17 -O1 -Itests -Iserver/src -Ishared -Ithird_party"
RUN g++ $TESTFLAGS tests/wire_tests.cpp -o /out/wire_tests \
    && g++ $TESTFLAGS tests/query_tests.cpp -o /out/query_tests \
    && g++ $TESTFLAGS tests/access_tests.cpp server/src/Access/CJoinGuard.cpp -o /out/access_tests \
    && g++ $TESTFLAGS tests/world_tests.cpp server/src/WorldSave/CWorldSaveStore.cpp server/src/WorldSave/CWorldSaveUpload.cpp -o /out/world_tests \
    && g++ $TESTFLAGS tests/skin_tests.cpp -o /out/skin_tests \
    && cd /tmp && for t in wire query access world skin; do /out/${t}_tests || exit 1; done

FROM debian:trixie-slim

COPY --from=build /out/server /opt/andreasworlds/server
ENV ANDREASWORLDS_DATA=/data
WORKDIR /data
USER 1000:1000
EXPOSE 6767/udp
ENTRYPOINT ["/opt/andreasworlds/server"]
