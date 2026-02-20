#pragma once
#include <windows.h>
#include <d3d11.h>
#include <string>
#include "imgui.h"

namespace PureVoice {
    class MainWindow {
    public:
        MainWindow();
        ~MainWindow();

        bool Initialize(HINSTANCE hInstance, int cmdShow);
        void RenderFrame();
        void Cleanup();

        bool IsRunning() const { return m_isRunning; }
        HWND GetHwnd() const { return m_hwnd; }

        // Set PTT Status for display
        void SetPTTStatus(bool isTalking);
        void SetRoomID(const std::string& roomID);

        ImGuiContext* m_imguiContext = nullptr;

    private:
        bool CreateMainWindow(HINSTANCE hInstance);
        bool InitDeviceD3D();
        void CleanupDeviceD3D();
        void Render();

        static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

        HWND m_hwnd = nullptr;
        WNDCLASSEX m_wc = { 0 };
        
        ID3D11Device* m_pd3dDevice = nullptr;
        ID3D11DeviceContext* m_pd3dDeviceContext = nullptr;
        IDXGISwapChain* m_pSwapChain = nullptr;
        ID3D11RenderTargetView* m_mainRenderTargetView = nullptr;

        bool m_isRunning = false;
        bool m_isTalking = false;
        std::string m_roomID;
    };
}
