#pragma once

#include <cstdint>

#include "serialize.h"

struct WideText
{
    template <typename Stream>
    static bool Serialize(Stream& stream, wchar_t* text, int bufferSize)
    {
        int length = 0;
        if (Stream::IsWriting)
        {
            while (length < bufferSize - 1 && text[length] != L'\0')
            {
                length++;
            }
        }

        serialize_int(stream, length, 0, bufferSize - 1);
        serialize_align(stream);
        for (int i = 0; i < length; i++)
        {
            uint16_t unit = Stream::IsWriting ? static_cast<uint16_t>(text[i]) : 0;
            serialize_bytes(stream, reinterpret_cast<uint8_t*>(&unit), sizeof(unit));
            if (Stream::IsReading)
            {
                text[i] = static_cast<wchar_t>(unit);
            }
        }

        if (Stream::IsReading)
        {
            text[length] = L'\0';
        }
        return true;
    }
};
