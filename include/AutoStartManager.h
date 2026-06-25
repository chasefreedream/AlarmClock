#pragma once

#include <string>

class AutoStartManager
{
public:
    static bool IsEnabled(const std::wstring& appName);
    static bool SetEnabled(const std::wstring& appName, bool enable);
    static bool SetEnabled(const std::wstring& appName, const std::wstring& executablePath, bool enable);
};
