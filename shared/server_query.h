#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

struct ServerQueryInfo
{
    uint32_t version = 0;
    uint8_t players = 0;
    uint8_t maxPlayers = 0;
    uint8_t worldStatus = 0;
    bool autosave = false;
    bool password = false;
    uint32_t revision = 0;
    int64_t savedAt = 0;
    std::string hostName;
    std::string worldName;
    std::string savedBy;
};

struct ServerQuery
{
    static constexpr char REQUEST_MAGIC[8] = {'C', 'O', 'O', 'P', 'A', 'N', 'D', 'Q'};
    static constexpr char RESPONSE_MAGIC[8] = {'C', 'O', 'O', 'P', 'A', 'N', 'D', 'R'};
    static constexpr size_t MAGIC_SIZE = sizeof(REQUEST_MAGIC);
    static constexpr size_t REQUEST_SIZE = 64;
    static constexpr size_t MAX_TEXT = 32;
    static constexpr size_t FIXED_RESPONSE_SIZE = MAGIC_SIZE + 4 + 4 + 4 + 4 + 8;
    static constexpr size_t MAX_RESPONSE_SIZE = FIXED_RESPONSE_SIZE + 3 * (1 + MAX_TEXT);
    static constexpr uint32_t REPLIES_PER_SECOND = 32;
    static constexpr uint8_t REPLIES_PER_SOURCE = 4;
    static constexpr size_t MAX_TRACKED_SOURCES = 256;
    static constexpr uint8_t FLAG_AUTOSAVE = 1;
    static constexpr uint8_t FLAG_PASSWORD = 2;

    static size_t WriteRequest(uint32_t nonce, uint8_t* out)
    {
        std::memset(out, 0, REQUEST_SIZE);
        std::memcpy(out, REQUEST_MAGIC, MAGIC_SIZE);
        PutU32(out + MAGIC_SIZE, nonce);
        return REQUEST_SIZE;
    }

    static bool ReadRequest(const uint8_t* data, size_t size, uint32_t& nonce)
    {
        if (data == nullptr || size != REQUEST_SIZE || std::memcmp(data, REQUEST_MAGIC, MAGIC_SIZE) != 0)
        {
            return false;
        }
        nonce = GetU32(data + MAGIC_SIZE);
        return true;
    }

    static size_t WriteResponse(uint32_t nonce, const ServerQueryInfo& info, uint8_t* out)
    {
        size_t at = 0;
        std::memcpy(out, RESPONSE_MAGIC, MAGIC_SIZE);
        at += MAGIC_SIZE;
        PutU32(out + at, nonce);
        at += 4;
        PutU32(out + at, info.version);
        at += 4;
        out[at++] = info.players;
        out[at++] = info.maxPlayers;
        out[at++] = info.worldStatus;
        out[at++] = static_cast<uint8_t>((info.autosave ? FLAG_AUTOSAVE : 0) | (info.password ? FLAG_PASSWORD : 0));
        PutU32(out + at, info.revision);
        at += 4;
        PutU64(out + at, static_cast<uint64_t>(info.savedAt));
        at += 8;
        at += PutText(out + at, info.hostName);
        at += PutText(out + at, info.worldName);
        at += PutText(out + at, info.savedBy);
        return at;
    }

    static bool ReadResponse(const uint8_t* data, size_t size, uint32_t& nonce, ServerQueryInfo& info)
    {
        if (data == nullptr || size < FIXED_RESPONSE_SIZE + 3 || size > MAX_RESPONSE_SIZE)
        {
            return false;
        }
        if (std::memcmp(data, RESPONSE_MAGIC, MAGIC_SIZE) != 0)
        {
            return false;
        }

        size_t at = MAGIC_SIZE;
        nonce = GetU32(data + at);
        at += 4;
        info.version = GetU32(data + at);
        at += 4;
        info.players = data[at++];
        info.maxPlayers = data[at++];
        info.worldStatus = data[at++];
        info.autosave = (data[at] & FLAG_AUTOSAVE) != 0;
        info.password = (data[at++] & FLAG_PASSWORD) != 0;
        info.revision = GetU32(data + at);
        at += 4;
        info.savedAt = static_cast<int64_t>(GetU64(data + at));
        at += 8;

        return GetText(data, size, at, info.hostName) && GetText(data, size, at, info.worldName) &&
               GetText(data, size, at, info.savedBy) && at == size;
    }

private:
    static void PutU32(uint8_t* out, uint32_t value)
    {
        for (int i = 0; i < 4; i++)
        {
            out[i] = static_cast<uint8_t>(value >> (8 * i));
        }
    }

    static void PutU64(uint8_t* out, uint64_t value)
    {
        for (int i = 0; i < 8; i++)
        {
            out[i] = static_cast<uint8_t>(value >> (8 * i));
        }
    }

    static uint32_t GetU32(const uint8_t* in)
    {
        uint32_t value = 0;
        for (int i = 3; i >= 0; i--)
        {
            value = (value << 8) | in[i];
        }
        return value;
    }

    static uint64_t GetU64(const uint8_t* in)
    {
        uint64_t value = 0;
        for (int i = 7; i >= 0; i--)
        {
            value = (value << 8) | in[i];
        }
        return value;
    }

    static size_t PutText(uint8_t* out, const std::string& text)
    {
        const size_t length = text.size() < MAX_TEXT ? text.size() : MAX_TEXT;
        out[0] = static_cast<uint8_t>(length);
        std::memcpy(out + 1, text.data(), length);
        return 1 + length;
    }

    static bool GetText(const uint8_t* data, size_t size, size_t& at, std::string& text)
    {
        if (at >= size)
        {
            return false;
        }
        const size_t length = data[at];
        if (length > MAX_TEXT || length > size - at - 1)
        {
            return false;
        }
        text.assign(reinterpret_cast<const char*>(data + at + 1), length);
        at += 1 + length;
        return true;
    }
};
