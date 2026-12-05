#include "stdafx.h"
#include "WorldSave/CWorldSaveManager.h"
#include "Access/CJoinGuard.h"

#if defined(_WIN32)
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winmm.lib")
#endif

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

std::filesystem::path GetExecutableDir()
{
#if defined(_WIN32)
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path();
#elif defined(__linux__)
    char buffer[4096];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len != -1)
    {
        buffer[len] = '\0';
        return std::filesystem::path(buffer).parent_path();
    }
    return std::filesystem::current_path();
#endif
}

int main(int argc, char* argv[])
{
#if defined(_WIN32)
    SetConsoleTitleW(L"CoopAndreas Server");
#endif

#if !defined(_WIN32)
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
#endif

    std::filesystem::path exeDir = GetExecutableDir();
    if (const char* dataDir = std::getenv("COOPANDREAS_DATA"); dataDir != nullptr && dataDir[0] != '\0')
    {
        exeDir = dataDir;
    }
    std::error_code ec;
    std::filesystem::current_path(exeDir, ec);

    printf("[!] : Support:\n");
    printf("- https://github.com/Tornamic/CoopAndreas\n");
    printf("- https://discord.gg/TwQsR4qxVx\n");
    printf("- coopandreasmod@gmail.com\n\n");

    printf("[!] : CoopAndreas Server \n");
#ifdef _DEBUG
    char config[] = "Debug";
#else
    char config[] = "Release";
#endif

    printf("[!] : Version : %s, %s %s %s %s\n", COOPANDREAS_VERSION, config, sizeof(void*) == 8 ? "x64" : "x86",
        __DATE__, __TIME__);
#if defined(_WIN32)
    printf("[!] : Platform : Microsoft Windows \n");
#else
    printf("[!] : Platform : GNU/Linux | BSD \n");
#endif

    CConfigManager::Init();
    if (!GetJoinGuard().Configure(CConfigManager::GetConfigPassword()))
    {
        printf("[ERROR]: The password in server-config.ini must be 1 to 32 characters long, without spaces.\n");
        return 1;
    }
    printf("[!] : Password : %s\n", GetJoinGuard().IsRequired() ? "required" : "none, anyone can join");
    CWorldSaveManager::Init(exeDir);
    CServerTime::Init();

    CNetwork::Init(CConfigManager::GetConfigPort());
    return 0;
}