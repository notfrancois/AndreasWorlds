#pragma once

#include <cstdint>
#include <vector>

enum class eWorldSaveChunkResult
{
    PENDING,
    COMPLETE,
    REJECTED
};

class CWorldSaveUpload
{
public:
    bool Begin(uint32_t baseRevision, uint32_t size, uint32_t crc);
    eWorldSaveChunkResult AddChunk(uint32_t offset, const uint8_t* data, uint32_t length);
    bool IsIntact() const;
    void Reset();

    bool IsActive() const { return m_bActive; }
    uint32_t GetBaseRevision() const { return m_baseRevision; }
    const std::vector<uint8_t>& GetData() const { return m_data; }

private:
    bool m_bActive = false;
    uint32_t m_baseRevision = 0;
    uint32_t m_expectedSize = 0;
    uint32_t m_expectedCrc = 0;
    std::vector<uint8_t> m_data;
};
