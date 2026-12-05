#pragma once

#include <cstdint>

#include "enet/enet.h"
#include "server_query.h"

class CServerQuery
{
public:
    static void Attach(ENetHost* pHost);

private:
    static int ENET_CALLBACK Intercept(ENetHost* pHost, ENetEvent* pEvent);
    static bool TakeReplyToken();
    static ServerQueryInfo BuildInfo();

    inline static uint32_t ms_nTokens = ServerQuery::REPLIES_PER_SECOND;
    inline static uint32_t ms_nWindowStart = 0;
};
