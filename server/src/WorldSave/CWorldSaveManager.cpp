#include "stdafx.h"
#include "WorldSave/CWorldSaveManager.h"

#include <ctime>

void CWorldSaveManager::Init(const std::filesystem::path& serverDir)
{
    const std::string name = CConfigManager::GetConfigWorldName();
    ms_sWorldName = name;
    ms_bAutosave = CConfigManager::GetConfigWorldAutosave();
    ms_bAvailable = ms_store.Open(serverDir / "worlds", name, CConfigManager::GetConfigWorldBackups());

    if (!ms_bAvailable)
    {
        logger::error("World '%s' could not be opened; world saves are disabled", name.c_str());
        return;
    }

    const SWorldSaveMeta& meta = ms_store.GetMeta();
    if (ms_store.HasSave())
    {
        logger::info("World '%s' revision %u (%u bytes, saved by %s)", name.c_str(), meta.revision, meta.size,
            meta.savedBy.empty() ? "unknown" : meta.savedBy.c_str());
    }
    else
    {
        logger::info("World '%s' is empty; the first host save creates it", name.c_str());
    }
}

WorldSaveInfoPacket CWorldSaveManager::BuildInfo()
{
    WorldSaveInfoPacket info{};
    info.autosave = ms_bAutosave;
    if (!ms_bAvailable)
    {
        info.status = eWorldSaveStatus::UNAVAILABLE;
        return info;
    }

    const SWorldSaveMeta& meta = ms_store.GetMeta();
    info.revision = meta.revision;
    if (!ms_store.HasSave())
    {
        info.status = eWorldSaveStatus::EMPTY;
        return info;
    }

    info.status = eWorldSaveStatus::READY;
    info.size = meta.size;
    info.crc = meta.crc;
    return info;
}

void CWorldSaveManager::FillQuery(ServerQueryInfo& info)
{
    const WorldSaveInfoPacket world = BuildInfo();
    const SWorldSaveMeta& meta = ms_store.GetMeta();
    info.worldName = ms_sWorldName;
    info.worldStatus = static_cast<uint8_t>(world.status);
    info.autosave = world.autosave;
    info.revision = world.revision;
    info.savedAt = meta.savedAt;
    info.savedBy = meta.savedBy;
}

void CWorldSaveManager::HandleDownloadRequest(ENetPeer* pPeer, const WorldSaveRequestPacket& request)
{
    if (pPeer->data == &ms_store)
    {
        return;
    }
    pPeer->data = &ms_store;

    WorldSaveInfoPacket info = BuildInfo();
    info.status = WorldSaveStatusForDownload(info.status, CNetworkPlayerManager::GetHost() != nullptr);
    if (request.version != semver_parse(ANDREASWORLDS_VERSION, nullptr))
    {
        info = WorldSaveInfoPacket{};
        info.status = eWorldSaveStatus::VERSION_MISMATCH;
    }

    GetPacketFactory().SendPacketNoAuth_ENet(info, pPeer);

    if (info.status == eWorldSaveStatus::READY)
    {
        const std::vector<uint8_t>& data = ms_store.GetData();
        WorldSaveChunkPacket chunk{};
        chunk.revision = info.revision;
        for (uint32_t offset = 0; offset < data.size(); offset += WorldSave::CHUNK_SIZE)
        {
            const uint32_t remaining = static_cast<uint32_t>(data.size()) - offset;
            chunk.offset = offset;
            chunk.length = static_cast<int>(std::min(remaining, WorldSave::CHUNK_SIZE));
            memcpy(chunk.data, data.data() + offset, chunk.length);
            GetPacketFactory().SendPacketNoAuth_ENet(chunk, pPeer);
        }
    }

    enet_peer_disconnect_later(pPeer, 0);
}

void CWorldSaveManager::OnPlayerJoined(CNetworkPlayer* pPlayer)
{
    WorldSaveInfoPacket info = BuildInfo();
    GetPacketFactory().Send(info, pPlayer);
}

void CWorldSaveManager::OnPlayerLeft(CNetworkPlayer* pPlayer)
{
    ms_uploads.erase(pPlayer);
}

void CWorldSaveManager::SendResult(CNetworkPlayer* pPlayer, eWorldSaveUploadResult result)
{
    WorldSaveUploadResultPacket packet{};
    packet.result = result;
    packet.revision = ms_store.GetMeta().revision;
    GetPacketFactory().Send(packet, pPlayer);
}

void CWorldSaveManager::HandleUploadBegin(CNetworkPlayer* pPlayer, const WorldSaveUploadBeginPacket& packet)
{
    ms_uploads.erase(pPlayer);

    if (!ms_bAvailable)
    {
        SendResult(pPlayer, eWorldSaveUploadResult::STORAGE_ERROR);
        return;
    }
    if (!pPlayer->m_bIsHost)
    {
        SendResult(pPlayer, eWorldSaveUploadResult::NOT_HOST);
        return;
    }
    if (packet.baseRevision != ms_store.GetMeta().revision)
    {
        SendResult(pPlayer, eWorldSaveUploadResult::STALE);
        return;
    }

    CWorldSaveUpload upload{};
    if (!upload.Begin(packet.baseRevision, packet.size, packet.crc))
    {
        SendResult(pPlayer, eWorldSaveUploadResult::INVALID);
        return;
    }
    ms_uploads[pPlayer] = std::move(upload);
}

void CWorldSaveManager::HandleUploadChunk(CNetworkPlayer* pPlayer, const WorldSaveChunkPacket& packet)
{
    auto it = ms_uploads.find(pPlayer);
    if (it == ms_uploads.end())
    {
        return;
    }

    CWorldSaveUpload& upload = it->second;
    const eWorldSaveChunkResult result =
        upload.AddChunk(packet.offset, packet.data, static_cast<uint32_t>(packet.length));

    if (result == eWorldSaveChunkResult::REJECTED)
    {
        ms_uploads.erase(it);
        SendResult(pPlayer, eWorldSaveUploadResult::INVALID);
        return;
    }
    if (result == eWorldSaveChunkResult::COMPLETE)
    {
        Commit(pPlayer, upload);
        ms_uploads.erase(pPlayer);
    }
}

void CWorldSaveManager::Commit(CNetworkPlayer* pPlayer, CWorldSaveUpload& upload)
{
    if (!pPlayer->m_bIsHost)
    {
        SendResult(pPlayer, eWorldSaveUploadResult::NOT_HOST);
        return;
    }
    if (upload.GetBaseRevision() != ms_store.GetMeta().revision)
    {
        SendResult(pPlayer, eWorldSaveUploadResult::STALE);
        return;
    }
    if (!upload.IsIntact())
    {
        SendResult(pPlayer, eWorldSaveUploadResult::INVALID);
        return;
    }
    if (!ms_store.Commit(upload.GetData(), pPlayer->m_Name, static_cast<int64_t>(std::time(nullptr))))
    {
        logger::error("World save from %s could not be written", pPlayer->m_Name);
        SendResult(pPlayer, eWorldSaveUploadResult::STORAGE_ERROR);
        return;
    }

    logger::info("World saved by %s, revision %u", pPlayer->m_Name, ms_store.GetMeta().revision);
    SendResult(pPlayer, eWorldSaveUploadResult::ACCEPTED);

    WorldSaveInfoPacket info = BuildInfo();
    GetPacketFactory().SendToAll(info);
}
