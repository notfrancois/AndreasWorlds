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
    static std::string PasswordFor(const std::string& host, uint16_t port);

private:
    inline static bool ms_bAutoConnect = false;
    inline static std::string ms_sPassword;
    inline static std::string ms_sPasswordHost;
    inline static uint16_t ms_nPasswordPort = 0;
};
