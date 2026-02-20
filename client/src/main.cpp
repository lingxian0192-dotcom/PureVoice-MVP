#include <windows.h>
#include <string>
#include "AppManager.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // 1. Get Instance of AppManager
    AppManager& app = AppManager::GetInstance();

    // 2. Initialize with command line arguments
    // lpCmdLine is LPSTR (char*), convert to std::string
    std::string cmdLine(lpCmdLine);
    
    if (!app.Initialize(hInstance, nCmdShow, cmdLine)) {
        MessageBoxA(NULL, "Failed to initialize application.", "PureVoice Error", MB_ICONERROR);
        return 1;
    }

    // 3. Run Message Loop
    app.Run();

    // 4. Cleanup happens in destructor or Shutdown()
    app.Shutdown();

    return 0;
}
