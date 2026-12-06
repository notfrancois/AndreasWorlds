#include "stdafx.h"
#include "CWorldSaveSync.h"
#include "CWorldSaveSlots.h"
#include "network/packets/worldsave.h"
#include <CGangWars.h>
#include <CTimer.h>

static constexpr uint32_t kAutosaveDelayMs = 5000;
static constexpr uint32_t kSeedDelayMs = 10000;
static constexpr char kTag[] = "{63c7e8}[World] ";

void CWorldSaveSync::OnWorldLoaded(uint32_t revision, bool autosave, bool fromServer)
{
    ms_nLoadedRevision = fromServer ? revision : 0;
    ms_nServerRevision = revision;
    ms_bAutosave = autosave;
    ms_bAutosavePending = false;
    ResetProgressBaseline();
}

void CWorldSaveSync::OnServerInfo(const WorldSaveInfoPacket& info)
{
    const bool supported = info.status == eWorldSaveStatus::READY || info.status == eWorldSaveStatus::EMPTY;
    ms_bServerSupportsWorld = supported;
    ms_nServerRevision = info.revision;
    ms_bAutosave = info.autosave;
    ms_bSeedPending = info.status == eWorldSaveStatus::EMPTY;
    ms_nSeedDueAt = GetTickCount() + kSeedDelayMs;
    if (CLocalPlayer::m_bIsHost)
    {
        OnBecameHost();
    }
}

void CWorldSaveSync::OnBecameHost()
{
    if (ms_bServerSupportsWorld && ms_nServerRevision != ms_nLoadedRevision)
    {
        CChat::AddMessage("%s{e8b86d}The server has a newer world than the one you loaded.", kTag);
        CChat::AddMessage("%s{d6dce8}Use Start Game > Connect to load it before saving.", kTag);
    }
}

void CWorldSaveSync::OnUploadResult(const WorldSaveUploadResultPacket& result)
{
    switch (result.result)
    {
        case eWorldSaveUploadResult::ACCEPTED:
            ms_nLoadedRevision = result.revision;
            ms_nServerRevision = result.revision;
            CChat::AddMessage("%s{78d99a}World saved on the server (revision %u).", kTag, result.revision);
            break;
        case eWorldSaveUploadResult::STALE:
            CChat::AddMessage("%s{e8b86d}Someone saved this world after you loaded it; your save stayed local.", kTag);
            CChat::AddMessage("%s{d6dce8}Use Start Game > Connect to load the latest world.", kTag);
            break;
        case eWorldSaveUploadResult::NOT_HOST:
            CChat::AddMessage("%s{e8b86d}Only the host can save the world.", kTag);
            break;
        case eWorldSaveUploadResult::INVALID:
            CChat::AddMessage("%s{f07878}The server rejected the save as corrupt.", kTag);
            break;
        default:
            CChat::AddMessage("%s{f07878}The server could not write the world to disk.", kTag);
            break;
    }
}

void CWorldSaveSync::OnLocalSave(const char* path)
{
    if (!CNetwork::m_bAuthenticated || !ms_bServerSupportsWorld)
    {
        return;
    }
    if (!CLocalPlayer::m_bIsHost)
    {
        CChat::AddMessage("%s{d6dce8}Saved locally. Only the host's saves update the server world.", kTag);
        return;
    }

    std::vector<uint8_t> data;
    if (!CWorldSaveSlots::ReadSave(path, data))
    {
        CChat::AddMessage("%s{f07878}Could not read the save file to upload it.", kTag);
        return;
    }
    Upload(data);
}

void CWorldSaveSync::Upload(const std::vector<uint8_t>& data)
{
    WorldSaveUploadBeginPacket begin{};
    begin.baseRevision = ms_nLoadedRevision;
    begin.size = static_cast<uint32_t>(data.size());
    begin.crc = WorldSave::Crc32(data.data(), data.size());
    GetPacketFactory().Send(begin);

    WorldSaveChunkPacket chunk{};
    chunk.revision = ms_nLoadedRevision;
    for (uint32_t offset = 0; offset < data.size(); offset += WorldSave::CHUNK_SIZE)
    {
        const uint32_t remaining = static_cast<uint32_t>(data.size()) - offset;
        chunk.offset = offset;
        chunk.length = static_cast<int>(std::min(remaining, WorldSave::CHUNK_SIZE));
        memcpy(chunk.data, data.data() + offset, chunk.length);
        GetPacketFactory().Send(chunk);
    }

    CChat::AddMessage("%s{d6dce8}Uploading the world save...", kTag);
}

void CWorldSaveSync::ResetProgressBaseline()
{
    ms_fMissionsPassed = -1.0f;
    ms_fProgressMade = -1.0f;
}

bool CWorldSaveSync::CanAutosaveNow()
{
    if (CTheScripts::OnAMissionFlag && CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag])
    {
        return false;
    }
    if (CCutsceneMgr::ms_running || FrontEndMenuManager.m_bMenuActive)
    {
        return false;
    }
    if (CGangWars::State != NOT_IN_WAR || CGangWars::State2 != NO_ATTACK)
    {
        return false;
    }

    CPlayerPed* pPlayer = FindPlayerPed(0);
    if (pPlayer == nullptr || pPlayer->m_fHealth <= 0.0f || pPlayer->m_nPedFlags.bInVehicle)
    {
        return false;
    }
    if (pPlayer->GetWantedLevel() > 0)
    {
        return false;
    }
    return pPlayer->m_nAreaCode == 0;
}

void CWorldSaveSync::ProcessAutosave()
{
    if (CTimer::m_snTimeInMilliseconds < ms_nLastGameTime)
    {
        ResetProgressBaseline();
    }
    ms_nLastGameTime = CTimer::m_snTimeInMilliseconds;

    const float missions = CStats::GetStatValue(STAT_MISSIONS_PASSED);
    const float progress = CStats::GetStatValue(STAT_PROGRESS_MADE);
    const bool eligible = ms_bAutosave && ms_bServerSupportsWorld && CLocalPlayer::m_bIsHost;

    if (!eligible || ms_fMissionsPassed < 0.0f || missions < ms_fMissionsPassed || progress < ms_fProgressMade)
    {
        ms_fMissionsPassed = missions;
        ms_fProgressMade = progress;
        ms_bAutosavePending = ms_bAutosavePending && eligible;
        return;
    }

    if (missions > ms_fMissionsPassed || progress > ms_fProgressMade)
    {
        ms_fMissionsPassed = missions;
        ms_fProgressMade = progress;
        ms_bAutosavePending = true;
        ms_nAutosaveDueAt = GetTickCount() + kAutosaveDelayMs;
    }

    if (!ms_bAutosavePending || static_cast<int32_t>(GetTickCount() - ms_nAutosaveDueAt) < 0 || !CanAutosaveNow())
    {
        return;
    }

    ms_bAutosavePending = false;
    if (!CWorldSaveSlots::SaveWorldSlotNow())
    {
        CChat::AddMessage("%s{f07878}Autosave failed.", kTag);
    }
}

void CWorldSaveSync::ProcessSeed()
{
    if (!ms_bSeedPending || !ms_bServerSupportsWorld || !CLocalPlayer::m_bIsHost)
    {
        return;
    }
    if (static_cast<int32_t>(GetTickCount() - ms_nSeedDueAt) < 0 || !CanAutosaveNow())
    {
        return;
    }

    ms_bSeedPending = false;
    CChat::AddMessage("%s{d6dce8}Creating this world on the server...", kTag);
    if (!CWorldSaveSlots::SaveWorldSlotNow())
    {
        CChat::AddMessage("%s{f07878}Could not create the world. Save at a safehouse to create it.", kTag);
    }
}

void CWorldSaveSync::Process()
{
    if (!CNetwork::m_bAuthenticated)
    {
        ms_bServerSupportsWorld = false;
        ms_bAutosavePending = false;
        ms_bSeedPending = false;
        ResetProgressBaseline();
        return;
    }
    ProcessSeed();
    ProcessAutosave();
}
