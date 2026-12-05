#pragma once

#include <cstdint>
#include <string>
#include <vector>

class CMenuManager;

class CWorldSaveSlots
{
public:
    static void InjectHooks();
    static std::string GetSlotPath(int slot);
    static bool ReadSave(const char* path, std::vector<uint8_t>& out);
    static bool IsUsingCoopFolder();
    static bool WriteWorldSlot(const std::vector<uint8_t>& data);
    static void LoadWorldSlot(CMenuManager* pMenu);
    static bool SaveWorldSlotNow();
};
