#include "Overlay.h"
#include <tchar.h>
#include <iostream>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "d3d11.lib")

// Include ImGui headers assuming they are in the include path
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace PureVoice {

    Overlay::Overlay() {
        m_wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("PureVoice Overlay"), NULL };
    }

    Overlay::~Overlay() {
        Cleanup();
    }

    bool Overlay::Initialize(HINSTANCE hInstance, int cmdShow) {
        if (!CreateOverlayWindow(hInstance))
            return false;

        if (!InitDeviceD3D()) {
            CleanupDeviceD3D();
            UnregisterClass(m_wc.lpszClassName, m_wc.hInstance);
            return false;
        }

        // Show the window
        ShowWindow(m_hwnd, SW_SHOWDEFAULT);
        UpdateWindow(m_hwnd);

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        m_imguiContext = ImGui::CreateContext();
        ImGui::SetCurrentContext(m_imguiContext);
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls

        // Setup Dear ImGui style
        ImGui::StyleColorsDark();

        // Setup Platform/Renderer backends
        ImGui_ImplWin32_Init(m_hwnd);
        ImGui_ImplDX11_Init(m_pd3dDevice, m_pd3dDeviceContext);

        return true;
    }

    bool Overlay::CreateOverlayWindow(HINSTANCE hInstance) {
        RegisterClassEx(&m_wc);
        
        // WS_EX_TOPMOST: Always on top
        // WS_EX_TRANSPARENT: Click-through (mouse events pass through)
        // WS_EX_LAYERED: Required for transparency and click-through
        // WS_EX_TOOLWINDOW: Don't show in taskbar
        DWORD exStyle = WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW;
        
        m_hwnd = CreateWindowEx(exStyle, m_wc.lpszClassName, _T("PureVoice Overlay"), 
            WS_POPUP, // Borderless window
            0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), // Full screen overlay
            NULL, NULL, m_wc.hInstance, NULL);

        if (!m_hwnd) return false;

        // Set window transparency (alpha key)
        // We use LWA_ALPHA with 255 (opaque) to enable layered window but rely on DWM for per-pixel alpha
        SetLayeredWindowAttributes(m_hwnd, 0, 255, LWA_ALPHA);

        // Extend frame into client area for transparency (DWM)
        MARGINS margins = { -1 };
        DwmExtendFrameIntoClientArea(m_hwnd, &margins);
        
        return true;
    }

    bool Overlay::InitDeviceD3D() {
        DXGI_SWAP_CHAIN_DESC sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.BufferCount = 2;
        sd.BufferDesc.Width = 0;
        sd.BufferDesc.Height = 0;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = m_hwnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        UINT createDeviceFlags = 0;
        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
        if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &m_pSwapChain, &m_pd3dDevice, &featureLevel, &m_pd3dDeviceContext) != S_OK)
            return false;

        ID3D11Texture2D* pBackBuffer;
        m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
        m_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &m_mainRenderTargetView);
        pBackBuffer->Release();

        return true;
    }

    void Overlay::CleanupDeviceD3D() {
        if (m_mainRenderTargetView) { m_mainRenderTargetView->Release(); m_mainRenderTargetView = nullptr; }
        if (m_pSwapChain) { m_pSwapChain->Release(); m_pSwapChain = nullptr; }
        if (m_pd3dDeviceContext) { m_pd3dDeviceContext->Release(); m_pd3dDeviceContext = nullptr; }
        if (m_pd3dDevice) { m_pd3dDevice->Release(); m_pd3dDevice = nullptr; }
    }

    void Overlay::Cleanup() {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        CleanupDeviceD3D();
        DestroyWindow(m_hwnd);
        UnregisterClass(m_wc.lpszClassName, m_wc.hInstance);
    }

    void Overlay::RenderFrame() {
        if (!m_hwnd || !m_pd3dDevice) return;
        ImGui::SetCurrentContext(m_imguiContext);
        Render();
    }
    
    void Overlay::UpdateSpeakerList(const std::vector<std::string>& speakers) {
        m_speakers = speakers;
    }

    void Overlay::Render() {
        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Overlay Logic
        {
            ImGui::SetNextWindowPos(ImVec2(10, 10)); // Top-left corner
            ImGui::SetNextWindowBgAlpha(0.35f); // Semi-transparent background
            ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
            
            if (ImGui::Begin("Overlay", NULL, window_flags)) {
                ImGui::Text("Active Speakers:");
                ImGui::Separator();
                if (m_speakers.empty()) {
                    ImGui::TextDisabled("(None)");
                } else {
                    for (const auto& speaker : m_speakers) {
                        ImGui::Text("%s", speaker.c_str());
                    }
                }
            }
            ImGui::End();
        }

        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.0f, 0.0f, 0.0f, 0.0f }; // Fully transparent background
        m_pd3dDeviceContext->OMSetRenderTargets(1, &m_mainRenderTargetView, NULL);
        m_pd3dDeviceContext->ClearRenderTargetView(m_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        m_pSwapChain->Present(1, 0); // VSync on
    }

    LRESULT WINAPI Overlay::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
        case WM_SIZE:
            // Handle resize if needed (though overlay is fixed usually)
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}
