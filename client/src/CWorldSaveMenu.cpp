#include "stdafx.h"
#include "CWorldSaveMenu.h"
#include "CWorldSaveFetcher.h"
#include "CWorldSaveSlots.h"
#include "CWorldSaveSync.h"

static constexpr uint32_t kNoticeDurationMs = 6000;
static constexpr char kScreenStartGame = 1;
static constexpr uint32_t kSeedRetryMs = 3000;
static constexpr uint32_t kSeedMaxRetries = 40;

void CWorldSaveMenu::BeginConnect()
{
    ms_sNotice.clear();
    ms_bActive = true;
    ms_bWaitingForSeed = false;
    ms_nRetryAt = 0;
    ms_nSeedRetries = 0;
    CWorldSaveFetcher::Start(CNetwork::m_IpAddress, CNetwork::m_nPort);
}

void CWorldSaveMenu::Cancel()
{
    if (ms_bActive)
    {
        ms_bActive = false;
        CWorldSaveFetcher::Cancel();
    }
}

void CWorldSaveMenu::SetNotice(const char* text)
{
    ms_sNotice = text;
    ms_nNoticeUntil = GetTickCount() + kNoticeDurationMs;
    CChat::AddMessage("{63c7e8}[World] {d6dce8}%s", text);
}

void CWorldSaveMenu::DrawNotice(CMenuManager* pMenu)
{
    if (ms_sNotice.empty() || static_cast<int32_t>(GetTickCount() - ms_nNoticeUntil) >= 0)
    {
        return;
    }

    CFont::SetFontStyle(FONT_SUBTITLES);
    CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
    CFont::SetScale(pMenu->StretchX(0.5f), pMenu->StretchY(1.0f));
    CFont::SetColor(CRGBA(232, 184, 109, 255));
    const float bottom = RsGlobal.maximumHeight - pMenu->StretchY(60.0f);
    CFont::PrintString(RsGlobal.maximumWidth / 2.0f, bottom, ms_sNotice.c_str());
}

void CWorldSaveMenu::DrawProgress(CMenuManager* pMenu)
{
    char text[96];
    const uint32_t total = CWorldSaveFetcher::GetTotal();
    if (total == 0 && ms_bWaitingForSeed)
    {
        snprintf(text, sizeof(text), "Waiting for the host to create the world...");
    }
    else if (total == 0)
    {
        snprintf(text, sizeof(text), "Contacting the server...");
    }
    else
    {
        const uint32_t percent = static_cast<uint32_t>(100.0 * CWorldSaveFetcher::GetReceived() / total);
        snprintf(text, sizeof(text), "Downloading world: %u%%", percent);
    }

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetEdge(1);
    CFont::SetFontStyle(FONT_MENU);
    CFont::SetOrientation(eFontAlignment::ALIGN_CENTER);
    CFont::SetCentreSize(RsGlobal.maximumWidth);
    CFont::SetScale(pMenu->StretchX(0.7f), pMenu->StretchY(1.4f));
    CFont::SetColor(CRGBA(255, 255, 255, 255));
    const float centerX = RsGlobal.maximumWidth / 2.0f;
    const float centerY = RsGlobal.maximumHeight / 2.0f;
    CFont::PrintString(centerX, centerY, text);

    CFont::SetFontStyle(FONT_SUBTITLES);
    CFont::SetScale(pMenu->StretchX(0.5f), pMenu->StretchY(1.0f));
    CFont::PrintString(centerX, centerY + pMenu->StretchY(40.0f), "ESC: cancel");
}

void CWorldSaveMenu::WaitForSeed(CMenuManager* pMenu)
{
    const uint32_t now = GetTickCount();
    if (!ms_bWaitingForSeed || ms_nRetryAt == 0)
    {
        ms_bWaitingForSeed = true;
        ms_nRetryAt = now + kSeedRetryMs;
    }
    else if (static_cast<int32_t>(now - ms_nRetryAt) >= 0)
    {
        ms_nRetryAt = 0;
        ms_nSeedRetries++;
        CWorldSaveFetcher::Start(CNetwork::m_IpAddress, CNetwork::m_nPort);
    }
    DrawProgress(pMenu);
}

bool CWorldSaveMenu::ShouldWaitForSeed()
{
    const bool selfIsHost = CNetwork::m_bAuthenticated && CLocalPlayer::m_bIsHost;
    return !selfIsHost && ms_nSeedRetries < kSeedMaxRetries;
}

void CWorldSaveMenu::Proceed(CMenuManager* pMenu, bool loadWorldSlot)
{
    const bool gameLoaded = !pMenu->m_bGameNotLoaded;

    if (loadWorldSlot)
    {
        CWorldSaveSlots::LoadWorldSlot(pMenu);
    }
    else
    {
        pMenu->SwitchToNewScreen(kScreenStartGame);
    }

    if (gameLoaded)
    {
        CNetwork::Disconnect();
        CNetwork::Start();
    }
}

bool CWorldSaveMenu::Complete(CMenuManager* pMenu)
{
    const eWorldFetchState state = CWorldSaveFetcher::GetState();
    const uint32_t revision = CWorldSaveFetcher::GetRevision();
    const bool autosave = CWorldSaveFetcher::GetAutosave();
    ms_bActive = false;

    switch (state)
    {
        case eWorldFetchState::READY:
        {
            if (!CWorldSaveSlots::WriteWorldSlot(CWorldSaveFetcher::TakeData()))
            {
                const bool coopFolder = CWorldSaveSlots::IsUsingCoopFolder();
                SetNotice(coopFolder ? "Could not write the world to your save folder."
                                     : "Your save folder path is too long for coop saves.");
                return false;
            }
            CWorldSaveSync::OnWorldLoaded(revision, autosave, true);
            Proceed(pMenu, true);
            return true;
        }
        case eWorldFetchState::EMPTY:
        case eWorldFetchState::SEEDING:
            CWorldSaveSync::OnWorldLoaded(revision, autosave, true);
            SetNotice("New world: start a new game or load a save to create it.");
            Proceed(pMenu, false);
            return true;
        case eWorldFetchState::VERSION_MISMATCH:
            SetNotice("The server runs another AndreasWorlds version.");
            return false;
        case eWorldFetchState::WRONG_PASSWORD:
            SetNotice("Wrong or missing server password. Set it for this server in the launcher.");
            return false;
        case eWorldFetchState::UNSUPPORTED:
        case eWorldFetchState::UNAVAILABLE:
            CWorldSaveSync::OnWorldLoaded(0, false, false);
            SetNotice("This server keeps no world; choose a save to play.");
            Proceed(pMenu, false);
            return true;
        case eWorldFetchState::IDLE:
            return false;
        default:
            SetNotice("World download failed. Check the address and try again.");
            return false;
    }
}

bool CWorldSaveMenu::Draw(CMenuManager* pMenu)
{
    if (!ms_bActive)
    {
        DrawNotice(pMenu);
        return false;
    }

    if (CPad::NewKeyState.esc && !CPad::OldKeyState.esc)
    {
        Cancel();
        return false;
    }

    if (CWorldSaveFetcher::GetState() == eWorldFetchState::RUNNING)
    {
        DrawProgress(pMenu);
        return true;
    }

    if (CWorldSaveFetcher::GetState() == eWorldFetchState::SEEDING && ShouldWaitForSeed())
    {
        WaitForSeed(pMenu);
        return true;
    }

    return Complete(pMenu);
}
