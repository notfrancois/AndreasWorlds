#pragma once

#include <cstdint>
#include <unordered_map>

#include "enet/enet.h"
#include "server_query.h"

class CServerQuery
{
public:
    static void Attach(ENetHost* pHost);

private:
    static int ENET_CALLBACK Intercept(ENetHost* pHost, ENetEvent* pEvent);
    static bool TakeReplyToken(uint32_t source);
    static ServerQueryInfo BuildInfo();

    inline static uint32_t ms_nTokens = ServerQuery::REPLIES_PER_SECOND;
    inline static uint32_t ms_nWindowStart = 0;
    inline static std::unordered_map<uint32_t, uint8_t> ms_repliesBySource;
};
