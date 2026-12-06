#pragma once

#include <cstdint>

class CPlayerPed;

class CPlayerSkin
{
public:
    inline static uint16_t ms_nLocalSkin = 0;

    static bool IsAvailable(uint16_t model);
    static bool Apply(CPlayerPed* pPed, uint16_t model);
    static void SetLocal(uint16_t model);
    static void SendLocal();
};
