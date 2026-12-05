#pragma once

#include <cstdint>
#include <string>

class CLaunchArgs
{
public:
    static void ApplyToConfig();
    static bool TakeAutoConnect();

    static bool ParseEndpoint(const std::string& value, std::string& ip, uint16_t& port);
    static bool IsValidNickname(const std::string& name);

private:
    inline static bool ms_bAutoConnect = false;
};
