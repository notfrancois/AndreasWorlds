#pragma once

#include <cstdint>
#include <string>

class CMenuManager;

class CWorldSaveMenu
{
public:
    static void BeginConnect();
    static bool Draw(CMenuManager* pMenu);
    static void Cancel();

private:
    static bool Complete(CMenuManager* pMenu);
    static void Proceed(CMenuManager* pMenu, bool loadWorldSlot);
    static void SetNotice(const char* text);
    static void DrawNotice(CMenuManager* pMenu);
    static void DrawProgress(CMenuManager* pMenu);
    static void WaitForSeed(CMenuManager* pMenu);
    static bool ShouldWaitForSeed();

    inline static bool ms_bActive = false;
    inline static bool ms_bWaitingForSeed = false;
    inline static uint32_t ms_nRetryAt = 0;
    inline static uint32_t ms_nSeedRetries = 0;
    inline static std::string ms_sNotice;
    inline static uint32_t ms_nNoticeUntil = 0;
};
