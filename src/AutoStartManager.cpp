#include "pch.h"
#include "../include/AutoStartManager.h"

#ifndef _WIN32
bool AutoStartManager::IsEnabled(const std::wstring& appName)
{
    (void)appName;
    return false;
}

bool AutoStartManager::SetEnabled(const std::wstring& appName, const std::wstring& executablePath, bool enable)
{
    (void)appName;
    (void)executablePath;
    (void)enable;
    return false;
}
#else
#include <windows.h>

#pragma comment(lib, "Advapi32.lib")

static const wchar_t* RUN_KEY_PATH = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

bool AutoStartManager::IsEnabled(const std::wstring& appName)
{
    HKEY hKey = nullptr;
    LONG result = RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY_PATH, 0, KEY_READ, &hKey);
    if (result != ERROR_SUCCESS)
        return false;

    result = RegQueryValueExW(hKey, appName.c_str(), nullptr, nullptr, nullptr, nullptr);
    RegCloseKey(hKey);
    return result == ERROR_SUCCESS;
}

bool AutoStartManager::SetEnabled(const std::wstring& appName, const std::wstring& executablePath, bool enable)
{
    HKEY hKey = nullptr;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, RUN_KEY_PATH, 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr);
    if (result != ERROR_SUCCESS)
        return false;

    if (enable)
    {
        result = RegSetValueExW(
            hKey,
            appName.c_str(),
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(executablePath.c_str()),
            static_cast<DWORD>((executablePath.size() + 1) * sizeof(wchar_t)));
    }
    else
    {
        result = RegDeleteValueW(hKey, appName.c_str());
        if (result == ERROR_FILE_NOT_FOUND)
            result = ERROR_SUCCESS;
    }

    RegCloseKey(hKey);
    return result == ERROR_SUCCESS;
}
#endif
