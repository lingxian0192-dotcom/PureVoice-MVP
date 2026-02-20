#pragma once
#include <string>
#include <vector>
#include <windows.h>

namespace PureVoice {
    class ProtocolHandler {
    public:
        // Registers purevoice:// scheme in Windows Registry
        static bool RegisterScheme(const std::wstring& appPath);

        // Parses command line arguments to extract RoomID
        // Example: purevoice://room/12345 -> returns "12345"
        static std::string ParseArgs(int argc, char* argv[]);
        
        // Overload for Windows WinMain lpCmdLine if needed, 
        // but typically we use __argv or GetCommandLineW
        static std::string ParseCommandLine(const std::wstring& cmdLine);
    };
}
