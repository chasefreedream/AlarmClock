#pragma once

#include <cstdint>
#include <string>

struct Config
{
    std::int64_t OffsetSecond;
    int AutoStart;

    Config()
        : OffsetSecond(0), AutoStart(0)
    {
    }
};

class ConfigManager
{
public:
    static std::string GetDefaultConfigPath();
    static Config BuildConfig(int autoStart);
    static void ApplyTimeConfig(const Config& config);
    static bool LoadConfig(Config& config);
    static bool LoadConfig(const std::string& path, Config& config);
    static bool SaveConfig(const Config& config);
    static bool SaveConfig(const std::string& path, const Config& config);
};
