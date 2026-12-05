#include "Access/CJoinGuard.h"

#include <algorithm>
#include <chrono>
#include <iterator>

bool CJoinGuard::Configure(const std::string& password)
{
    m_admitted.clear();
    m_failures.clear();
    JoinPassword::Copy(std::string(), m_password);
    m_bRequired = false;

    if (password.empty())
    {
        return true;
    }
    if (!JoinPassword::IsValid(password))
    {
        return false;
    }

    JoinPassword::Copy(password, m_password);
    m_bRequired = true;
    return true;
}

eJoinVerdict CJoinGuard::Submit(const void* peer, uint32_t source, const JoinPassword::Buffer& attempt, uint32_t now)
{
    if (!m_bRequired)
    {
        return eJoinVerdict::ADMITTED;
    }

    auto entry = m_failures.find(source);
    if (entry != m_failures.end() && now - entry->second.since >= LOCKOUT_MS)
    {
        m_failures.erase(entry);
        entry = m_failures.end();
    }
    if (entry != m_failures.end() && entry->second.count >= MAX_FAILURES)
    {
        return eJoinVerdict::THROTTLED;
    }

    if (JoinPassword::Matches(m_password, attempt))
    {
        if (entry != m_failures.end())
        {
            m_failures.erase(entry);
        }
        m_admitted.insert(peer);
        return eJoinVerdict::ADMITTED;
    }

    if (entry == m_failures.end())
    {
        MakeRoom(now);
        entry = m_failures.emplace(source, SFailures{0, now}).first;
    }
    entry->second.count++;
    return eJoinVerdict::WRONG_PASSWORD;
}

bool CJoinGuard::IsAdmitted(const void* peer) const
{
    return !m_bRequired || m_admitted.count(peer) != 0;
}

void CJoinGuard::Forget(const void* peer)
{
    m_admitted.erase(peer);
}

void CJoinGuard::MakeRoom(uint32_t now)
{
    if (m_failures.size() < MAX_TRACKED_SOURCES)
    {
        return;
    }

    for (auto it = m_failures.begin(); it != m_failures.end();)
    {
        it = now - it->second.since >= LOCKOUT_MS ? m_failures.erase(it) : std::next(it);
    }
    if (m_failures.size() < MAX_TRACKED_SOURCES)
    {
        return;
    }

    const auto oldest = std::max_element(m_failures.begin(), m_failures.end(),
        [now](const auto& a, const auto& b) { return now - a.second.since < now - b.second.since; });
    m_failures.erase(oldest);
}

uint32_t CJoinGuard::Now()
{
    const auto elapsed = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
}

CJoinGuard& GetJoinGuard()
{
    static CJoinGuard guard;
    return guard;
}
