#pragma once
#include <cstdint>
#include <cstdio>
#include "offsets.h"

// Offsets: runtime-loaded from cs2-dumper output every launch.
// Hardcoded numbers below are FALLBACKS (last known good) so the exe
// still runs even if the json files are missing. Fresh values from
// output/offsets.json + output/client_dll.json overwrite these at startup.
namespace sdk {
    // client.dll offsets (fallback, refreshed at startup from offsets.json)
    inline uintptr_t dwEntityList            = 40964168;  // 0x2711048
    inline uintptr_t dwLocalPlayerPawn       = 39175592;  // 0x255C5A8
    inline uintptr_t dwLocalPlayerController = 39007448;  // 0x25334D8
    inline uintptr_t dwViewMatrix            = 39196912;  // 0x25618F0
    inline uintptr_t dwViewAngles            = 39264536;  // 0x2572118
    inline uintptr_t dwCSGOInput             = 39262864;  // 0x2571A90

    // CCSPlayerController fields (fallback, refreshed from client_dll.json)
    inline uintptr_t m_hPlayerPawn           = 2348;
    inline uintptr_t m_iPawnHealth           = 2360;
    inline uintptr_t m_bPawnIsAlive          = 2356;

    // C_BaseEntity / C_CSPlayerPawn fields (fallback)
    inline uintptr_t m_iHealth               = 844;
    inline uintptr_t m_iTeamNum              = 999;
    inline uintptr_t m_vOldOrigin            = 4700;

    // CBodyComponent / CGameSceneNode (fallback)
    inline uintptr_t m_pGameSceneNode        = 816;
    inline uintptr_t m_vecAbsOrigin_node     = 200;
    inline uintptr_t m_bDormant_node         = 259;

    // Visibility (fallback)
    inline uintptr_t m_entitySpottedState    = 7816;
    inline uintptr_t m_bSpottedByMask        = 12;

    // Entity list: paged array, 512 slots/chunk, identity 0x70.
    // chunk = entityList + 8*(index>>9) + 0x10 ; slot = chunk + 0x70*(index&0x1FF)
    inline uintptr_t ENT_IDENTITY_SIZE       = 0x70;
    inline uintptr_t ENT_SLOTS_PER_CHUNK     = 512;

    // Reads dumper json next to the project/exe and overwrites the
    // fallbacks above. Returns number of values refreshed.
    // Set tryRunDumper=true to auto-run cs2-dumper.exe first when CS2
    // is already running (it needs the game open to scan).
    inline int LoadFromDumper(bool tryRunDumper = true) {
        int n = 0;
        auto grab = [&](uintptr_t& dst, uintptr_t fresh, const char* name) {
            if (fresh && fresh != dst) {
                printf("[off] %-22s 0x%llX -> 0x%llX\n",
                       name, (unsigned long long)dst, (unsigned long long)fresh);
                dst = fresh; n++;
            }
        };

        std::string offPath = offload::FindFile("offsets.json");
        std::string cliPath = offload::FindFile("client_dll.json");

        // One auto-heal attempt: run the dumper sitting next to the
        // project so today's numbers exist, then look again.
        if ((offPath.empty() || cliPath.empty()) && tryRunDumper) {
            for (auto& p : offload::CandidatePaths("cs2-dumper.exe")) {
                // dumper path is the exe itself, not output/ subdir
                std::string dp = p;
                const char* tag = "/output/cs2-dumper.exe";
                size_t pos = dp.find(tag);
                if (pos != std::string::npos) dp = dp.substr(0, pos) + "/cs2-dumper.exe";
                else {
                    pos = dp.find("output/");
                    if (pos == std::string::npos) continue;
                    dp = dp.substr(0, pos) + "cs2-dumper.exe";
                }
                FILE* probe = fopen(dp.c_str(), "rb");
                if (!probe) continue;
                fclose(probe);
                printf("[off] json missing, running %s ...\n", dp.c_str());
                std::string cmd = "\"" + dp + "\"";
                size_t slash = dp.find_last_of("/\\");
                if (slash != std::string::npos) {
                    std::string dir = dp.substr(0, slash);
                    cmd = "cd /d \"" + dir + "\" && \"./" +
                          dp.substr(slash + 1) + "\"";
                }
                system(cmd.c_str());
                offPath = offload::FindFile("offsets.json");
                cliPath = offload::FindFile("client_dll.json");
                break;
            }
        }

        if (!offPath.empty()) {
            std::string j = offload::ReadFile(offPath);
            printf("[off] offsets: %s\n", offPath.c_str());
            uintptr_t v = 0;
            if (offload::FindUint(j, "dwEntityList", v))            grab(dwEntityList, v, "dwEntityList");
            if (offload::FindUint(j, "dwLocalPlayerPawn", v))       grab(dwLocalPlayerPawn, v, "dwLocalPlayerPawn");
            if (offload::FindUint(j, "dwLocalPlayerController", v)) grab(dwLocalPlayerController, v, "dwLocalPlayerController");
            if (offload::FindUint(j, "dwViewMatrix", v))            grab(dwViewMatrix, v, "dwViewMatrix");
            if (offload::FindUint(j, "dwViewAngles", v))            grab(dwViewAngles, v, "dwViewAngles");
            if (offload::FindUint(j, "dwCSGOInput", v))             grab(dwCSGOInput, v, "dwCSGOInput");
        } else {
            printf("[off] offsets.json not found, using fallback numbers\n");
        }

        if (!cliPath.empty()) {
            std::string j = offload::ReadFile(cliPath);
            printf("[off] schema: %s\n", cliPath.c_str());
            uintptr_t v = 0;
            if (offload::FindClassField(j, "CCSPlayerController", "m_hPlayerPawn", v)) grab(m_hPlayerPawn, v, "m_hPlayerPawn");
            if (offload::FindClassField(j, "C_BaseEntity", "m_iHealth", v))            grab(m_iHealth, v, "m_iHealth");
            if (offload::FindClassField(j, "C_BaseEntity", "m_iTeamNum", v))           grab(m_iTeamNum, v, "m_iTeamNum");
            if (offload::FindClassField(j, "C_BaseEntity", "m_pGameSceneNode", v))     grab(m_pGameSceneNode, v, "m_pGameSceneNode");
            if (offload::FindClassField(j, "CGameSceneNode", "m_vecAbsOrigin", v))     grab(m_vecAbsOrigin_node, v, "m_vecAbsOrigin");
            if (offload::FindClassField(j, "CGameSceneNode", "m_bDormant", v))         grab(m_bDormant_node, v, "m_bDormant");
            if (offload::FindClassField(j, "C_CSPlayerPawn", "m_entitySpottedState", v)) grab(m_entitySpottedState, v, "m_entitySpottedState");
            if (offload::FindClassField(j, "EntitySpottedState_t", "m_bSpottedByMask", v)) grab(m_bSpottedByMask, v, "m_bSpottedByMask");
        } else {
            printf("[off] client_dll.json not found, using fallback numbers\n");
        }

        printf("[off] refreshed %d value(s)\n", n);
        return n;
    }
}
