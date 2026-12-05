#include "ConfigManager.h"

void CConfigManager::Init()
{
	if (!HasConfigExists())
	{
		CreateConfig();
	}

	ms_pReader = new INIReader(ms_sConfigPath);
}

bool CConfigManager::HasConfigExists()
{
	std::ifstream file(ms_sConfigPath);
	return file.good();
}

void CConfigManager::CreateConfig()
{
	std::ofstream file(ms_sConfigPath);

	if (!file)
	{
		printf("[ERROR]: Couldn't create a server config file!\n");
		return;
	}

	for (const auto& [key, value] : ms_umDefaultConfig)
	{
		file << key << " = " << value << "\n";
	}
	file << "world = " << ms_sDefaultWorldName << "\n";
	file << "password = \n";
}

uint16_t CConfigManager::GetConfigPort()
{
	return (uint16_t)ms_pReader->GetUnsigned("", "port", ms_umDefaultConfig.at("port"));
}

uint16_t CConfigManager::GetConfigMaxPlayers()
{
	return (uint16_t)ms_pReader->GetUnsigned("", "maxplayers", ms_umDefaultConfig.at("maxplayers"));
}

std::string CConfigManager::GetConfigWorldName()
{
	return ms_pReader->Get("", "world", ms_sDefaultWorldName);
}

uint32_t CConfigManager::GetConfigWorldBackups()
{
	const unsigned long fallback = ms_umDefaultConfig.at("world_backups");
	return static_cast<uint32_t>(ms_pReader->GetUnsigned("", "world_backups", fallback));
}

bool CConfigManager::GetConfigWorldAutosave()
{
	return ms_pReader->GetBoolean("", "world_autosave", ms_umDefaultConfig.at("world_autosave") != 0);
}

std::string CConfigManager::GetConfigPassword()
{
	return ms_pReader->Get("", "password", "");
}
