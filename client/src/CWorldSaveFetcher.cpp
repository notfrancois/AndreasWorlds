#include "stdafx.h"
#include "CWorldSaveFetcher.h"
#include "network/packets/worldsave.h"
#include "network/packets/access.h"
#include "CLaunchArgs.h"
#include "../shared/semver.h"

void CWorldSaveFetcher::Start(const char* host, uint16_t port)
{
    Cancel();
    {
        std::lock_guard<std::mutex> lock(ms_dataMutex);
        ms_data.clear();
    }
    ms_sHost = host;
    ms_nPort = port;
    ms_nReceived = 0;
    ms_nTotal = 0;
    ms_nRevision = 0;
    ms_bAutosave = false;
    ms_nExpectedCrc = 0;
    ms_bInfoReceived = false;
    ms_bConnected = false;
    ms_state = eWorldFetchState::RUNNING;
    ms_thread.Start(Run);
}

void CWorldSaveFetcher::Cancel()
{
    ms_thread.Stop(2000);
    if (ms_state == eWorldFetchState::RUNNING)
    {
        ms_state = eWorldFetchState::IDLE;
    }
}

std::vector<uint8_t> CWorldSaveFetcher::TakeData()
{
    std::lock_guard<std::mutex> lock(ms_dataMutex);
    std::vector<uint8_t> data = std::move(ms_data);
    ms_data.clear();
    return data;
}

void CWorldSaveFetcher::Finish(eWorldFetchState state)
{
    if (ms_state == eWorldFetchState::RUNNING)
    {
        ms_state = state;
    }
}

eWorldFetchState CWorldSaveFetcher::GetFailureState()
{
    if (ms_bConnected && !ms_bInfoReceived)
    {
        return eWorldFetchState::UNSUPPORTED;
    }
    return eWorldFetchState::FAILED;
}

static void SendSystemPacket(ENetPeer* pPeer, Packet& packet)
{
    uint8_t buffer[64]{};
    serialize::WriteStream stream(buffer, sizeof(buffer));

    uint16_t packetType = static_cast<uint16_t>(packet.GetType());
    stream.SerializeBits(packetType, 16);
    packet.SerializeWrite(stream);
    stream.Flush();

    ENetPacket* pPacket = enet_packet_create(stream.GetData(), stream.GetBytesProcessed(), ENET_PACKET_FLAG_RELIABLE);
    if (pPacket != nullptr)
    {
        enet_peer_send(pPeer, static_cast<uint8_t>(ePacketChannel::SYSTEM), pPacket);
    }
}

void CWorldSaveFetcher::SendRequest(ENetPeer* pPeer)
{
    const std::string password = CLaunchArgs::PasswordFor(ms_sHost, ms_nPort);
    if (!password.empty())
    {
        JoinPasswordPacket passwordPacket{};
        JoinPassword::Copy(password, passwordPacket.password);
        SendSystemPacket(pPeer, passwordPacket);
    }

    WorldSaveRequestPacket request{};
    request.version = semver_parse(ANDREASWORLDS_VERSION, nullptr);
    SendSystemPacket(pPeer, request);
}

void CWorldSaveFetcher::HandleInfo(serialize::ReadStream& stream)
{
    WorldSaveInfoPacket info{};
    if (!info.SerializeRead(stream))
    {
        Finish(eWorldFetchState::FAILED);
        return;
    }

    ms_bInfoReceived = true;
    ms_nRevision = info.revision;
    ms_bAutosave = info.autosave;

    switch (info.status)
    {
        case eWorldSaveStatus::READY:
        {
            if (info.size == 0)
            {
                Finish(eWorldFetchState::FAILED);
                return;
            }
            ms_nTotal = info.size;
            ms_nExpectedCrc = info.crc;
            std::lock_guard<std::mutex> lock(ms_dataMutex);
            ms_data.reserve(info.size);
            break;
        }
        case eWorldSaveStatus::EMPTY:
            Finish(eWorldFetchState::EMPTY);
            break;
        case eWorldSaveStatus::VERSION_MISMATCH:
            Finish(eWorldFetchState::VERSION_MISMATCH);
            break;
        case eWorldSaveStatus::WRONG_PASSWORD:
            Finish(eWorldFetchState::WRONG_PASSWORD);
            break;
        case eWorldSaveStatus::SEEDING:
            Finish(eWorldFetchState::SEEDING);
            break;
        default:
            Finish(eWorldFetchState::UNAVAILABLE);
            break;
    }
}

void CWorldSaveFetcher::HandleChunk(serialize::ReadStream& stream)
{
    if (ms_nTotal == 0)
    {
        return;
    }

    WorldSaveChunkPacket chunk{};
    if (!chunk.SerializeRead(stream) || chunk.revision != ms_nRevision)
    {
        Finish(eWorldFetchState::FAILED);
        return;
    }

    const uint32_t length = static_cast<uint32_t>(chunk.length);
    if (chunk.offset != ms_nReceived || length > ms_nTotal - ms_nReceived)
    {
        Finish(eWorldFetchState::FAILED);
        return;
    }

    std::lock_guard<std::mutex> lock(ms_dataMutex);
    ms_data.insert(ms_data.end(), chunk.data, chunk.data + length);
    ms_nReceived += length;

    if (ms_nReceived < ms_nTotal)
    {
        return;
    }

    const bool crcMatches = WorldSave::Crc32(ms_data.data(), ms_data.size()) == ms_nExpectedCrc;
    const bool isGameSave = WorldSave::IsGameSave(ms_data.data(), ms_data.size());
    Finish(crcMatches && isGameSave ? eWorldFetchState::READY : eWorldFetchState::FAILED);
}

void CWorldSaveFetcher::HandlePacket(const uint8_t* data, size_t size)
{
    serialize::ReadStream stream(data, static_cast<int>(size));
    uint32_t packetType = 0;
    if (!stream.SerializeBits(packetType, 16))
    {
        return;
    }

    if (static_cast<ePacketType>(packetType) == ePacketType::WORLD_SAVE_INFO)
    {
        HandleInfo(stream);
    }
    else if (static_cast<ePacketType>(packetType) == ePacketType::WORLD_SAVE_CHUNK)
    {
        HandleChunk(stream);
    }
}

DWORD WINAPI CWorldSaveFetcher::Run(LPVOID)
{
    if (enet_initialize() != 0)
    {
        Finish(eWorldFetchState::FAILED);
        return 0;
    }

    const int channels = static_cast<int>(ePacketChannel::COUNT);
    const uint32_t version = semver_parse(ANDREASWORLDS_VERSION, nullptr);
    ENetHost* pHost = enet_host_create(nullptr, 1, channels, 0, 0);
    ENetPeer* pPeer = nullptr;
    if (pHost != nullptr)
    {
        ENetAddress address{};
        enet_address_set_host(&address, ms_sHost.c_str());
        address.port = ms_nPort;
        pPeer = enet_host_connect(pHost, &address, channels, version);
    }

    if (pPeer == nullptr)
    {
        Finish(eWorldFetchState::FAILED);
    }

    DWORD lastActivity = GetTickCount();
    ENetEvent event{};
    while (ms_state == eWorldFetchState::RUNNING && !ms_thread.IsStopRequested())
    {
        if (GetTickCount() - lastActivity > WorldSave::FETCH_TIMEOUT_MS)
        {
            Finish(GetFailureState());
            break;
        }

        while (ms_state == eWorldFetchState::RUNNING && enet_host_service(pHost, &event, 50) > 0)
        {
            lastActivity = GetTickCount();
            if (event.type == ENET_EVENT_TYPE_CONNECT)
            {
                ms_bConnected = true;
                SendRequest(pPeer);
            }
            else if (event.type == ENET_EVENT_TYPE_RECEIVE)
            {
                HandlePacket(event.packet->data, event.packet->dataLength);
                enet_packet_destroy(event.packet);
            }
            else if (event.type == ENET_EVENT_TYPE_DISCONNECT)
            {
                pPeer = nullptr;
                Finish(GetFailureState());
            }
        }
    }

    if (pPeer != nullptr)
    {
        enet_peer_disconnect_now(pPeer, 0);
    }
    if (pHost != nullptr)
    {
        enet_host_flush(pHost);
        enet_host_destroy(pHost);
    }
    enet_deinitialize();
    Finish(eWorldFetchState::IDLE);
    return 0;
}
