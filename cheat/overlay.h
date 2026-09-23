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
    bool showMenu = true;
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
    s.WindowRounding = 16.0f;
    s.ChildRounding = 12.0f;
    s.FrameRounding = 10.0f;
    s.GrabRounding = 10.0f;
    s.PopupRounding = 12.0f;
    s.ScrollbarRounding = 10.0f;
    s.WindowPadding = ImVec2(22, 18);
    s.FramePadding = ImVec2(12, 8);
    s.ItemSpacing = ImVec2(12, 10);
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize = 0.0f;
    ImVec4* c = s.Colors;
    // near-black glass + cyan accent, warm amber warn
    c[ImGuiCol_WindowBg] = ImVec4(0.045f, 0.055f, 0.075f, 0.97f);
    c[ImGuiCol_ChildBg] = ImVec4(0.07f, 0.085f, 0.11f, 1.0f);
    c[ImGuiCol_TitleBg] = ImVec4(0.045f, 0.055f, 0.075f, 0.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.045f, 0.055f, 0.075f, 0.0f);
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
    c[ImGuiCol_Text] = ImVec4(0.90f, 0.93f, 0.96f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.54f, 0.60f, 1.0f);
    c[ImGuiCol_Border] = ImVec4(0.20f, 0.55f, 0.70f, 0.35f);
    c[ImGuiCol_Separator] = ImVec4(0.20f, 0.55f, 0.70f, 0.30f);
}

inline void StatusPill(bool on, const char* onTxt, const char* offTxt) {
    float t = (float)ImGui::GetTime();
    float pulse = 0.65f + 0.35f * sinf(t * 3.2f);
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 sz(ImGui::GetContentRegionAvail().x, 34);
    ImU32 bg = on ? IM_COL32(10, 70, 60, 255) : IM_COL32(80, 28, 30, 255);
    ImU32 edge = on ? IM_COL32(40, (int)(200 * pulse + 55), 150, 255) : IM_COL32(200, 90, 90, 160);
    dl->AddRectFilled(p, ImVec2(p.x + sz.x, p.y + sz.y), bg, 10.0f);
    dl->AddRect(p, ImVec2(p.x + sz.x, p.y + sz.y), edge, 10.0f, 0, 2.0f);
    ImGui::Dummy(sz);
    ImVec2 tp(p.x + 14, p.y + 8);
    dl->AddText(tp, IM_COL32(235, 245, 250, 255), on ? onTxt : offTxt);
}

inline void DrawMenu(AimConfig& cfg, bool aimOn, bool autoFire, int visCount, int skipCount) {
    ImGui::SetNextWindowSize(ImVec2(460, 0), ImGuiCond_FirstUseEver);
    ImGui::Begin("##aimroot", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize);

    // header: custom title row (no OS title bar)
    float t = (float)ImGui::GetTime();
    float glow = 0.5f + 0.5f * sinf(t * 2.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 hp = ImGui::GetCursorScreenPos();
    dl->AddText(ImVec2(hp.x, hp.y), IM_COL32(120, 220, 255, 255), "RHYS // AIM");
    ImVec2 sp = ImVec2(hp.x, hp.y + 24);
    dl->AddLine(sp, ImVec2(sp.x + 120 + 60 * glow, sp.y), IM_COL32(60, 180, 230, 200), 2.0f);
    ImGui::Dummy(ImVec2(10, 30));
    ImGui::TextDisabled("right-ctrl menu  ·  F7 aim  ·  F6 autofire");
    ImGui::Spacing();

    StatusPill(aimOn, "AIM LIVE — pulling inside circle   (F7: off)", "AIM OFF — legit mode   (F7: on)");
    ImGui::Spacing();
    StatusPill(autoFire, "AUTOFIRE ON — fires when locked   (F6: off)", "AUTOFIRE OFF   (F6: on)");
    ImGui::Spacing();
    // Live debug: what the cheat sees RIGHT NOW.
    if (visCount > 0) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 1.0f, 0.55f, 1.0f));
        ImGui::Text("eyes: %d visible enemy  |  %d hidden", visCount, skipCount);
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.55f, 0.45f, 1.0f));
        ImGui::Text("eyes: 0 visible  (%d hidden) — look AT an enemy", skipCount);
    }
    ImGui::PopStyleColor();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Reach");
    ImGui::TextDisabled("how far it grabs — small stays innocent");
    ImGui::SliderInt("##circle", &cfg.fovPx, 30, 400);

    ImGui::Text("Glide");
    ImGui::TextDisabled("low = fast + snappy · high = slow + human");
    ImGui::SliderFloat("##glide", &cfg.smooth, 1.0f, 20.0f);

    ImGui::Text("Snap");
    ImGui::TextDisabled("0 = gentle drift · 1 = instant lock");
    ImGui::SliderFloat("##snap", &cfg.snap, 0.0f, 1.0f);

    ImGui::Text("Height");
    ImGui::TextDisabled("55 neck · 60 head");
    ImGui::SliderInt("##height", &cfg.boneHeight, 40, 75);
    ImGui::Spacing();
    ImGui::Checkbox("FIRE-MODE: aim only while firing (Mouse1 held)", &cfg.fireMode);
    ImGui::TextDisabled("off = always pulls · on = sprays stick to enemy");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("AUTOFIRE");
    ImGui::TextDisabled("clicks only when locked tight on a visible enemy");
    ImGui::SliderInt("##firedelay", &cfg.fireDelayMs, 60, 400);
    ImGui::TextDisabled("delay ms — 120 human · 60 spicy");
    ImGui::SliderInt("##fireradius", &cfg.fireRadiusPx, 4, 30);
    ImGui::TextDisabled("lock radius px — smaller = surer shots");
    ImGui::Spacing();

    if (ImGui::Button("RESET ALL TO DEFAULTS", ImVec2(ImGui::GetContentRegionAvail().x, 36))) {
        bool keepFire = cfg.autoFire;
        AimDefaults(cfg);
        cfg.autoFire = keepFire;
    }
    ImGui::TextDisabled("reset tunes aim — never touches on/off");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("CS2 focused only · tab out sleeps · external, no injection · visible enemies only");
    ImGui::End();
}
