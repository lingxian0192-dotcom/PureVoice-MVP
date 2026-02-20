#include "MainWindow.h"
#include <tchar.h>
#include <iostream>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace PureVoice {

    MainWindow::MainWindow() {
        m_wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("PureVoice Main"), NULL };
    }

    MainWindow::~MainWindow() {
        Cleanup();
    }

    bool MainWindow::Initialize(HINSTANCE hInstance, int cmdShow) {
        if (!CreateMainWindow(hInstance))
            return false;

        if (!InitDeviceD3D()) {
            CleanupDeviceD3D();
            UnregisterClass(m_wc.lpszClassName, m_wc.hInstance);
            return false;
        }

        ShowWindow(m_hwnd, cmdShow);
        UpdateWindow(m_hwnd);

        // Setup Dear ImGui context
        // Note: Sharing context between windows is tricky.
        // Here we assume separate context or managed externally.
        // For simplicity, we create a new context.
        // Wait, ImGui context is global per thread/DLL.
        // If Overlay created one, we are using the same one.
        // We must be careful not to conflict.
        // If we want two windows, we should use Viewports or switch contexts.
        // Given the complexity, let's assume we use one context and Render to different targets.
        // But ImGui::NewFrame() can only be called once per frame.
        // So we need ONE render loop that calls NewFrame, then builds UI for Main, then UI for Overlay.
        // But Overlay has its own window/swapchain.
        // This requires multi-viewport support or switching contexts.
        
        // Let's assume for this MVP we use Viewports if available, OR we switch contexts.
        // Switching contexts:
        // ImGui::SetCurrentContext(ctx1); Render(); ImGui::SetCurrentContext(ctx2); Render();
        
        // Create a dedicated context for MainWindow
        m_imguiContext = ImGui::CreateContext();
        ImGui::SetCurrentContext(m_imguiContext);
        
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        
        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(m_hwnd);
        ImGui_ImplDX11_Init(m_pd3dDevice, m_pd3dDeviceContext);
        
        m_isRunning = true;
        return true;
    }

    bool MainWindow::CreateMainWindow(HINSTANCE hInstance) {
        RegisterClassEx(&m_wc);
        
        // Borderless window: WS_POPUP
        // Centered on screen:
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        int winW = 320;
        int winH = 450;
        int x = (screenW - winW) / 2;
        int y = (screenH - winH) / 2;

        m_hwnd = CreateWindowEx(0, m_wc.lpszClassName, _T("PureVoice"), 
            WS_POPUP, 
            x, y, winW, winH, 
            NULL, NULL, m_wc.hInstance, NULL);

        return (m_hwnd != NULL);
    }

    bool MainWindow::InitDeviceD3D() {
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

    void MainWindow::CleanupDeviceD3D() {
        if (m_mainRenderTargetView) { m_mainRenderTargetView->Release(); m_mainRenderTargetView = nullptr; }
        if (m_pSwapChain) { m_pSwapChain->Release(); m_pSwapChain = nullptr; }
        if (m_pd3dDeviceContext) { m_pd3dDeviceContext->Release(); m_pd3dDeviceContext = nullptr; }
        if (m_pd3dDevice) { m_pd3dDevice->Release(); m_pd3dDevice = nullptr; }
    }

    void MainWindow::Cleanup() {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        CleanupDeviceD3D();
        DestroyWindow(m_hwnd);
        UnregisterClass(m_wc.lpszClassName, m_wc.hInstance);
    }

    void MainWindow::SetPTTStatus(bool isTalking) {
        m_isTalking = isTalking;
    }

    void MainWindow::SetRoomID(const std::string& roomID) {
        m_roomID = roomID;
    }

    void MainWindow::RenderFrame() {
        if (!m_hwnd || !m_pd3dDevice) return;
        ImGui::SetCurrentContext(m_imguiContext);
        Render();
    }

    void MainWindow::Render() {
        // Assume context is set correctly before calling RenderFrame if switching contexts
        // Or if using one context per window (which we did in Initialize), we need to set it current
        // ImGui::SetCurrentContext(m_context); // Need to store context

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Main Window UI
        {
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove; // We handle move via WM_NCHITTEST
            
            ImGui::Begin("Main Panel", NULL, window_flags);

            ImGui::Text("PureVoice Client");
            ImGui::Separator();
            
            ImGui::Text("Room ID: %s", m_roomID.c_str());
            
            if (m_isTalking) {
                ImGui::TextColored(ImVec4(0, 1, 0, 1), "TALKING (PTT Active)");
            } else {
                ImGui::TextColored(ImVec4(0.5, 0.5, 0.5, 1), "Idle");
            }
            
            if (ImGui::Button("Exit")) {
                m_isRunning = false;
                PostQuitMessage(0);
            }

            ImGui::End();
        }

        ImGui::Render();
        const float clear_color_with_alpha[4] = { 0.1f, 0.1f, 0.1f, 1.0f }; // Dark background
        m_pd3dDeviceContext->OMSetRenderTargets(1, &m_mainRenderTargetView, NULL);
        m_pd3dDeviceContext->ClearRenderTargetView(m_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        m_pSwapChain->Present(1, 0);
    }

    LRESULT WINAPI MainWindow::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
        case WM_LBUTTONDOWN:
            // Allow dragging the borderless window
            ReleaseCapture();
            SendMessage(hWnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}
