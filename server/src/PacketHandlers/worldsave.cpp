#include "stdafx.h"
#include "network/packet_handler.h"
#include "network/packets/worldsave.h"
#include "WorldSave/CWorldSaveManager.h"

PACKET_HANDLER(ePacketType::WORLD_SAVE_UPLOAD_BEGIN, WorldSaveUploadBeginPacket* pPacket, CNetworkPlayer* pNetworkPlayer)
{
    CWorldSaveManager::HandleUploadBegin(pNetworkPlayer, *pPacket);
}

PACKET_HANDLER(ePacketType::WORLD_SAVE_CHUNK, WorldSaveChunkPacket* pPacket, CNetworkPlayer* pNetworkPlayer)
{
    CWorldSaveManager::HandleUploadChunk(pNetworkPlayer, *pPacket);
}
