#pragma once

#include <cstdint>

class CJoinGate
{
public:
    static void Init();
    static void Arm();
    static void Open();
    static bool IsHolding() { return ms_bHolding; }

private:
    static void Process();
    static void ProcessScripts();
    static void Draw();

    inline static bool ms_bHolding = false;
    inline static bool ms_bSawConnection = false;
    inline static uint32_t ms_nAuthenticatedAt = 0;
};
