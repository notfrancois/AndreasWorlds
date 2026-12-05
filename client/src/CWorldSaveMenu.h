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

    inline static bool ms_bActive = false;
    inline static std::string ms_sNotice;
    inline static uint32_t ms_nNoticeUntil = 0;
};
