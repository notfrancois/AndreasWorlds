#pragma once

#include "network/packet.h"
#include "network/packet_types.h"
#include "serialize.h"
#include "world_save.h"

enum class eWorldSaveStatus : uint8_t
{
    READY,
    EMPTY,
    UNAVAILABLE,
    VERSION_MISMATCH,
    WRONG_PASSWORD,
    SEEDING,

    COUNT
};

inline eWorldSaveStatus WorldSaveStatusForDownload(eWorldSaveStatus status, bool hostOnline)
{
    return status == eWorldSaveStatus::EMPTY && hostOnline ? eWorldSaveStatus::SEEDING : status;
}

enum class eWorldSaveUploadResult : uint8_t
{
    ACCEPTED,
    NOT_HOST,
    STALE,
    INVALID,
    STORAGE_ERROR,

    COUNT
};

class WorldSaveRequestPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(WorldSaveRequestPacket, ePacketType::WORLD_SAVE_REQUEST, ePacketChannel::SYSTEM);

    uint32_t version = 0;

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        serialize_uint32(stream, version);
        return true;
    }
};

class WorldSaveInfoPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(WorldSaveInfoPacket, ePacketType::WORLD_SAVE_INFO, ePacketChannel::SYSTEM);

    eWorldSaveStatus status = eWorldSaveStatus::UNAVAILABLE;
    uint32_t revision = 0;
    uint32_t size = 0;
    uint32_t crc = 0;
    bool autosave = false;

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        int rawStatus = static_cast<int>(status);
        serialize_int(stream, rawStatus, 0, static_cast<int>(eWorldSaveStatus::COUNT) - 1);
        serialize_uint32(stream, revision);
        serialize_uint32(stream, size);
        serialize_uint32(stream, crc);
        serialize_bool(stream, autosave);

        if (Stream::IsReading)
        {
            status = static_cast<eWorldSaveStatus>(rawStatus);
            if (size > WorldSave::MAX_SIZE)
            {
                return false;
            }
        }
        return true;
    }
};

class WorldSaveChunkPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(WorldSaveChunkPacket, ePacketType::WORLD_SAVE_CHUNK, ePacketChannel::SYSTEM);

    uint32_t revision = 0;
    uint32_t offset = 0;
    int length = 0;
    uint8_t data[WorldSave::CHUNK_SIZE]{};

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        serialize_uint32(stream, revision);
        serialize_uint32(stream, offset);
        serialize_int(stream, length, 1, static_cast<int>(WorldSave::CHUNK_SIZE));

        if (Stream::IsReading && offset > WorldSave::MAX_SIZE - static_cast<uint32_t>(length))
        {
            return false;
        }

        serialize_bytes(stream, data, length);
        return true;
    }
};

class WorldSaveUploadBeginPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(WorldSaveUploadBeginPacket, ePacketType::WORLD_SAVE_UPLOAD_BEGIN, ePacketChannel::SYSTEM);

    uint32_t baseRevision = 0;
    uint32_t size = 0;
    uint32_t crc = 0;

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        serialize_uint32(stream, baseRevision);
        serialize_uint32(stream, size);
        serialize_uint32(stream, crc);

        if (Stream::IsReading && (size == 0 || size > WorldSave::MAX_SIZE))
        {
            return false;
        }
        return true;
    }
};

class WorldSaveUploadResultPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(WorldSaveUploadResultPacket, ePacketType::WORLD_SAVE_UPLOAD_RESULT, ePacketChannel::SYSTEM);

    eWorldSaveUploadResult result = eWorldSaveUploadResult::INVALID;
    uint32_t revision = 0;

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        int rawResult = static_cast<int>(result);
        serialize_int(stream, rawResult, 0, static_cast<int>(eWorldSaveUploadResult::COUNT) - 1);
        serialize_uint32(stream, revision);

        if (Stream::IsReading)
        {
            result = static_cast<eWorldSaveUploadResult>(rawResult);
        }
        return true;
    }
};
