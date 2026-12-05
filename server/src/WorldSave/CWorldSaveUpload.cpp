#include "WorldSave/CWorldSaveUpload.h"

#include "world_save.h"

bool CWorldSaveUpload::Begin(uint32_t baseRevision, uint32_t size, uint32_t crc)
{
    Reset();
    if (size == 0 || size > WorldSave::MAX_SIZE)
    {
        return false;
    }
    m_bActive = true;
    m_baseRevision = baseRevision;
    m_expectedSize = size;
    m_expectedCrc = crc;
    m_data.reserve(size);
    return true;
}

eWorldSaveChunkResult CWorldSaveUpload::AddChunk(uint32_t offset, const uint8_t* data, uint32_t length)
{
    if (!m_bActive || data == nullptr || length == 0 || length > WorldSave::CHUNK_SIZE)
    {
        Reset();
        return eWorldSaveChunkResult::REJECTED;
    }
    if (offset != m_data.size() || length > m_expectedSize - offset)
    {
        Reset();
        return eWorldSaveChunkResult::REJECTED;
    }

    m_data.insert(m_data.end(), data, data + length);
    if (m_data.size() < m_expectedSize)
    {
        return eWorldSaveChunkResult::PENDING;
    }
    return eWorldSaveChunkResult::COMPLETE;
}

bool CWorldSaveUpload::IsIntact() const
{
    if (!m_bActive || m_data.size() != m_expectedSize)
    {
        return false;
    }
    if (WorldSave::Crc32(m_data.data(), m_data.size()) != m_expectedCrc)
    {
        return false;
    }
    return WorldSave::IsGameSave(m_data.data(), m_data.size());
}

void CWorldSaveUpload::Reset()
{
    m_bActive = false;
    m_baseRevision = 0;
    m_expectedSize = 0;
    m_expectedCrc = 0;
    m_data.clear();
    m_data.shrink_to_fit();
}
