#include "ProtocolHandler.h"
#include <regex>
#include <iostream>
#include <shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

namespace PureVoice {

    bool ProtocolHandler::RegisterScheme(const std::wstring& appPath) {
        HKEY hKey;
        LONG lResult;
        
        // HKCU\Software\Classes\purevoice
        // Default = "URL:PureVoice Protocol"
        // URL Protocol = ""
        
        std::wstring keyPath = L"Software\\Classes\\purevoice";
        lResult = RegCreateKeyExW(HKEY_CURRENT_USER, keyPath.c_str(), 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
        if (lResult != ERROR_SUCCESS) return false;

        const wchar_t* protocolName = L"URL:PureVoice Protocol";
        RegSetValueExW(hKey, NULL, 0, REG_SZ, (const BYTE*)protocolName, (wcslen(protocolName) + 1) * sizeof(wchar_t));
        RegSetValueExW(hKey, L"URL Protocol", 0, REG_SZ, (const BYTE*)L"", sizeof(wchar_t)); // Empty string

        // DefaultIcon -> appPath,0
        HKEY hIconKey;
        lResult = RegCreateKeyExW(hKey, L"DefaultIcon", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hIconKey, NULL);
        if (lResult == ERROR_SUCCESS) {
            std::wstring iconPath = appPath + L",0";
            RegSetValueExW(hIconKey, NULL, 0, REG_SZ, (const BYTE*)iconPath.c_str(), (iconPath.length() + 1) * sizeof(wchar_t));
            RegCloseKey(hIconKey);
        }

        // shell\open\command -> "appPath" "%1"
        HKEY hCmdKey;
        lResult = RegCreateKeyExW(hKey, L"shell\\open\\command", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hCmdKey, NULL);
        if (lResult == ERROR_SUCCESS) {
            std::wstring command = L"\"" + appPath + L"\" \"%1\"";
            RegSetValueExW(hCmdKey, NULL, 0, REG_SZ, (const BYTE*)command.c_str(), (command.length() + 1) * sizeof(wchar_t));
            RegCloseKey(hCmdKey);
        }

        RegCloseKey(hKey);
        return true;
    }

    std::string ProtocolHandler::ParseArgs(int argc, char* argv[]) {
        if (argc < 2) return "";
        std::string arg = argv[1];
        
        // Simple regex for purevoice://room/([A-Z0-9]+)
        // Adjust regex based on actual RoomID format (alphanumeric)
        std::regex re("purevoice://room/([a-zA-Z0-9]+)", std::regex_constants::icase);
        std::smatch match;
        if (std::regex_search(arg, match, re)) {
            if (match.size() > 1) {
                return match.str(1);
            }
        }
        return "";
    }

    std::string ProtocolHandler::ParseCommandLine(const std::wstring& cmdLine) {
        // Convert wide string to narrow string (UTF-8 ideally, but for simple parsing ASCII works)
        // Here we just use a basic conversion for demonstration
        std::string narrowCmd(cmdLine.begin(), cmdLine.end());
        
        // Extract the argument part, assuming the first part is the executable path
        // This is tricky because ParseCommandLine implies the whole command line.
        // It's better to use CommandLineToArgvW
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(cmdLine.c_str(), &argc);
        if (!argv || argc < 2) {
            LocalFree(argv);
            return "";
        }

        std::wstring wArg = argv[1];
        std::string arg(wArg.begin(), wArg.end());
        LocalFree(argv);

        std::regex re("purevoice://room/([a-zA-Z0-9]+)", std::regex_constants::icase);
        std::smatch match;
        if (std::regex_search(arg, match, re)) {
            if (match.size() > 1) {
                return match.str(1);
            }
        }
        return "";
    }
}
