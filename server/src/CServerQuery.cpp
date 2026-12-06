#include "stdafx.h"
#include "CServerQuery.h"
#include "WorldSave/CWorldSaveManager.h"
#include "Access/CJoinGuard.h"

void CServerQuery::Attach(ENetHost* pHost)
{
    pHost->intercept = Intercept;
}

bool CServerQuery::TakeReplyToken(uint32_t source)
{
    const uint32_t now = enet_time_get();
    if (now - ms_nWindowStart >= 1000)
    {
        ms_nWindowStart = now;
        ms_nTokens = ServerQuery::REPLIES_PER_SECOND;
        ms_repliesBySource.clear();
    }

    auto found = ms_repliesBySource.find(source);
    if (found == ms_repliesBySource.end())
    {
        if (ms_repliesBySource.size() >= ServerQuery::MAX_TRACKED_SOURCES)
        {
            return false;
        }
        found = ms_repliesBySource.emplace(source, 0).first;
    }
    if (found->second >= ServerQuery::REPLIES_PER_SOURCE || ms_nTokens == 0)
    {
        return false;
    }
    found->second++;
    ms_nTokens--;
    return true;
}

ServerQueryInfo CServerQuery::BuildInfo()
{
    ServerQueryInfo info{};
    info.version = semver_parse(ANDREASWORLDS_VERSION, nullptr);
    info.players = static_cast<uint8_t>(CNetworkPlayerManager::m_pPlayers.size());
    info.maxPlayers = static_cast<uint8_t>(Config::MAX_SERVER_PLAYERS);
    info.password = GetJoinGuard().IsRequired();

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
    if (!TakeReplyToken(pHost->receivedAddress.host))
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
