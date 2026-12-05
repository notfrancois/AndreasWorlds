#include "stdafx.h"
#include <chrono>

server_time_t g_serverTime = 0;

uint32_t CServerTime::m_serverStartedAt = 0;

static uint32_t TickMs()
{
    const auto elapsed = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}

void CServerTime::Init()
{
    m_serverStartedAt = TickMs();
}

void CServerTime::Update()
{
    g_serverTime = TickMs() - m_serverStartedAt;
}

PACKET_HANDLER(ePacketType::SERVER_TIME_REQUEST, Packets::System::ServerTimeRequest* pServerTimeRequest,
    CNetworkPlayer* pNetworkPlayer)
{
    pServerTimeRequest->serverTimeRespond = g_serverTime;
    GetPacketFactory().Send(*pServerTimeRequest, pNetworkPlayer);
}