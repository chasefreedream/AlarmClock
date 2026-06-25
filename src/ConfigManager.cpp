#include "pch.h"
#include "../include/ConfigManager.h"
#include "../include/TimeManager.h"
#include <fstream>

std::string ConfigManager::GetDefaultConfigPath()
{
    return "config.dat";
}

Config ConfigManager::BuildConfig(int autoStart)
{
    Config config;
    config.OffsetSecond = TimeManager::GetOffsetSeconds();
    config.AutoStart = autoStart;
    return config;
}

void ConfigManager::ApplyTimeConfig(const Config& config)
{
    TimeManager::SetOffsetSeconds(config.OffsetSecond);
}

bool ConfigManager::LoadConfig(Config& config)
{
    return LoadConfig(GetDefaultConfigPath(), config);
}

bool ConfigManager::LoadConfig(const std::string& path, Config& config)
{
    // Load local config file.
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
        return false;

    Config loaded;
    ifs.read(reinterpret_cast<char*>(&loaded), sizeof(loaded));
    if (!ifs)
        return false;

    config = loaded;
    return true;
}

bool ConfigManager::SaveConfig(const Config& config)
{
    return SaveConfig(GetDefaultConfigPath(), config);
}

bool ConfigManager::SaveConfig(const std::string& path, const Config& config)
{
    // Save local config file.
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs)
        return false;

    ofs.write(reinterpret_cast<const char*>(&config), sizeof(config));
    return static_cast<bool>(ofs);
}
