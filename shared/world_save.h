#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

struct WorldSave
{
    static constexpr uint32_t MAX_SIZE = 512 * 1024;
    static constexpr uint32_t CHUNK_SIZE = 4096;
    static constexpr uint32_t FETCH_TIMEOUT_MS = 8000;
    static constexpr uint16_t FETCH_PEERS = 2;
    static constexpr int WORLD_SLOT = 7;

    static uint32_t Crc32(const uint8_t* data, size_t size)
    {
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < size; i++)
        {
            crc ^= data[i];
            for (int bit = 0; bit < 8; bit++)
            {
                crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
            }
        }
        return ~crc;
    }

    static uint32_t ReadStoredChecksum(const uint8_t* tail)
    {
        uint32_t stored = 0;
        for (int i = 3; i >= 0; i--)
        {
            stored = (stored << 8) | tail[i];
        }
        return stored;
    }

    static bool IsGameSave(const uint8_t* data, size_t size)
    {
        static constexpr char kBlockTag[] = "BLOCK";
        static constexpr size_t kTagLength = sizeof(kBlockTag) - 1;

        if (data == nullptr || size <= kTagLength + sizeof(uint32_t) || size > MAX_SIZE)
        {
            return false;
        }
        if (memcmp(data, kBlockTag, kTagLength) != 0)
        {
            return false;
        }

        uint32_t sum = 0;
        const size_t payload = size - sizeof(uint32_t);
        for (size_t i = 0; i < payload; i++)
        {
            sum += data[i];
        }
        return sum == ReadStoredChecksum(data + payload);
    }
};
