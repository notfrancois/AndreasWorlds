#include "stdafx.h"
#include "CLaunchArgs.h"
#include "CConfigLoader.h"
#include "join_password.h"
#include <shellapi.h>
#include <vector>

static std::vector<std::string> ReadArguments()
{
    std::vector<std::string> args;
    int count = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &count);
    if (argv == nullptr)
    {
        return args;
    }

    for (int i = 0; i < count; i++)
    {
        const int size = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string value(size > 0 ? size - 1 : 0, '\0');
        if (size > 1)
        {
            WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, value.data(), size, nullptr, nullptr);
        }
        args.push_back(std::move(value));
    }
    LocalFree(argv);
    return args;
}

bool CLaunchArgs::IsValidNickname(const std::string& name)
{
    if (name.empty() || name.size() > Config::MAX_NICKNAME_LENGTH)
    {
        return false;
    }
    for (const char c : name)
    {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        const bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && c != '_' && c != '[' && c != ']')
        {
            return false;
        }
    }
    return true;
}

bool CLaunchArgs::ParseEndpoint(const std::string& value, std::string& ip, uint16_t& port)
{
    const size_t colon = value.rfind(':');
    if (colon == std::string::npos || colon == 0 || colon > 15 || value.size() - colon - 1 > 5)
    {
        return false;
    }

    const std::string portText = value.substr(colon + 1);
    if (portText.empty() || portText.find_first_not_of("0123456789") != std::string::npos)
    {
        return false;
    }
    const unsigned long parsed = std::stoul(portText);
    if (parsed == 0 || parsed > 65535)
    {
        return false;
    }

    const std::string host = value.substr(0, colon);
    if (host.find_first_not_of("0123456789.") != std::string::npos || !CNetwork::IsValidIP(host.c_str()))
    {
        return false;
    }

    ip = host;
    port = static_cast<uint16_t>(parsed);
    return true;
}

void CLaunchArgs::ApplyToConfig()
{
    std::string endpoint;
    std::string nickname;
    std::string password;
    const std::vector<std::string> args = ReadArguments();
    for (size_t i = 0; i + 1 < args.size(); i++)
    {
        if (args[i] == "-connect")
        {
            endpoint = args[i + 1];
        }
        else if (args[i] == "-nick")
        {
            nickname = args[i + 1];
        }
        else if (args[i] == "-password")
        {
            password = args[i + 1];
        }
    }

    std::string ip;
    uint16_t port = 0;
    if (!ParseEndpoint(endpoint, ip, port) || !IsValidNickname(nickname))
    {
        if (!endpoint.empty() || !nickname.empty())
        {
            logger::warn("Ignoring launcher connect arguments: invalid address or nickname");
        }
        return;
    }

    if (JoinPassword::IsValid(password))
    {
        ms_sPassword = password;
        ms_sPasswordHost = ip;
        ms_nPasswordPort = port;
    }
    else if (!password.empty())
    {
        logger::warn("Ignoring the launcher password: use 1 to 32 characters without spaces");
    }

    strncpy_s(CNetwork::m_IpAddress, ip.c_str(), _TRUNCATE);
    CNetwork::m_nPort = port;
    strncpy_s(CLocalPlayer::m_Name, nickname.c_str(), _TRUNCATE);
    CConfigLoader::Save();
    ms_bAutoConnect = true;
}

bool CLaunchArgs::TakeAutoConnect()
{
    const bool autoConnect = ms_bAutoConnect;
    ms_bAutoConnect = false;
    return autoConnect;
}

std::string CLaunchArgs::PasswordFor(const std::string& host, uint16_t port)
{
    return host == ms_sPasswordHost && port == ms_nPasswordPort ? ms_sPassword : std::string();
}
