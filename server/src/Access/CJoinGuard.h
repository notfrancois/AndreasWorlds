#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "join_password.h"

enum class eJoinVerdict : uint8_t
{
    ADMITTED,
    WRONG_PASSWORD,
    THROTTLED
};

class CJoinGuard
{
public:
    static constexpr uint32_t MAX_FAILURES = 5;
    static constexpr uint32_t LOCKOUT_MS = 60000;
    static constexpr size_t MAX_TRACKED_SOURCES = 256;

    bool Configure(const std::string& password);
    bool IsRequired() const { return m_bRequired; }
    eJoinVerdict Submit(const void* peer, uint32_t source, const JoinPassword::Buffer& attempt, uint32_t now);
    bool IsAdmitted(const void* peer) const;
    void Forget(const void* peer);
    size_t TrackedSources() const { return m_failures.size(); }

    static uint32_t Now();

private:
    struct SFailures
    {
        uint32_t count = 0;
        uint32_t since = 0;
    };

    void MakeRoom(uint32_t now);

    bool m_bRequired = false;
    JoinPassword::Buffer m_password{};
    std::unordered_set<const void*> m_admitted;
    std::unordered_map<uint32_t, SFailures> m_failures;
};

CJoinGuard& GetJoinGuard();
