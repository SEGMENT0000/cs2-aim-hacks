#include "overlay.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include <chrono>
#include <thread>
#include <cstdio>

int main() {
    Memory mem;
    if (!mem.Attach(L"cs2.exe")) { printf("start CS2 first\n"); return 1; }
    mem.clientBase = mem.GetModuleBase(L"client.dll");
    if (!mem.clientBase) { printf("client.dll not found\n"); return 1; }
    printf("attached. client=0x%llX\n", (unsigned long long)mem.clientBase);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);

    Overlay ov;
    if (!ov.Create(sw, sh)) { printf("overlay failed\n"); return 1; }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    StyleBest();
    ImGui_ImplWin32_Init(ov.hwnd);
    ImGui_ImplDX11_Init(ov.dev, ov.ctx);

    AimConfig cfg{};
    MSG msg{};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }
        ov.BeginFrame();
        // Live eyes: count visible vs hidden for the menu readout.
        int visCount = 0, skipCount = 0;
        {
            int lt = 0;
            auto ps = GetPlayers(mem, lt, &skipCount);
            visCount = (int)ps.size();
        }
        if (ov.showMenu) DrawMenu(cfg, ov.aimOn, ov.autoFire, visCount, skipCount);
        ov.EndFrame();
        cfg.autoFire = ov.autoFire;
        if (ov.aimOn) AimTick(mem, cfg, sw, sh);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    return 0;
}
