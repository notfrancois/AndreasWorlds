#include "WorldSave/CWorldSaveStore.h"

#include <algorithm>
#include <exception>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

#include "world_save.h"

namespace fs = std::filesystem;

static const char* const kSaveFile = "world.b";
static const char* const kMetaFile = "world.ini";
static const char* const kBackupDir = "backups";

static bool ReadFile(const fs::path& path, std::vector<uint8_t>& out)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad();
}

static bool WriteFileAtomically(const fs::path& path, const char* data, size_t size)
{
    fs::path temp = path;
    temp += ".tmp";
    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file)
        {
            return false;
        }
        file.write(data, static_cast<std::streamsize>(size));
        file.flush();
        if (!file)
        {
            return false;
        }
    }
    std::error_code ec;
    fs::rename(temp, path, ec);
    if (ec)
    {
        fs::remove(temp, ec);
        return false;
    }
    return true;
}

static bool IsDigits(const std::string& text)
{
    if (text.empty() || text.size() > 9)
    {
        return false;
    }
    for (char c : text)
    {
        if (c < '0' || c > '9')
        {
            return false;
        }
    }
    return true;
}

static bool ParseBackupRevision(const fs::path& path, uint32_t& revision)
{
    const std::string name = path.filename().string();
    const std::string prefix = "world-";
    const std::string suffix = ".b";
    if (name.size() <= prefix.size() + suffix.size())
    {
        return false;
    }
    if (name.compare(0, prefix.size(), prefix) != 0)
    {
        return false;
    }
    if (name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0)
    {
        return false;
    }
    const std::string digits = name.substr(prefix.size(), name.size() - prefix.size() - suffix.size());
    if (!IsDigits(digits))
    {
        return false;
    }
    revision = static_cast<uint32_t>(std::stoul(digits));
    return true;
}

static std::string Trim(const std::string& text)
{
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return std::string();
    }
    const size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

static std::vector<std::pair<uint32_t, fs::path>> ListBackups(const fs::path& directory)
{
    std::vector<std::pair<uint32_t, fs::path>> backups;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(directory / kBackupDir, ec))
    {
        uint32_t revision = 0;
        if (entry.is_regular_file(ec) && ParseBackupRevision(entry.path(), revision))
        {
            backups.emplace_back(revision, entry.path());
        }
    }
    std::sort(backups.begin(), backups.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    return backups;
}

bool CWorldSaveStore::IsValidWorldName(const std::string& name)
{
    if (name.empty() || name.size() > 32)
    {
        return false;
    }
    for (char c : name)
    {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        const bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && c != '_' && c != '-')
        {
            return false;
        }
    }
    return true;
}

static bool IsUsableSave(const std::vector<uint8_t>& data, bool checkCrc, uint32_t expectedCrc)
{
    if (!WorldSave::IsGameSave(data.data(), data.size()))
    {
        return false;
    }
    return !checkCrc || WorldSave::Crc32(data.data(), data.size()) == expectedCrc;
}

bool CWorldSaveStore::Open(const fs::path& worldsRoot, const std::string& name, uint32_t backupsToKeep)
{
    if (!IsValidWorldName(name))
    {
        return false;
    }

    m_directory = worldsRoot / name;
    m_backupsToKeep = backupsToKeep;
    m_data.clear();
    m_meta = SWorldSaveMeta{};

    std::error_code ec;
    fs::create_directories(m_directory / kBackupDir, ec);
    if (ec)
    {
        return false;
    }

    const bool checkCrc = LoadMeta() && m_meta.crc != 0;
    std::vector<uint8_t> data;
    if (ReadFile(m_directory / kSaveFile, data) && IsUsableSave(data, checkCrc, m_meta.crc))
    {
        m_data = std::move(data);
        m_meta.size = static_cast<uint32_t>(m_data.size());
        m_meta.crc = WorldSave::Crc32(m_data.data(), m_data.size());
        return true;
    }

    for (const auto& [revision, path] : ListBackups(m_directory))
    {
        if (ReadFile(path, data) && IsUsableSave(data, false, 0))
        {
            m_data = std::move(data);
            m_meta.revision = std::max(m_meta.revision, revision);
            m_meta.size = static_cast<uint32_t>(m_data.size());
            m_meta.crc = WorldSave::Crc32(m_data.data(), m_data.size());
            return true;
        }
    }

    if (ReadFile(m_directory / kSaveFile, data) && IsUsableSave(data, false, 0))
    {
        m_data = std::move(data);
        m_meta.revision += 1;
        m_meta.size = static_cast<uint32_t>(m_data.size());
        m_meta.crc = WorldSave::Crc32(m_data.data(), m_data.size());
        return true;
    }

    m_meta.size = 0;
    m_meta.crc = 0;
    return true;
}

bool CWorldSaveStore::Commit(const std::vector<uint8_t>& data, const std::string& savedBy, int64_t savedAt)
{
    if (m_directory.empty() || !WorldSave::IsGameSave(data.data(), data.size()))
    {
        return false;
    }

    if (HasSave() && !Backup(m_meta.revision))
    {
        return false;
    }

    if (!WriteFileAtomically(m_directory / kSaveFile, reinterpret_cast<const char*>(data.data()), data.size()))
    {
        return false;
    }

    SWorldSaveMeta meta{};
    meta.revision = m_meta.revision + 1;
    meta.size = static_cast<uint32_t>(data.size());
    meta.crc = WorldSave::Crc32(data.data(), data.size());
    meta.savedBy = savedBy;
    meta.savedAt = savedAt;

    if (!WriteMeta(meta))
    {
        return false;
    }

    m_data = data;
    m_meta = meta;
    PruneBackups();
    return true;
}

bool CWorldSaveStore::LoadMeta()
{
    std::ifstream file(m_directory / kMetaFile);
    if (!file)
    {
        return false;
    }

    std::string line;
    while (std::getline(file, line))
    {
        const size_t separator = line.find('=');
        if (separator == std::string::npos)
        {
            continue;
        }
        const std::string key = Trim(line.substr(0, separator));
        const std::string value = Trim(line.substr(separator + 1));

        try
        {
            if (key == "revision")
            {
                m_meta.revision = static_cast<uint32_t>(std::stoul(value));
            }
            else if (key == "size")
            {
                m_meta.size = static_cast<uint32_t>(std::stoul(value));
            }
            else if (key == "crc")
            {
                m_meta.crc = static_cast<uint32_t>(std::stoul(value));
            }
            else if (key == "saved_by")
            {
                m_meta.savedBy = value;
            }
            else if (key == "saved_at")
            {
                m_meta.savedAt = std::stoll(value);
            }
        }
        catch (const std::exception&)
        {
            return false;
        }
    }
    return true;
}

bool CWorldSaveStore::WriteMeta(const SWorldSaveMeta& meta) const
{
    std::ostringstream out;
    out << "revision = " << meta.revision << "\n";
    out << "size = " << meta.size << "\n";
    out << "crc = " << meta.crc << "\n";
    out << "saved_by = " << meta.savedBy << "\n";
    out << "saved_at = " << meta.savedAt << "\n";
    const std::string text = out.str();
    return WriteFileAtomically(m_directory / kMetaFile, text.data(), text.size());
}

bool CWorldSaveStore::Backup(uint32_t revision) const
{
    if (m_backupsToKeep == 0)
    {
        return true;
    }
    const fs::path target = m_directory / kBackupDir / ("world-" + std::to_string(revision) + ".b");
    return WriteFileAtomically(target, reinterpret_cast<const char*>(m_data.data()), m_data.size());
}

void CWorldSaveStore::PruneBackups() const
{
    std::vector<std::pair<uint32_t, fs::path>> backups = ListBackups(m_directory);
    std::error_code ec;
    for (size_t i = m_backupsToKeep; i < backups.size(); i++)
    {
        fs::remove(backups[i].second, ec);
    }
}
