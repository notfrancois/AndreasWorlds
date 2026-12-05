#include "stdafx.h"
#include "network/packet_handler.h"
#include "network/packets/worldsave.h"
#include "WorldSave/CWorldSaveManager.h"

PACKET_HANDLER(ePacketType::WORLD_SAVE_UPLOAD_BEGIN, WorldSaveUploadBeginPacket* pPacket, CNetworkPlayer* pPlayer)
{
    CWorldSaveManager::HandleUploadBegin(pPlayer, *pPacket);
}

PACKET_HANDLER(ePacketType::WORLD_SAVE_CHUNK, WorldSaveChunkPacket* pPacket, CNetworkPlayer* pPlayer)
{
    CWorldSaveManager::HandleUploadChunk(pPlayer, *pPacket);
}
