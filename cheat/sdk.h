#pragma once
#include <cstdint>

// Bound to output/offsets.json + client_dll.json dumped 2026-09-24.
// Re-run cs2-dumper.exe after each CS2 patch and refresh values here.
namespace sdk {
    // client.dll offsets (from output/offsets.json)
    constexpr uintptr_t dwEntityList           = 40964168;  // 0x2711048
    constexpr uintptr_t dwLocalPlayerPawn      = 39175592;  // 0x255C5A8
    constexpr uintptr_t dwLocalPlayerController= 39007448;  // 0x25334D8
    constexpr uintptr_t dwViewMatrix           = 39196912;  // 0x25618F0
    constexpr uintptr_t dwViewAngles           = 39264536;  // 0x2572118
    constexpr uintptr_t dwCSGOInput            = 39262864;  // 0x2571A90

    // CCSPlayerController fields (from output/client_dll.json)
    constexpr uintptr_t m_hPlayerPawn          = 2348;  // CHandle -> pawn
    constexpr uintptr_t m_iPawnHealth          = 2360;
    constexpr uintptr_t m_bPawnIsAlive         = 2356;

    // C_BaseEntity / C_CSPlayerPawn fields (from output/client_dll.json, 2026-09-23)
    constexpr uintptr_t m_iHealth              = 844;
    constexpr uintptr_t m_iTeamNum             = 999;
    constexpr uintptr_t m_vOldOrigin           = 4700;  // verify per build

    // CBodyComponent / CGameSceneNode (from output/client_dll.json, 2026-09-23)
    constexpr uintptr_t m_pGameSceneNode       = 816;
    constexpr uintptr_t m_vecAbsOrigin_node    = 200;   // CGameSceneNode::m_vecAbsOrigin
    constexpr uintptr_t m_bDormant_node        = 259;   // CGameSceneNode::m_bDormant

    // Visibility (from output/client_dll.json, 2026-09-23)
    // C_CSPlayerPawn::m_entitySpottedState + EntitySpottedState_t::m_bSpottedByMask
    constexpr uintptr_t m_entitySpottedState   = 7816;
    constexpr uintptr_t m_bSpottedByMask       = 12;

    // Entity list: paged array, 512 slots/chunk, identity 0x70.
    // chunk = entityList + 8*(index>>9) + 0x10 ; slot = chunk + 0x70*(index&0x1FF)
    constexpr uintptr_t ENT_IDENTITY_SIZE      = 0x70;
    constexpr uintptr_t ENT_SLOTS_PER_CHUNK    = 512;
}
