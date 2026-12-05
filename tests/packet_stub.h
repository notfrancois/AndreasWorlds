#pragma once

#include <cassert>
#include <cstdint>
#include <string>

class Packet;

class CPacketFactory
{
public:
    void RegisterPacket(Packet*) {}
};

inline CPacketFactory& GetPacketFactory()
{
    static CPacketFactory factory;
    return factory;
}
