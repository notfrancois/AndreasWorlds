#pragma once

#include <cstdint>

#include "serialize.h"

struct SkinId
{
    static constexpr uint16_t CJ = 0;
    static constexpr uint16_t MAX = 288;

    template <typename Stream>
    static bool Serialize(Stream& stream, uint16_t& model)
    {
        serialize_int(stream, model, CJ, MAX);
        return true;
    }
};
