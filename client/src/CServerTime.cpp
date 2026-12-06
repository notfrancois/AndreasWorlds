#include "stdafx.h"
#include "CServerTime.h"
#include <CWeatherSync.h>

server_time_t g_serverTime = 0;

uint32_t CServerTime::m_requestTick = 0;
uint32_t CServerTime::m_lastUpdated = 0;
int32_t CServerTime::m_serverTimeOffset = 0;
bool CServerTime::m_bPreciseOffset = false;

void CServerTime::Process()
{
    RecalculateServerTime();
}

void CServerTime::ProcessRequest()
{
    if (!CNetwork::m_bAuthenticated)
    {
        return;
    }

    uint32_t clientTick = GetTickCount();
    bool waiting = m_requestTick != 0 && clientTick - m_requestTick < REQUEST_TIMEOUT;
    if (!waiting && clientTick - m_lastUpdated > REQUEST_FREQUENCY)
    {
        SendRequest();
        m_lastUpdated = clientTick;
    }
}

void CServerTime::RecalculateServerTime()
{
    g_serverTime = GetTickCount() + m_serverTimeOffset;

    CWeatherSync::ServerTimeRecalculated(g_serverTime);
}

void CServerTime::RecalculateOffset(int32_t newOffset, bool precise)
{
    if (!m_bPreciseOffset)
    {
        m_serverTimeOffset = newOffset;
        m_bPreciseOffset = precise;
        return;
    }

    // a + t(b-a)
    m_serverTimeOffset += static_cast<int32_t>(0.1f * (newOffset - m_serverTimeOffset));
}

void CServerTime::SendRequest()
{
    m_requestTick = GetTickCount();

    Packets::System::ServerTimeRequest serverTimeRequest{};
    GetPacketFactory().Send(serverTimeRequest);
}

PACKET_HANDLER(ePacketType::SERVER_TIME_REQUEST, Packets::System::ServerTimeRequest* pServerTimeRequest)
{
    if (CServerTime::m_requestTick == 0)
    {
        logger::warn("m_requestTick wasn't set, skipping");
        return;
    }

    uint32_t clientTick = GetTickCount();
    uint32_t rtt = clientTick - CServerTime::m_requestTick;
    CServerTime::m_requestTick = 0;

    bool precise = rtt <= CServerTime::MAX_PRECISE_RTT;
    if (!precise && CServerTime::m_bPreciseOffset)
    {
        return;
    }

    uint32_t serverTime = pServerTimeRequest->serverTimeRespond + rtt / 2;

    int32_t newOffset = static_cast<int32_t>(static_cast<int64_t>(serverTime) - static_cast<int64_t>(clientTick));

    CServerTime::RecalculateOffset(newOffset, precise);
    CServerTime::RecalculateServerTime();
}