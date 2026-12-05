#pragma once

#include "join_password.h"
#include "network/packet.h"
#include "network/packet_types.h"
#include "serialize.h"

class JoinPasswordPacket : public Packet
{
public:
    DEFINE_PACKET_TYPE(JoinPasswordPacket, ePacketType::JOIN_PASSWORD, ePacketChannel::SYSTEM);

    JoinPassword::Buffer password{};

private:
    template <typename Stream>
    bool Serialize(Stream& stream)
    {
        serialize_bytes(stream, reinterpret_cast<uint8_t*>(password), sizeof(password));
        if (Stream::IsReading)
        {
            JoinPassword::Normalize(password);
        }
        return true;
    }
};
