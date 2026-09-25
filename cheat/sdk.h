#pragma once
#include <cstdint>
#include <cstdio>
#include "offsets.h"
#include "scan.h"

// Offsets: self-scanned from client.dll's own code every launch.
// Hardcoded numbers below are FALLBACKS (last known good) so the exe
// still runs even if every pattern misses. Fresh values from the live
// scan overwrite these at startup. output/*.json fills gaps if present.
namespace sdk {
    // client.dll offsets (fallbacks = live values 2026-09-25, scan refreshes at startup)
    inline uintptr_t dwEntityList            = 0x27130E8;
    inline uintptr_t dwLocalPlayerPawn       = 0x255E658;
    inline uintptr_t dwLocalPlayerController = 0x2535598;
    inline uintptr_t dwViewMatrix            = 0x25639A0;
    inline uintptr_t dwViewAngles            = 0x25741C8;
    inline uintptr_t dwCSGOInput             = 0x2573B40;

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

    // Self-scan: finds fresh offsets inside client.dll at startup.
    // Call with attached Memory after clientBase is set. Anything the
    // scan misses keeps its fallback (or json override below).
    template<typename TMem>
    inline int ApplyScan(TMem& mem, uint32_t clientSize) {
        scan::Result r = scan::ScanClient(mem, mem.clientBase, clientSize);
        int n = 0;
        auto grab = [&](uintptr_t& dst, uintptr_t fresh, const char* name) {
            if (fresh && fresh != dst) {
                printf("[off] %-22s 0x%llX -> 0x%llX\n",
                       name, (unsigned long long)dst, (unsigned long long)fresh);
                dst = fresh; n++;
            }
        };
        grab(dwEntityList, r.entityList, "dwEntityList");
        grab(dwLocalPlayerPawn, r.localPawn, "dwLocalPlayerPawn");
        grab(dwLocalPlayerController, r.localController, "dwLocalPlayerController");
        grab(dwViewMatrix, r.viewMatrix, "dwViewMatrix");
        grab(dwViewAngles, r.viewAngles, "dwViewAngles");
        grab(dwCSGOInput, r.csgoInput, "dwCSGOInput");
        return n;
    }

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
