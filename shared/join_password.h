#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

struct JoinPassword
{
    static constexpr size_t MAX_LENGTH = 32;

    using Buffer = char[MAX_LENGTH + 1];

    static bool IsValid(const std::string& value)
    {
        if (value.empty() || value.size() > MAX_LENGTH)
        {
            return false;
        }
        for (const char c : value)
        {
            if (c < '!' || c > '~')
            {
                return false;
            }
        }
        return true;
    }

    static void Normalize(Buffer& buffer)
    {
        buffer[MAX_LENGTH] = '\0';
        bool ended = false;
        for (char& c : buffer)
        {
            ended = ended || c == '\0';
            if (ended)
            {
                c = '\0';
            }
        }
    }

    static void Copy(const std::string& value, Buffer& buffer)
    {
        for (size_t i = 0; i < sizeof(Buffer); i++)
        {
            buffer[i] = i < value.size() && i < MAX_LENGTH ? value[i] : '\0';
        }
    }

    static bool Matches(const Buffer& expected, const Buffer& attempt)
    {
        uint8_t difference = 0;
        for (size_t i = 0; i < sizeof(Buffer); i++)
        {
            difference |= static_cast<uint8_t>(expected[i] ^ attempt[i]);
        }
        return difference == 0;
    }
};
