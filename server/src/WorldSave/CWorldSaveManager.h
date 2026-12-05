#pragma once

#include <unordered_map>

#include "enet/enet.h"
#include "network/packets/worldsave.h"
#include "server_query.h"
#include "WorldSave/CWorldSaveStore.h"
#include "WorldSave/CWorldSaveUpload.h"

class CNetworkPlayer;

class CWorldSaveManager
{
public:
    static void Init(const std::filesystem::path& serverDir);
    static void HandleDownloadRequest(ENetPeer* pPeer, const WorldSaveRequestPacket& request);
    static void HandleUploadBegin(CNetworkPlayer* pPlayer, const WorldSaveUploadBeginPacket& packet);
    static void HandleUploadChunk(CNetworkPlayer* pPlayer, const WorldSaveChunkPacket& packet);
    static void OnPlayerJoined(CNetworkPlayer* pPlayer);
    static void OnPlayerLeft(CNetworkPlayer* pPlayer);
    static void FillQuery(ServerQueryInfo& info);

private:
    static WorldSaveInfoPacket BuildInfo();
    static void SendResult(CNetworkPlayer* pPlayer, eWorldSaveUploadResult result);
    static void Commit(CNetworkPlayer* pPlayer, CWorldSaveUpload& upload);

    inline static CWorldSaveStore ms_store;
    inline static std::string ms_sWorldName;
    inline static bool ms_bAvailable = false;
    inline static bool ms_bAutosave = true;
    inline static std::unordered_map<CNetworkPlayer*, CWorldSaveUpload> ms_uploads;
};
