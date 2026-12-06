#pragma once

class CServerTime
{
public:
    static constexpr uint32_t REQUEST_FREQUENCY = 500;
    static constexpr uint32_t REQUEST_TIMEOUT = 5000;
    static constexpr uint32_t MAX_PRECISE_RTT = 1000;
    static void Process();
    static void ProcessRequest();

    static void RecalculateOffset(int32_t newOffset, bool precise);
    static void RecalculateServerTime();
    static void SendRequest();

    static uint32_t m_requestTick;
    static uint32_t m_lastUpdated;
    static int32_t m_serverTimeOffset;
    static bool m_bPreciseOffset;
};

extern server_time_t g_serverTime;