#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct SWorldSaveMeta
{
    uint32_t revision = 0;
    uint32_t size = 0;
    uint32_t crc = 0;
    std::string savedBy;
    int64_t savedAt = 0;
};

class CWorldSaveStore
{
public:
    static bool IsValidWorldName(const std::string& name);

    bool Open(const std::filesystem::path& worldsRoot, const std::string& name, uint32_t backupsToKeep);
    bool Commit(const std::vector<uint8_t>& data, const std::string& savedBy, int64_t savedAt);

    bool HasSave() const { return !m_data.empty(); }
    const std::vector<uint8_t>& GetData() const { return m_data; }
    const SWorldSaveMeta& GetMeta() const { return m_meta; }
    const std::filesystem::path& GetDirectory() const { return m_directory; }

private:
    bool LoadMeta();
    bool WriteMeta(const SWorldSaveMeta& meta) const;
    bool Backup(uint32_t revision) const;
    void PruneBackups() const;

    std::filesystem::path m_directory;
    uint32_t m_backupsToKeep = 0;
    std::vector<uint8_t> m_data;
    SWorldSaveMeta m_meta;
};
