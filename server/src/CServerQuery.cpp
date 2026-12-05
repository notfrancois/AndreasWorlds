#include "stdafx.h"
#include "CServerQuery.h"
#include "WorldSave/CWorldSaveManager.h"

void CServerQuery::Attach(ENetHost* pHost)
{
    pHost->intercept = Intercept;
}

bool CServerQuery::TakeReplyToken()
{
    const uint32_t now = enet_time_get();
    if (now - ms_nWindowStart >= 1000)
    {
        ms_nWindowStart = now;
        ms_nTokens = ServerQuery::REPLIES_PER_SECOND;
    }
    if (ms_nTokens == 0)
    {
        return false;
    }
    ms_nTokens--;
    return true;
}

ServerQueryInfo CServerQuery::BuildInfo()
{
    ServerQueryInfo info{};
    info.version = semver_parse(COOPANDREAS_VERSION, nullptr);
    info.players = static_cast<uint8_t>(CNetworkPlayerManager::m_pPlayers.size());
    info.maxPlayers = static_cast<uint8_t>(Config::MAX_SERVER_PLAYERS);

    if (CNetworkPlayer* pHost = CNetworkPlayerManager::GetHost())
    {
        info.hostName = pHost->m_Name;
    }

    CWorldSaveManager::FillQuery(info);
    return info;
}

int ENET_CALLBACK CServerQuery::Intercept(ENetHost* pHost, ENetEvent*)
{
    uint32_t nonce = 0;
    if (!ServerQuery::ReadRequest(pHost->receivedData, pHost->receivedDataLength, nonce))
    {
        return 0;
    }
    if (!TakeReplyToken())
    {
        return 1;
    }

    uint8_t buffer[ServerQuery::MAX_RESPONSE_SIZE];
    ENetBuffer reply{};
    reply.data = buffer;
    reply.dataLength = ServerQuery::WriteResponse(nonce, BuildInfo(), buffer);
    enet_socket_send(pHost->socket, &pHost->receivedAddress, &reply, 1);
    return 1;
}
