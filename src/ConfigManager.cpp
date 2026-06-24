#include "pch.h"
#include "../include/ConfigManager.h"
#include <fstream>

bool ConfigManager::LoadConfig(const std::string& path, Config& config)
{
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

bool ConfigManager::SaveConfig(const std::string& path, const Config& config)
{
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs)
        return false;

    ofs.write(reinterpret_cast<const char*>(&config), sizeof(config));
    return static_cast<bool>(ofs);
}
