#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <tchar.h>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <algorithm>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

#include "project_manager.hpp"
#include "app_ui.hpp"
#include "theme.hpp"
#include "fonts.hpp"

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// DirectX 11 Global state
static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;

// Custom title bar state
static bool g_customTitleBar = false;

// Circular theme reveal shader resources
struct RevealCBData {
    float Origin[2];
    float Radius;
    float Softness;
    float RingColor[4];
};

static ID3D11VertexShader*      g_revealVS = nullptr;
static ID3D11PixelShader*       g_revealPS = nullptr;
static ID3D11Buffer*            g_revealCB = nullptr;
static ID3D11BlendState*        g_revealBlend = nullptr;
static ID3D11RasterizerState*   g_revealRS = nullptr;
static ID3D11SamplerState*      g_revealSampler = nullptr;
static ID3D11Texture2D*         g_revealTex = nullptr;
static ID3D11ShaderResourceView* g_revealSRV = nullptr;
static UINT                     g_revealW = 0, g_revealH = 0;

static bool   g_revealActive = false;
static float  g_revealT = 0.0f;
static ImVec2 g_revealOrigin = ImVec2(0, 0);
static float  g_revealMaxRadius = 1500.0f;
static ImVec4 g_revealRingColor = ImVec4(0.54f, 0.71f, 0.98f, 1.0f);

static void ReleaseRevealTexture() {
    if (g_revealSRV) { g_revealSRV->Release(); g_revealSRV = nullptr; }
    if (g_revealTex) { g_revealTex->Release(); g_revealTex = nullptr; }
    g_revealW = 0;
    g_revealH = 0;
}

static bool InitRevealResources() {
    const char* vsSrc = R"(
        struct VSOut {
            float4 pos : SV_Position;
            float2 uv  : TEXCOORD0;
        };
        VSOut main(uint id : SV_VertexID) {
            VSOut o;
            o.uv = float2((id << 1) & 2, id & 2);
            o.pos = float4(o.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
            return o;
        }
    )";

    const char* psSrc = R"(
        Texture2D OldFrame : register(t0);
        SamplerState Samp : register(s0);
        cbuffer CB : register(b0) {
            float2 Origin;
            float Radius;
            float Softness;
            float4 RingColor;
        };
        float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
            float4 oldCol = OldFrame.Sample(Samp, uv);
            float dist = length(pos.xy - Origin);
            float mask = smoothstep(Radius - Softness, Radius + Softness, dist);
            float ringDist = abs(dist - Radius);
            float ring = exp(-(ringDist * ringDist) / 28.0) * RingColor.a;
            float3 premul = oldCol.rgb * mask * (1.0 - ring) + RingColor.rgb * ring;
            float outA = saturate(mask + ring - mask * ring);
            return float4(premul, outA);
        }
    )";

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    if (FAILED(D3DCompile(vsSrc, strlen(vsSrc), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, nullptr)))
        return false;
    if (FAILED(D3DCompile(psSrc, strlen(psSrc), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, nullptr))) {
        vsBlob->Release();
        return false;
    }

    HRESULT hrVS = g_pd3dDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_revealVS);
    HRESULT hrPS = g_pd3dDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_revealPS);
    vsBlob->Release();
    psBlob->Release();
    if (FAILED(hrVS) || FAILED(hrPS)) return false;

    D3D11_BUFFER_DESC cbd = {};
    cbd.ByteWidth = sizeof(RevealCBData);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(g_pd3dDevice->CreateBuffer(&cbd, nullptr, &g_revealCB))) return false;

    D3D11_BLEND_DESC bd = {};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(g_pd3dDevice->CreateBlendState(&bd, &g_revealBlend))) return false;

    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    if (FAILED(g_pd3dDevice->CreateRasterizerState(&rd, &g_revealRS))) return false;

    D3D11_SAMPLER_DESC sd = {};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    if (FAILED(g_pd3dDevice->CreateSamplerState(&sd, &g_revealSampler))) return false;

    return true;
}

static void CleanupRevealResources() {
    ReleaseRevealTexture();
    if (g_revealSampler) { g_revealSampler->Release(); g_revealSampler = nullptr; }
    if (g_revealRS)      { g_revealRS->Release();      g_revealRS = nullptr; }
    if (g_revealBlend)   { g_revealBlend->Release();   g_revealBlend = nullptr; }
    if (g_revealCB)      { g_revealCB->Release();      g_revealCB = nullptr; }
    if (g_revealPS)      { g_revealPS->Release();      g_revealPS = nullptr; }
    if (g_revealVS)      { g_revealVS->Release();      g_revealVS = nullptr; }
}

static bool CaptureFrameForReveal() {
    if (!g_pSwapChain || !g_pd3dDevice || !g_pd3dDeviceContext || !g_revealPS) return false;
    ID3D11Texture2D* pBackBuffer = nullptr;
    if (FAILED(g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer))) || !pBackBuffer) return false;

    D3D11_TEXTURE2D_DESC desc = {};
    pBackBuffer->GetDesc(&desc);

    if (!g_revealTex || g_revealW != desc.Width || g_revealH != desc.Height) {
        ReleaseRevealTexture();
        D3D11_TEXTURE2D_DESC texDesc = desc;
        texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        texDesc.MiscFlags = 0;
        if (FAILED(g_pd3dDevice->CreateTexture2D(&texDesc, nullptr, &g_revealTex))) {
            pBackBuffer->Release();
            return false;
        }
        if (FAILED(g_pd3dDevice->CreateShaderResourceView(g_revealTex, nullptr, &g_revealSRV))) {
            ReleaseRevealTexture();
            pBackBuffer->Release();
            return false;
        }
        g_revealW = desc.Width;
        g_revealH = desc.Height;
    }

    g_pd3dDeviceContext->CopyResource(g_revealTex, pBackBuffer);
    pBackBuffer->Release();
    return true;
}

static void RenderCircularRevealOverlay() {
    if (!g_revealActive || !g_revealSRV || !g_revealVS || !g_revealPS || !g_revealCB) return;

    float t = std::clamp(g_revealT, 0.0f, 1.0f);
    float inv = 1.0f - t;
    float eased = 1.0f - inv * inv * inv; // EaseOutCubic
    float radius = eased * (g_revealMaxRadius + 32.0f);
    float ringAlpha = 0.78f * (1.0f - t * t);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (SUCCEEDED(g_pd3dDeviceContext->Map(g_revealCB, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        RevealCBData* cb = reinterpret_cast<RevealCBData*>(mapped.pData);
        cb->Origin[0] = g_revealOrigin.x;
        cb->Origin[1] = g_revealOrigin.y;
        cb->Radius = radius;
        cb->Softness = 14.0f;
        cb->RingColor[0] = g_revealRingColor.x;
        cb->RingColor[1] = g_revealRingColor.y;
        cb->RingColor[2] = g_revealRingColor.z;
        cb->RingColor[3] = ringAlpha;
        g_pd3dDeviceContext->Unmap(g_revealCB, 0);
    }

    D3D11_VIEWPORT vp = {};
    vp.Width = (float)g_revealW;
    vp.Height = (float)g_revealH;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    g_pd3dDeviceContext->RSSetViewports(1, &vp);
    g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);

    float blendFactor[4] = { 0, 0, 0, 0 };
    g_pd3dDeviceContext->OMSetBlendState(g_revealBlend, blendFactor, 0xffffffff);
    g_pd3dDeviceContext->RSSetState(g_revealRS);
    g_pd3dDeviceContext->IASetInputLayout(nullptr);
    g_pd3dDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_pd3dDeviceContext->VSSetShader(g_revealVS, nullptr, 0);
    g_pd3dDeviceContext->PSSetShader(g_revealPS, nullptr, 0);
    g_pd3dDeviceContext->PSSetConstantBuffers(0, 1, &g_revealCB);
    g_pd3dDeviceContext->PSSetShaderResources(0, 1, &g_revealSRV);
    g_pd3dDeviceContext->PSSetSamplers(0, 1, &g_revealSampler);

    g_pd3dDeviceContext->Draw(3, 0);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    g_pd3dDeviceContext->PSSetShaderResources(0, 1, &nullSRV);
}

static void ApplyCustomTitleBarStyle(HWND hwnd, bool enabled) {
    g_customTitleBar = enabled;
    MARGINS margins = enabled ? MARGINS{ 0, 0, 0, 1 } : MARGINS{ 0, 0, 0, 0 };
    DwmExtendFrameIntoClientArea(hwnd, &margins);

    DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPref, sizeof(cornerPref));

    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

static void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

static void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

static bool CreateDeviceD3D(HWND hWnd) {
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
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
                                               featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
                                               &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
                                           featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
                                           &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    InitRevealResources();
    return true;
}

static void CleanupDeviceD3D() {
    CleanupRevealResources();
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

static LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_NCCALCSIZE:
        if (g_customTitleBar && wParam == TRUE) {
            if (IsZoomed(hWnd)) {
                NCCALCSIZE_PARAMS* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                HMONITOR hMon = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
                MONITORINFO mi = { sizeof(mi) };
                if (GetMonitorInfoW(hMon, &mi)) {
                    params->rgrc[0] = mi.rcWork;
                }
            }
            return 0;
        }
        break;
    case WM_NCHITTEST:
        if (g_customTitleBar) {
            POINT pt = { (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam) };
            ScreenToClient(hWnd, &pt);
            RECT rc;
            GetClientRect(hWnd, &rc);

            if (!IsZoomed(hWnd)) {
                const int border = 6;
                bool left   = pt.x < border;
                bool right  = pt.x >= rc.right - border;
                bool top    = pt.y < border;
                bool bottom = pt.y >= rc.bottom - border;
                if (top && left)     return HTTOPLEFT;
                if (top && right)    return HTTOPRIGHT;
                if (bottom && left)  return HTBOTTOMLEFT;
                if (bottom && right) return HTBOTTOMRIGHT;
                if (left)   return HTLEFT;
                if (right)  return HTRIGHT;
                if (top)    return HTTOP;
                if (bottom) return HTBOTTOM;
            }

            if (pt.y >= 0 && pt.y < 38 && pt.x < rc.right - 138) {
                return HTCAPTION;
            }
            return HTCLIENT;
        }
        break;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam);
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // Enable DPI awareness
    typedef BOOL(WINAPI* SetProcessDpiAwarenessContextFn)(HANDLE);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        SetProcessDpiAwarenessContextFn pSetProcessDpiAwarenessContext = 
            (SetProcessDpiAwarenessContextFn)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
        if (pSetProcessDpiAwarenessContext) {
            pSetProcessDpiAwarenessContext((HANDLE)-4 /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 */);
        } else {
            SetProcessDPIAware();
        }
    }

    // Register Window Class
    WNDCLASSEXW wc = {
        sizeof(wc),
        CS_CLASSDC,
        WndProc,
        0L,
        0L,
        hInstance,
        LoadIcon(hInstance, MAKEINTRESOURCE(1)),
        LoadCursor(nullptr, IDC_ARROW),
        nullptr,
        nullptr,
        L"FolderManagerWindowClass",
        LoadIcon(hInstance, MAKEINTRESOURCE(1))
    };
    RegisterClassExW(&wc);

    // Calculate window centered position
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int windowWidth = 1060;
    int windowHeight = 730;
    int windowX = (screenWidth - windowWidth) / 2;
    int windowY = (screenHeight - windowHeight) / 2;

    HWND hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"Archetype",
        WS_OVERLAPPEDWINDOW,
        windowX,
        windowY,
        windowWidth,
        windowHeight,
        nullptr,
        nullptr,
        wc.hInstance,
        nullptr
    );

    // Enable Windows 11 Dark Mode Title Bar
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &darkMode, sizeof(darkMode));

    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    // Initialize Project Manager & Domain
    ProjectManager projectManager;
    projectManager.Initialize();

    // Apply custom title bar mode before showing window
    ApplyCustomTitleBarStyle(hwnd, projectManager.GetCustomTitleBar());

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigSmoothScroll = projectManager.GetSmoothScroll();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load Google Sans fonts (with full Latin accent ranges)
    static const ImWchar ranges[] = {
        0x0020, 0x00FF, // Basic Latin + Latin Supplement (á, é, í, ó, ú, ñ, ¿, etc.)
        0x0100, 0x024F, // Latin Extended-A & B
        0,
    };

    std::string fontPath = "GoogleSans-VariableFont_GRAD,opsz,wght.ttf";
    if (!std::filesystem::exists(fontPath)) {
        wchar_t exePathBuf[MAX_PATH];
        GetModuleFileNameW(NULL, exePathBuf, MAX_PATH);
        std::filesystem::path exeDir = std::filesystem::path(exePathBuf).parent_path();
        if (std::filesystem::exists(exeDir / "GoogleSans-VariableFont_GRAD,opsz,wght.ttf")) {
            fontPath = (exeDir / "GoogleSans-VariableFont_GRAD,opsz,wght.ttf").string();
        }
    }

    if (std::filesystem::exists(fontPath)) {
        Fonts::Regular = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 16.0f, nullptr, ranges);
        Fonts::Medium  = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 18.0f, nullptr, ranges);
        Fonts::Title   = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 22.0f, nullptr, ranges);
        Fonts::Large   = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 28.0f, nullptr, ranges);
        Fonts::Small   = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 13.0f, nullptr, ranges);
        io.FontDefault = Fonts::Regular;
    } else {
        io.Fonts->AddFontDefault();
    }

    // Apply saved color theme immediately before first frame
    AppTheme::SetTheme(projectManager.GetTheme(), true);
    AppTheme::ApplyMaterialDesignTheme();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // UI Orchestrator
    AppUI appUI(projectManager, hwnd);

    // Main loop
    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

        // Sync custom title bar toggle dynamically
        if (projectManager.GetCustomTitleBar() != g_customTitleBar) {
            ApplyCustomTitleBarStyle(hwnd, projectManager.GetCustomTitleBar());
        }

        // Handle window resize
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
            g_revealActive = false;
            ReleaseRevealTexture();
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Render Application UI
        appUI.Render();

        // Rendering with live theme Surface Background
        ImGui::Render();
        const float clear_color_with_alpha[4] = {
            AppTheme::Surface.x, AppTheme::Surface.y, AppTheme::Surface.z, 1.00f
        };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        if (appUI.HasPendingThemeReveal()) {
            ImVec2 origin(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
            bool captured = CaptureFrameForReveal();
            appUI.ConsumePendingThemeReveal(origin);
            if (captured && g_revealW > 0 && g_revealH > 0) {
                g_revealOrigin = origin;
                float w = (float)g_revealW;
                float h = (float)g_revealH;
                float dx = std::max(origin.x, w - origin.x);
                float dy = std::max(origin.y, h - origin.y);
                g_revealMaxRadius = std::sqrt(dx * dx + dy * dy);
                g_revealRingColor = AppTheme::Primary;
                g_revealT = 0.0f;
                g_revealActive = true;
            }
        } else if (g_revealActive) {
            g_revealT += std::min(io.DeltaTime, 0.05f) / 0.55f;
            if (g_revealT >= 1.0f) {
                g_revealActive = false;
            } else {
                RenderCircularRevealOverlay();
            }
        }

        g_pSwapChain->Present(1, 0); // VSync enabled (60 FPS)
    }

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}
