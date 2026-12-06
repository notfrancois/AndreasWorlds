#include "stdafx.h"
#include "CJoinGate.h"

static constexpr uint32_t kProcessScriptsCall = 0x53BFC7;
static constexpr uint32_t kNoWorldInfoMs = 3000;

void CJoinGate::Init()
{
    patch::RedirectCall(kProcessScriptsCall, ProcessScripts);
    Events::gameProcessEvent.before += Process;
    Events::drawHudEvent += Draw;
}

void CJoinGate::Arm()
{
    ms_bHolding = true;
    ms_bSawConnection = false;
    ms_nAuthenticatedAt = 0;
    CTimer::m_UserPause = true;
}

void CJoinGate::Open()
{
    if (!ms_bHolding)
    {
        return;
    }

    ms_bHolding = false;
    if (!FrontEndMenuManager.m_bMenuActive)
    {
        CTimer::m_UserPause = false;
    }
}

void CJoinGate::Process()
{
    if (!ms_bHolding)
    {
        return;
    }

    ms_bSawConnection = ms_bSawConnection || CNetwork::m_bConnected;
    if (CNetwork::m_bAuthenticated && ms_nAuthenticatedAt == 0)
    {
        ms_nAuthenticatedAt = GetTickCount();
    }
    else if (CNetwork::m_bAuthenticated && GetTickCount() - ms_nAuthenticatedAt >= kNoWorldInfoMs)
    {
        Open();
        return;
    }

    CTimer::m_UserPause = true;
}

void CJoinGate::ProcessScripts()
{
    if (!ms_bHolding)
    {
        CTheScripts::Process();
    }
}

void CJoinGate::Draw()
{
    if (!ms_bHolding || FrontEndMenuManager.m_bMenuActive)
    {
        return;
    }

    const bool dropped = ms_bSawConnection && !CNetwork::m_bConnected;
    const char* text = "Connecting to the server...";
    if (dropped)
    {
        text = "Could not join the server.";
    }
    else if (CNetwork::m_bConnected)
    {
        text = "Joining the world...";
    }

    const float width = static_cast<float>(RsGlobal.maximumWidth);
    const float height = static_cast<float>(RsGlobal.maximumHeight);
    CSprite2d::DrawRect(CRect(0.0f, 0.0f, width, height), CRGBA(0, 0, 0, 255));

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetEdge(1);
    CFont::SetFontStyle(FONT_MENU);
    CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
    CFont::SetCentreSize(width);
    CFont::SetScale(FrontEndMenuManager.StretchX(0.7f), FrontEndMenuManager.StretchY(1.4f));
    CFont::SetColor(CRGBA(255, 255, 255, 255));
    CFont::PrintString(width / 2.0f, height / 2.0f, text);

    CFont::SetFontStyle(FONT_SUBTITLES);
    CFont::SetScale(FrontEndMenuManager.StretchX(0.5f), FrontEndMenuManager.StretchY(1.0f));
    const char* hint = dropped ? "ESC, then Start Game to try again" : "ESC: menu";
    CFont::PrintString(width / 2.0f, height / 2.0f + FrontEndMenuManager.StretchY(40.0f), hint);
}
