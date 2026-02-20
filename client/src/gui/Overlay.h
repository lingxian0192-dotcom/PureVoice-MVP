#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <d3d11.h>
#include "imgui.h"

namespace PureVoice {
    class Overlay {
    public:
        Overlay();
        ~Overlay();

        bool Initialize(HINSTANCE hInstance, int cmdShow);
        void RenderFrame();
        void Cleanup();

        void UpdateSpeakerList(const std::vector<std::string>& speakers);
        
        ImGuiContext* m_imguiContext = nullptr;

    private:
        bool CreateOverlayWindow(HINSTANCE hInstance);
        bool InitDeviceD3D();
        void CleanupDeviceD3D();
        void Render();

        static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

        HWND m_hwnd = nullptr;
        WNDCLASSEX m_wc = { 0 };
        
        // DirectX 11 Data
        ID3D11Device* m_pd3dDevice = nullptr;
        ID3D11DeviceContext* m_pd3dDeviceContext = nullptr;
        IDXGISwapChain* m_pSwapChain = nullptr;
        ID3D11RenderTargetView* m_mainRenderTargetView = nullptr;

        std::vector<std::string> m_speakers;
        bool m_isRunning = false;
    };
}
