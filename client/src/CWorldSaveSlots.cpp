#include "stdafx.h"
#include "CWorldSaveSlots.h"
#include "CWorldSaveSync.h"
#include "world_save.h"
#include <CFileMgr.h>
#include <CGenericGameStorage.h>
#include <CPickups.h>
#include <C_PcSave.h>
#include <cstddef>
#include <fstream>
#include <iterator>

static constexpr uintptr_t kDefaultPcSaveFileNameAddress = 0xC16F18;
static constexpr size_t kLoadFileNameCapacity = 104;
static constexpr char kCoopFolder[] = "AndreasWorlds";
static constexpr char kSavePrefix[] = "GTASAsf";
static constexpr char kScreenLoadFirstSave = 13;
static bool s_bUsingCoopFolder = false;

static_assert(offsetof(CMenuManager, m_bShutDownFrontEndRequested) == 0x32, "m_bDontDrawFrontEnd offset");
static_assert(offsetof(CMenuManager, m_bGameNotLoaded) == 0xE9, "m_bMainMenuSwitch offset");
static_assert(offsetof(CMenuManager, m_nCurrentMenuPage) == 0x15D, "m_nCurrentScreen offset");
static_assert(offsetof(CMenuManager, m_nCurrentSelectedMissionPack) == 0x15F, "m_SelectedSlot offset");
static_assert(offsetof(CMenuManager, field_1B3C) == 0x1B3C, "m_CurrentlyLoading offset");

static char* GetDefaultPcSaveFileName()
{
    return reinterpret_cast<char*>(kDefaultPcSaveFileNameAddress);
}

static void __cdecl C_PcSave__SetSaveDirectory_Hook(const char* path)
{
    const std::string coopDirectory = std::string(path) + "\\" + kCoopFolder;
    const std::string coopPrefix = coopDirectory + "\\" + kSavePrefix;

    if (coopPrefix.size() + sizeof("8.b") <= kLoadFileNameCapacity)
    {
        CreateDirectoryA(coopDirectory.c_str(), nullptr);
        s_bUsingCoopFolder = true;
        snprintf(GetDefaultPcSaveFileName(), MAX_PATH, "%s", coopPrefix.c_str());
        return;
    }

    logger::warn("Save path too long for a separate coop folder, using %s", path);
    s_bUsingCoopFolder = false;
    snprintf(GetDefaultPcSaveFileName(), MAX_PATH, "%s\\%s", path, kSavePrefix);
}

static uint32_t __fastcall C_PcSave__SaveSlot_Hook(C_PcSave* This, SKIP_EDX, int slot)
{
    CGenericGameStorage::MakeValidSaveName(slot);
    This->nErrorCode = SAVESTATUS_SUCCESSFUL;
    CFileMgr::SetDirMyDocuments();
    CGenericGameStorage::DoGameSpecificStuffBeforeSave();

    if (!CGenericGameStorage::GenericSave(0))
    {
        return 2;
    }

    CWorldSaveSync::OnLocalSave(CGenericGameStorage::ms_ValidSaveName);
    return 0;
}

static void RedirectCurrentSaveDirectory()
{
    const std::string current = GetDefaultPcSaveFileName();
    const std::string suffix = std::string("\\") + kSavePrefix;
    const std::string coopMarker = std::string("\\") + kCoopFolder + "\\";

    if (current.size() <= suffix.size() || current.find(coopMarker) != std::string::npos)
    {
        return;
    }
    if (current.compare(current.size() - suffix.size(), suffix.size(), suffix) != 0)
    {
        return;
    }
    C_PcSave__SetSaveDirectory_Hook(current.substr(0, current.size() - suffix.size()).c_str());
}

void CWorldSaveSlots::InjectHooks()
{
    patch::RedirectJump(0x619040, C_PcSave__SetSaveDirectory_Hook);
    patch::RedirectJump(0x619060, C_PcSave__SaveSlot_Hook);
    RedirectCurrentSaveDirectory();
    Events::gameProcessEvent += [] { CWorldSaveSync::Process(); };
}

std::string CWorldSaveSlots::GetSlotPath(int slot)
{
    return std::string(GetDefaultPcSaveFileName()) + std::to_string(slot + 1) + ".b";
}

bool CWorldSaveSlots::ReadSave(const char* path, std::vector<uint8_t>& out)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad() && WorldSave::IsGameSave(out.data(), out.size());
}

bool CWorldSaveSlots::IsUsingCoopFolder()
{
    return s_bUsingCoopFolder;
}

bool CWorldSaveSlots::WriteWorldSlot(const std::vector<uint8_t>& data)
{
    if (!s_bUsingCoopFolder)
    {
        return false;
    }
    const std::string path = GetSlotPath(WorldSave::WORLD_SLOT);
    const std::string temp = path + ".tmp";
    {
        std::ofstream file(temp, std::ios::binary | std::ios::trunc);
        if (!file)
        {
            return false;
        }
        file.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!file)
        {
            return false;
        }
    }
    return MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
}

void CWorldSaveSlots::LoadWorldSlot(CMenuManager* pMenu)
{
    pMenu->m_nCurrentSelectedMissionPack = static_cast<char>(WorldSave::WORLD_SLOT);
    CGame::bMissionPackGame = 0;
    pMenu->m_nCurrentMenuPage = kScreenLoadFirstSave;
    pMenu->field_1B3C = true;
}

bool CWorldSaveSlots::SaveWorldSlotNow()
{
    if (!s_bUsingCoopFolder)
    {
        return false;
    }
    CGenericGameStorage::MakeValidSaveName(WorldSave::WORLD_SLOT);
    CFileMgr::SetDirMyDocuments();
    CPickups::RemovePickupObjects();
    const bool saved = CGenericGameStorage::GenericSave(0);
    CFileMgr::SetDir("");

    if (saved)
    {
        CWorldSaveSync::OnLocalSave(CGenericGameStorage::ms_ValidSaveName);
    }
    return saved;
}
