#pragma once
#include "memory.h"
#include "sdk.h"
#include <cmath>
#include <vector>
#include <chrono>
#include <thread>

struct Vec3 { float x, y, z; };
struct ViewMatrix { float m[4][4]; };

struct Player {
    Vec3 pos{};
    uintptr_t pawn = 0;
    int health = 0;
    int team = 0;
    bool valid = false;
    bool visible = false;
};

// Entity list: paged array, 512 slots/chunk, identity 0x70.
// identity +0x0 = entity ptr, +0x10 = handle.
// chunk = entityList + 8*(index>>9) + 0x10 ; slot = chunk + 0x70*(index&0x1FF).
// Entry 1: index -> controller. Entry 2: pawn handle -> pawn.
inline uintptr_t GetPawnFromHandle(Memory& mem, uintptr_t entityList, uint32_t handle) {
    int index = handle & 0x7FFF;
    if (index <= 0) return 0;
    uintptr_t listEntry2 = mem.Read<uintptr_t>(entityList + 0x8 * (index >> 9) + 0x10);
    if (!listEntry2) return 0;
    uintptr_t ident = listEntry2 + sdk::ENT_IDENTITY_SIZE * (index & 0x1FF);
    return mem.Read<uintptr_t>(ident + 0x0);
}

inline std::vector<Player> GetPlayers(Memory& mem, int& localTeam, int* hiddenOut) {
    if (hiddenOut) *hiddenOut = 0;
    std::vector<Player> out;
    uintptr_t localPawn = mem.Read<uintptr_t>(mem.clientBase + sdk::dwLocalPlayerPawn);
    if (!localPawn) return out;
    localTeam = mem.Read<int>(localPawn + sdk::m_iTeamNum);

    uintptr_t entityList = mem.Read<uintptr_t>(mem.clientBase + sdk::dwEntityList);
    if (!entityList) return out;

    // Controller -> pawn handle -> pawn. Dormant ghosts skipped.
    for (int i = 1; i < 64; i++) {
        uintptr_t listEntry = mem.Read<uintptr_t>(entityList + 0x8 * (i >> 9) + 0x10);
        if (!listEntry) continue;
        uintptr_t controller = mem.Read<uintptr_t>(listEntry + sdk::ENT_IDENTITY_SIZE * (i & 0x1FF));
        if (!controller) continue;
        uint32_t pawnHandle = mem.Read<uint32_t>(controller + sdk::m_hPlayerPawn); // m_hPlayerPawn
        if (!pawnHandle || pawnHandle == 0xFFFFFFFF) continue;
        if ((pawnHandle & 0x7FFF) == 0) continue;
        uintptr_t pawn = GetPawnFromHandle(mem, entityList, pawnHandle);
        if (!pawn || pawn == localPawn) continue;
        int hp = mem.Read<int>(pawn + sdk::m_iHealth);
        if (hp <= 0 || hp > 100) continue;
        int team = mem.Read<int>(pawn + sdk::m_iTeamNum);
        if (team != 2 && team != 3) continue;
        if (team == localTeam) continue;
        // Dormant = out of PVS. Skip ghosts, keep everything else.
        Player p{};
        p.health = hp;
        p.team = team;
        p.visible = true;
        p.pawn = pawn;
        uintptr_t node = mem.Read<uintptr_t>(pawn + sdk::m_pGameSceneNode);
        if (!node) continue;
        if (mem.Read<unsigned char>(node + sdk::m_bDormant_node)) { if (hiddenOut) (*hiddenOut)++; continue; }
        mem.ReadBuf(node + sdk::m_vecAbsOrigin_node, &p.pos, sizeof(Vec3));
        if (p.pos.x == 0 && p.pos.y == 0) continue;
        p.valid = true;
        out.push_back(p);
    }
    return out;
}

inline std::vector<Player> GetPlayers(Memory& mem, int& localTeam) {
    return GetPlayers(mem, localTeam, nullptr);
}

inline bool WorldToScreen(const Vec3& world, const ViewMatrix& vm, int sw, int sh, Vec3& out) {
    float x = vm.m[0][0]*world.x + vm.m[0][1]*world.y + vm.m[0][2]*world.z + vm.m[0][3];
    float y = vm.m[1][0]*world.x + vm.m[1][1]*world.y + vm.m[1][2]*world.z + vm.m[1][3];
    float w = vm.m[3][0]*world.x + vm.m[3][1]*world.y + vm.m[3][2]*world.z + vm.m[3][3];
    if (w < 0.01f) return false;
    float inv = 1.0f / w;
    x *= inv; y *= inv;
    out.x = (sw * 0.5f) + (x * sw * 0.5f);
    out.y = (sh * 0.5f) - (y * sh * 0.5f);
    out.z = 0;
    return true;
}

struct AimConfig {
    int   fovPx = 150;
    float smooth = 3.0f;
    float snap = 0.7f;
    float assistStrength = 0.35f;
    int   boneHeight = 60;
    bool  autoFire = false;   // F6. fires when locked tight.
    int   fireDelayMs = 120;  // human gap between shots.
    int   fireRadiusPx = 10;  // only fires when crosshair this close.
    bool  fireMode = false;   // menu toggle: aim ONLY while firing (Mouse1).
};

inline void AimDefaults(AimConfig& cfg) {
    cfg.fovPx = 150;
    cfg.smooth = 3.0f;
    cfg.snap = 0.7f;
    cfg.assistStrength = 0.35f;
    cfg.boneHeight = 60;
    cfg.fireDelayMs = 120;
    cfg.fireRadiusPx = 10;
    // autoFire + fireMode left as-is: reset tunes, never re-arms.
}

inline void AimTick(Memory& mem, const AimConfig& cfg, int sw, int sh,
                    const std::vector<Player>& players, const ViewMatrix& vm, int localTeam) {
    // Only aim when CS2 is the focused window — never drag the cursor
    // when she's tabbed out or in menus.
    HWND fg = GetForegroundWindow();
    DWORD fgPid = 0;
    GetWindowThreadProcessId(fg, &fgPid);
    if (fgPid != mem.pid) return;

    // Fire-mode: aim ONLY while she's holding Mouse1 (firing).
    // Off = aim always pulls when CS2 focused. Menu toggle, no key.
    if (cfg.fireMode && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) return;

    float cx = sw * 0.5f, cy = sh * 0.5f;
    if (players.empty()) return;

    float bestDist = (float)cfg.fovPx;
    Vec3 bestScreen{};
    uintptr_t bestPawn = 0;
    Vec3 bestWorld{};

    for (auto& p : players) {
        if (!p.valid || p.team == localTeam) continue;
        Vec3 bone = p.pos; bone.z += (float)cfg.boneHeight;
        Vec3 scr{};
        if (!WorldToScreen(bone, vm, sw, sh, scr)) continue;
        float dx = scr.x - cx, dy = scr.y - cy;
        float d = sqrtf(dx*dx + dy*dy);
        if (d < bestDist) { bestDist = d; bestScreen = scr; bestPawn = p.pawn; bestWorld = p.pos; }
    }
    if (bestDist >= (float)cfg.fovPx) return;

    // Wall-ghost kill: same pawn + frozen world pos while her view
    // moves = echo. Drop it, force re-acquire.
    {
        static uintptr_t gPawn = 0;
        static Vec3 gWorld{};
        static Vec3 gView{};
        static int gFrozen = 0;
        Vec3 view = mem.Read<Vec3>(mem.clientBase + sdk::dwViewAngles);
        float moved = fabsf(bestWorld.x - gWorld.x) + fabsf(bestWorld.y - gWorld.y) + fabsf(bestWorld.z - gWorld.z);
        float viewMoved = fabsf(view.x - gView.x) + fabsf(view.y - gView.y);
        if (bestPawn != gPawn) { gPawn = bestPawn; gWorld = bestWorld; gView = view; gFrozen = 0; }
        else if (moved < 0.5f && viewMoved > 0.3f) {
            // she looks around but target never moves in the world = echo
            if (++gFrozen > 30) { gFrozen = 0; return; }
        } else { gWorld = bestWorld; gView = view; gFrozen = 0; }
    }

    // Stale-lock guard: glued 40 ticks without closing = frozen echo.
    // Drop the tick, force re-acquire. Closing targets are immune.
    static uintptr_t lockPawn = 0;
    static float lockDist = 0;
    static int lockStale = 0;
    if (bestPawn != lockPawn) { lockPawn = bestPawn; lockDist = bestDist; lockStale = 0; }
    else {
        if (bestDist >= lockDist - 0.5f) lockStale++;
        else { lockDist = bestDist; lockStale = 0; }
        if (lockStale > 40) { lockStale = 0; return; }
    }

    float dx = bestScreen.x - cx;
    float dy = bestScreen.y - cy;

    // snap blends smooth -> instant: effective divisor shrinks as snap rises.
    float div = cfg.smooth * (1.0f - cfg.snap) + 1.0f * cfg.snap;
    if (div < 1.0f) div = 1.0f;
    float sx = dx / div;
    float sy = dy / div;
    if (fabsf(sx) < 0.5f && fabsf(dx) > 0.5f) sx = (dx > 0 ? 0.5f : -0.5f);
    if (fabsf(sy) < 0.5f && fabsf(dy) > 0.5f) sy = (dy > 0 ? 0.5f : -0.5f);

    static float jitter = 0.0f;
    jitter += 0.37f;
    sx += sinf(jitter) * 0.15f;
    sy += cosf(jitter * 1.3f) * 0.15f;

    mouse_event(MOUSEEVENTF_MOVE, (DWORD)sx, (DWORD)sy, 0, 0);

    // Autofire (F6): locked tight + focused + human cadence.
    if (cfg.autoFire && bestDist <= (float)cfg.fireRadiusPx) {
        static DWORD lastShot = 0;
        DWORD now = GetTickCount();
        DWORD gap = (DWORD)cfg.fireDelayMs;
        if (gap < 60) gap = 60;
        if (now - lastShot >= gap) {
            mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
            mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
            lastShot = GetTickCount();
        }
    }
}

// Compat wrapper: fetches once, forwards. Prefer the vector overload
// from the main loop so menu + aim share a single scan per frame.
inline void AimTick(Memory& mem, const AimConfig& cfg, int sw, int sh) {
    ViewMatrix vm = mem.Read<ViewMatrix>(mem.clientBase + sdk::dwViewMatrix);
    int localTeam = 0;
    auto players = GetPlayers(mem, localTeam);
    AimTick(mem, cfg, sw, sh, players, vm, localTeam);
}
