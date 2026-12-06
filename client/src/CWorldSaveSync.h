#pragma once

#include <cstdint>
#include <vector>

class WorldSaveInfoPacket;
class WorldSaveUploadResultPacket;

class CWorldSaveSync
{
public:
    static void OnWorldLoaded(uint32_t revision, bool autosave, bool fromServer);
    static void OnServerInfo(const WorldSaveInfoPacket& info);
    static void OnUploadResult(const WorldSaveUploadResultPacket& result);
    static void OnLocalSave(const char* path);
    static void OnBecameHost();
    static void Process();

private:
    static void Upload(const std::vector<uint8_t>& data);
    static void ProcessAutosave();
    static void ProcessSeed();
    static bool CanAutosaveNow();
    static void ResetProgressBaseline();

    inline static bool ms_bServerSupportsWorld = false;
    inline static bool ms_bAutosave = false;
    inline static uint32_t ms_nLoadedRevision = 0;
    inline static uint32_t ms_nServerRevision = 0;
    inline static bool ms_bAutosavePending = false;
    inline static bool ms_bSeedPending = false;
    inline static uint32_t ms_nSeedDueAt = 0;
    inline static uint32_t ms_nAutosaveDueAt = 0;
    inline static float ms_fMissionsPassed = -1.0f;
    inline static float ms_fProgressMade = -1.0f;
    inline static uint32_t ms_nLastGameTime = 0;
};
