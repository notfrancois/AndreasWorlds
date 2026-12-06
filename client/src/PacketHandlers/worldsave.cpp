#include "stdafx.h"
#include "network/packets/worldsave.h"
#include "CWorldSaveSync.h"

PACKET_HANDLER(ePacketType::WORLD_SAVE_INFO, WorldSaveInfoPacket* pPacket)
{
    CWorldSaveSync::OnServerInfo(*pPacket);
    CJoinGate::Open();
}

PACKET_HANDLER(ePacketType::WORLD_SAVE_UPLOAD_RESULT, WorldSaveUploadResultPacket* pPacket)
{
    CWorldSaveSync::OnUploadResult(*pPacket);
}
