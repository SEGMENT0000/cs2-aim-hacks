#include "overlay.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include <chrono>
#include <thread>
#include <cstdio>

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0); // live log, no buffering
    Memory mem;
    if (!mem.Attach(L"cs2.exe")) { printf("start CS2 first\n"); return 1; }
    mem.clientBase = mem.GetModuleBase(L"client.dll");
    if (!mem.clientBase) { printf("client.dll not found\n"); return 1; }
    printf("attached. client=0x%llX\n", (unsigned long long)mem.clientBase);

    // Self-updating offsets: scan client.dll's own code for fresh
    // addresses every launch. Single exe, nothing else needed.
    uint32_t clientSize = mem.GetModuleSize(L"client.dll");
    sdk::LoadFromDumper(false); // optional: output/*.json fills what it can
    int fresh = sdk::ApplyScan(mem, clientSize); // live scan wins
    printf("[off] scan fresh %d value(s)\n", fresh);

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
        // Single scan per frame, shared by the menu readout + the aim.
        int localTeam = 0, skipCount = 0;
        auto players = GetPlayers(mem, localTeam, &skipCount);
        ViewMatrix vm = mem.Read<ViewMatrix>(mem.clientBase + sdk::dwViewMatrix);
        if (ov.showMenu) DrawMenu(cfg, ov.aimOn, ov.autoFire, (int)players.size(), skipCount);
        ov.EndFrame();
        cfg.autoFire = ov.autoFire;
        if (ov.aimOn) AimTick(mem, cfg, sw, sh, players, vm, localTeam);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    return 0;
}
