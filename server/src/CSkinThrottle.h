#pragma once

#include <cstdint>

#include "network/skin_id.h"

class CSkinThrottle
{
public:
    static constexpr uint32_t INTERVAL_MS = 1000;

    void Submit(uint16_t model) { m_nWanted = model; }

    uint16_t Visible() const { return m_nVisible; }

    bool Take(uint32_t now, uint16_t& model)
    {
        if (m_nWanted == m_nVisible || (m_bChanged && now - m_nChangedAt < INTERVAL_MS))
        {
            return false;
        }

        m_nVisible = m_nWanted;
        m_nChangedAt = now;
        m_bChanged = true;
        model = m_nVisible;
        return true;
    }

private:
    uint16_t m_nWanted = SkinId::CJ;
    uint16_t m_nVisible = SkinId::CJ;
    uint32_t m_nChangedAt = 0;
    bool m_bChanged = false;
};
