#pragma once
// Self-scanner: finds fresh CS2 offsets by scanning client.dll's own
// code at startup. Same patterns cs2-dumper uses, run inside our exe.
// No json, no dumper, no sidecar files — single exe, every patch.
#include "memory.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace scan {

struct Result {
    uintptr_t entityList = 0;
    uintptr_t localPawn = 0;
    uintptr_t localController = 0;
    uintptr_t viewMatrix = 0;
    uintptr_t viewAngles = 0;
    uintptr_t csgoInput = 0;
};

// "48 89 0D ? ? ? ? E9" -> bytes, -1 = wildcard.
inline std::vector<int> Parse(const char* pat) {
    std::vector<int> out;
    const char* p = pat;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        if (*p == '?') { out.push_back(-1); p += (*p && *(p + 1) == '?' ? 2 : 1); }
        else {
            unsigned v = 0;
            sscanf(p, "%2x", &v);
            out.push_back((int)v);
            p += 2;
        }
    }
    return out;
}

inline uintptr_t Find(const uint8_t* buf, size_t size, const std::vector<int>& pat) {
    if (pat.empty() || pat.size() > size) return 0;
    size_t n = pat.size();
    for (size_t i = 0; i + n <= size; i++) {
        bool ok = true;
        for (size_t k = 0; k < n; k++) {
            if (pat[k] >= 0 && buf[i + k] != (uint8_t)pat[k]) { ok = false; break; }
        }
        if (ok) return (uintptr_t)i; // RVA inside .text
    }
    return 0;
}

inline int32_t Disp32(const uint8_t* buf, uintptr_t rva, int at) {
    int32_t d = 0;
    memcpy(&d, buf + rva + at, 4);
    return d;
}
inline uint32_t U32(const uint8_t* buf, uintptr_t rva, int at) {
    uint32_t v = 0;
    memcpy(&v, buf + rva + at, 4);
    return v;
}

// rip = matchRVA + instrLen + disp32 -> module offset of the global.
inline uintptr_t Rip(const uint8_t* buf, uintptr_t rva, int instrLen, int dispAt) {
    return (uintptr_t)((int64_t)rva + instrLen + Disp32(buf, rva, dispAt));
}

// Reads EVERY executable section of a remote module (.text + friends).
struct CodeSec { uintptr_t rva = 0; std::vector<uint8_t> bytes; };
inline bool ReadCode(Memory& mem, uintptr_t base, std::vector<CodeSec>& out) {
    uint8_t head[0x1000]{};
    if (!mem.ReadBuf(base, head, sizeof(head))) return false;
    uint32_t e_lfanew = 0;
    memcpy(&e_lfanew, head + 0x3C, 4);
    if (e_lfanew > 0x800) return false;
    uint16_t numSec = 0;
    memcpy(&numSec, head + e_lfanew + 6, 2);
    uint16_t optSize = 0;
    memcpy(&optSize, head + e_lfanew + 20, 2);
    uintptr_t secBase = (uintptr_t)e_lfanew + 24 + optSize;
    for (int i = 0; i < numSec && i < 64; i++) {
        uint8_t* s = head + secBase + i * 40;
        uint32_t chr = 0, vsize = 0, vaddr = 0;
        memcpy(&vsize, s + 8, 4);
        memcpy(&vaddr, s + 12, 4);
        memcpy(&chr, s + 36, 4);
        if (chr & 0x20000000) { // IMAGE_SCN_MEM_EXECUTE
            CodeSec s;
            s.rva = vaddr;
            s.bytes.resize(vsize);
            // Chunked: one giant RPM can fail, 16MB bites don't.
            const size_t CH = 16 * 1024 * 1024;
            bool bad = false;
            for (size_t done = 0; done < vsize;) {
                size_t n = vsize - done > CH ? CH : vsize - done;
                if (!mem.ReadBuf(base + vaddr + done, s.bytes.data() + done, n)) { bad = true; break; }
                done += n;
            }
            if (!bad && !s.bytes.empty()) out.push_back(std::move(s));
        }
    }
    return !out.empty();
}

inline bool Sane(uintptr_t off, uint32_t modSize) {
    return off > 0x1000 && off < modSize;
}

inline Result ScanClient(Memory& mem, uintptr_t base, uint32_t modSize) {
    Result r;
    int ok = 0;
    printf("[scan] reading client.dll code...\n");
    std::vector<CodeSec> secs;
    if (!ReadCode(mem, base, secs)) { printf("[scan] code read failed\n"); return r; }
    size_t total = 0;
    for (auto& s : secs) total += s.bytes.size();
    printf("[scan] %d exec sections, %.1f MB, scanning...\n", (int)secs.size(), total / 1048576.0);

    // First hit across executable sections wins (pelite finds_code order).
    auto findAll = [&](const std::vector<int>& pat, const uint8_t*& b, uintptr_t& secRva) -> uintptr_t {
        for (auto& s : secs) {
            uintptr_t m = Find(s.bytes.data(), s.bytes.size(), pat);
            if (m) { b = s.bytes.data(); secRva = s.rva; return m; }
        }
        return 0;
    };

    auto rip = [&](const char* pat, int len, int dispAt, uintptr_t& dst, const char* name) {
        const uint8_t* b = nullptr;
        uintptr_t secRva = 0;
        uintptr_t m = findAll(Parse(pat), b, secRva);
        if (!m) { printf("[scan] %-18s pattern miss\n", name); return; }
        uintptr_t off = secRva + Rip(b, m, len, dispAt);
        if (!Sane(off, modSize)) { printf("[scan] %-18s insane 0x%llX\n", name, (unsigned long long)off); return; }
        dst = off; ok++;
        printf("[scan] %-18s 0x%llX\n", name, (unsigned long long)off);
    };

    rip("48 89 0D ? ? ? ? E9 ? ? ? ? CC", 7, 3, r.entityList, "dwEntityList");
    rip("48 8B 05 ? ? ? ? 41 89 BE", 7, 3, r.localController, "dwLocalPlayerCtrl");
    rip("48 8D 0D ? ? ? ? 48 C1 E0 06", 7, 3, r.viewMatrix, "dwViewMatrix");
    rip("48 89 05 ? ? ? ? 0F 57 C0 0F 11 05", 7, 3, r.csgoInput, "dwCSGOInput");

    // dwViewAngles hangs off dwCSGOInput's instruction.
    if (r.csgoInput) {
        const uint8_t* b = nullptr;
        uintptr_t secRva = 0;
        (void)secRva;
        uintptr_t m = findAll(Parse("F2 42 0F 10 84 28 ? ? ? ?"), b, secRva);
        if (m) {
            uintptr_t off = r.csgoInput + U32(b, m, 6);
            if (Sane(off, modSize)) { r.viewAngles = off; ok++; printf("[scan] %-18s 0x%llX\n", "dwViewAngles", (unsigned long long)off); }
        } else printf("[scan] dwViewAngles       pattern miss\n");
    }

    // dwLocalPlayerPawn hangs off dwPrediction's instruction.
    // Prediction's padding length drifts between builds, so match the
    // head (lea + ret) and validate the padding + next prologue by hand.
    {
        std::vector<int> head = Parse("48 8D 05 ? ? ? ? C3");
        uintptr_t pred = 0;
        for (auto& s : secs) {
            const uint8_t* sb = s.bytes.data();
            size_t sn = s.bytes.size();
            for (size_t i = 0; i + 16 <= sn; i++) {
                size_t k = 0;
                for (; k < head.size(); k++)
                    if (head[k] >= 0 && sb[i + k] != (uint8_t)head[k]) break;
                if (k != head.size()) continue;
                size_t p = i + 8; // past lea+ret
                while (p < sn && sb[p] == 0xCC && p - (i + 8) < 32) p++;
                if (p + 5 <= sn && sb[p] == 0x40 && sb[p+1] == 0x53 &&
                    sb[p+2] == 0x56 && sb[p+3] == 0x41 && sb[p+4] == 0x54) {
                    pred = s.rva + (uintptr_t)((int64_t)i + 7 + Disp32(sb, (uintptr_t)i, 3));
                    break;
                }
            }
            if (pred) break;
        }
        if (pred) {
            const uint8_t* b2 = nullptr;
            uintptr_t secRva2 = 0;
            uintptr_t m2 = findAll(Parse("4C 39 B6 ? ? ? ? 74 ? 44 88 BE"), b2, secRva2);
            if (m2) {
                uintptr_t off = pred + U32(b2, m2, 3);
                if (Sane(off, modSize)) { r.localPawn = off; ok++; printf("[scan] %-18s 0x%llX\n", "dwLocalPlayerPawn", (unsigned long long)off); }
            } else printf("[scan] dwLocalPlayerPawn  pattern miss\n");
        } else printf("[scan] dwPrediction       pattern miss\n");
    }

    printf("[scan] %d/6 fresh\n", ok);
    return r;
}

} // namespace scan
