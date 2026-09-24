#pragma once
#include "aim.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include <Windows.h>
#include <dwmapi.h>
#include <d3d11.h>
#include <tchar.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

// Keys: Right-Ctrl = menu. F7 = aim on/off. F6 = autofire on/off.

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

struct Overlay {
    HWND hwnd = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* swap = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    int scrW = 0, scrH = 0;
    bool showMenu = false;   // starts hidden; Right-Ctrl opens it
    bool rcPrev = false;
    bool aimOn = true;
    bool f7Prev = false;
    bool autoFire = false;
    bool f6Prev = false;

    static LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        if (m == WM_NCHITTEST) {
            ImGuiContext* ctx = ImGui::GetCurrentContext();
            if (ctx) {
                ImGuiIO& io = ImGui::GetIO();
                if (io.WantCaptureMouse &&
                    ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
                    return HTCLIENT;
            }
            return HTTRANSPARENT;
        }
        if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
        if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
        return DefWindowProc(h, m, w, l);
    }

    bool Create(int w, int h) {
        scrW = w; scrH = h;
        WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, WndProc, 0, 0,
            GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
            L"cs2_aim_overlay", nullptr };
        RegisterClassExW(&wc);
        hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED,
            L"cs2_aim_overlay", L"aim", WS_POPUP,
            0, 0, w, h, nullptr, nullptr, wc.hInstance, nullptr);
        if (!hwnd) return false;
        SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
        MARGINS mg{ -1, -1, -1, -1 };
        DwmExtendFrameIntoClientArea(hwnd, &mg);

        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = 2;
        sd.BufferDesc.Width = w; sd.BufferDesc.Height = h;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        D3D_FEATURE_LEVEL lvl;
        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE,
                nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &swap, &dev, &lvl, &ctx)))
            return false;
        ID3D11Texture2D* back = nullptr;
        swap->GetBuffer(0, IID_PPV_ARGS(&back));
        dev->CreateRenderTargetView(back, nullptr, &rtv);
        back->Release();
        ShowWindow(hwnd, SW_SHOWDEFAULT);
        UpdateWindow(hwnd);
        return true;
    }

    // Global overlay: always on screen, toggles work anywhere.
    // The AIM itself only pulls inside CS2 (AimTick checks focus),
    // so tabbing out is safe — menu just stays where you left it.
    void PollToggleKey() {
        bool rc = (GetAsyncKeyState(VK_RCONTROL) & 0x8000) != 0;
        if (rc && !rcPrev) showMenu = !showMenu;
        rcPrev = rc;
        bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
        if (f7 && !f7Prev) aimOn = !aimOn;
        f7Prev = f7;
        bool f6 = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
        if (f6 && !f6Prev) autoFire = !autoFire;
        f6Prev = f6;
    }

    void UpdateClickThrough() {
        LONG ex = GetWindowLongW(hwnd, GWL_EXSTYLE);
        if (showMenu) ex &= ~WS_EX_TRANSPARENT;
        else ex |= WS_EX_TRANSPARENT;
        SetWindowLongW(hwnd, GWL_EXSTYLE, ex);
    }

    void BeginFrame() {
        PollToggleKey();
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
    }

    void EndFrame() {
        UpdateClickThrough();
        ImGui::Render();
        float clear[4] = { 0, 0, 0, 0 };
        ctx->OMSetRenderTargets(1, &rtv, nullptr);
        ctx->ClearRenderTargetView(rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swap->Present(1, 0);
    }
};

inline void StyleBest() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 8.0f;
    s.ChildRounding = 6.0f;
    s.FrameRounding = 5.0f;
    s.GrabRounding = 5.0f;
    s.PopupRounding = 6.0f;
    s.ScrollbarRounding = 6.0f;
    s.WindowPadding = ImVec2(14, 12);
    s.FramePadding = ImVec2(8, 5);
    s.ItemSpacing = ImVec2(8, 7);
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize = 0.0f;
    ImVec4* c = s.Colors;
    // quiet dark panel, single cyan accent
    c[ImGuiCol_WindowBg] = ImVec4(0.05f, 0.06f, 0.08f, 0.96f);
    c[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.085f, 0.11f, 1.0f);
    c[ImGuiCol_TitleBg] = ImVec4(0.05f, 0.06f, 0.08f, 0.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.05f, 0.06f, 0.08f, 0.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.12f, 0.16f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.14f, 0.17f, 0.23f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.17f, 0.21f, 0.29f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.20f, 0.85f, 0.95f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.35f, 0.95f, 1.00f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.10f, 0.45f, 0.60f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.15f, 0.60f, 0.78f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.20f, 0.72f, 0.90f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.20f, 0.90f, 1.00f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.10f, 0.35f, 0.48f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.14f, 0.48f, 0.62f, 1.0f);
    c[ImGuiCol_Text] = ImVec4(0.88f, 0.91f, 0.94f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.54f, 0.60f, 1.0f);
    c[ImGuiCol_Border] = ImVec4(0.20f, 0.55f, 0.70f, 0.30f);
    c[ImGuiCol_Separator] = ImVec4(0.20f, 0.55f, 0.70f, 0.25f);
}

inline void DrawMenu(AimConfig& cfg, bool aimOn, bool autoFire, int visCount, int skipCount) {
    ImGui::SetNextWindowSize(ImVec2(300, 0), ImGuiCond_FirstUseEver);
    ImGui::Begin("##aimroot", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);

    // one-line status: green live, red off
    if (aimOn) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 1.0f, 0.55f, 1.0f));
        ImGui::Text("AIM ON  (F7)");
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.45f, 1.0f));
        ImGui::Text("AIM OFF  (F7)");
    }
    ImGui::PopStyleColor();

    if (visCount > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 1.0f, 0.55f, 1.0f));
        ImGui::Text("eyes: %d visible", visCount);
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.65f, 0.65f, 0.65f, 1.0f));
        ImGui::Text("eyes: 0 — look at an enemy");
    }
    ImGui::PopStyleColor();
    (void)skipCount;
    ImGui::Spacing();
    ImGui::Separator();

    ImGui::SliderInt("grab range", &cfg.fovPx, 30, 400);
    ImGui::TextDisabled("how far from your crosshair it grabs someone");
    ImGui::SliderFloat("smoothness", &cfg.smooth, 1.0f, 20.0f);
    ImGui::TextDisabled("low = fast + obvious, high = slow + looks human");
    ImGui::SliderFloat("lock strength", &cfg.snap, 0.0f, 1.0f);
    ImGui::TextDisabled("0 = gentle pull, 1 = snaps straight on");
    ImGui::SliderInt("aim height", &cfg.boneHeight, 40, 75);
    ImGui::TextDisabled("where on the body it aims (60 = head)");
    ImGui::Checkbox("only aim while I'm shooting", &cfg.fireMode);
    ImGui::TextDisabled("hold LEFT-CLICK and it sticks to the enemy");
    ImGui::Checkbox("auto-shoot for me (F6)", &cfg.autoFire);

    if (cfg.autoFire) {
        ImGui::SliderInt("time between shots", &cfg.fireDelayMs, 60, 400);
        ImGui::TextDisabled("bigger = calmer, smaller = spicier");
        ImGui::SliderInt("how close before shooting", &cfg.fireRadiusPx, 4, 30);
        ImGui::TextDisabled("only shoots when locked on this tight");
    }
    ImGui::Spacing();

    if (ImGui::Button("reset everything", ImVec2(ImGui::GetContentRegionAvail().x, 28))) {
        bool keepFire = cfg.autoFire;
        AimDefaults(cfg);
        cfg.autoFire = keepFire;
    }
    ImGui::TextDisabled("Right-Ctrl = menu, F7 = aim on/off");
    ImGui::End();
}
