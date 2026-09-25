#pragma once
// Auto-offset loader: reads cs2-dumper output at startup so a CS2
// patch never bricks the exe again. Just re-run cs2-dumper.exe
// (or let us run it for you) and relaunch aim.exe. No rebuild.
#include <cstdint>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdio>

namespace offload {

inline std::string ReadFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Finds `"key" : <number>` at or after startPos. Handles decimal
// (a2x default) and 0x... hex. Returns false if not found.
inline bool FindUint(const std::string& json, const std::string& key,
                     uintptr_t& out, size_t startPos = 0) {
    std::string q = "\"" + key + "\"";
    size_t kp = json.find(q, startPos);
    if (kp == std::string::npos) return false;
    size_t colon = json.find(':', kp + q.size());
    if (colon == std::string::npos) return false;
    size_t p = colon + 1;
    while (p < json.size() && (json[p] == ' ' || json[p] == '\t' ||
                               json[p] == '\r' || json[p] == '\n')) p++;
    if (p >= json.size()) return false;
    try {
        size_t used = 0;
        unsigned long long v = std::stoull(json.c_str() + p, &used, 0);
        if (used == 0) return false;
        out = (uintptr_t)v;
        return true;
    } catch (...) { return false; }
}

// Finds class -> fields -> field inside client_dll.json.
// Format: "ClassName": { "fields": { "m_field": N ...
inline bool FindClassField(const std::string& json, const std::string& cls,
                           const std::string& field, uintptr_t& out) {
    std::string q = "\"" + cls + "\"";
    size_t cp = json.find(q);
    if (cp == std::string::npos) return false;
    // Bound the search to this class block: next class starts with
    // `"metadata"` after fields, so require field before metadata end.
    // Simplest robust bound: search field after cp, then confirm a
    // `"fields"` sits between cp and the field hit.
    size_t fp = json.find("\"" + field + "\"", cp);
    if (fp == std::string::npos) return false;
    size_t fieldsKw = json.rfind("\"fields\"", fp);
    if (fieldsKw == std::string::npos || fieldsKw < cp) return false;
    return FindUint(json, field, out, fp);
}

inline std::string ExeDir() {
    char buf[1024]{};
    DWORD n = GetModuleFileNameA(nullptr, buf, (DWORD)sizeof(buf));
    std::string s(buf, n);
    size_t slash = s.find_last_of("\\/");
    if (slash != std::string::npos) s.resize(slash);
    return s;
}

inline std::vector<std::string> CandidatePaths(const std::string& file) {
    std::string exe = ExeDir();
    return {
        "output/" + file,               // launched from project root
        "../output/" + file,
        "../../output/" + file,         // launched from x64/Release
        exe + "/output/" + file,
        exe + "/../output/" + file,
        exe + "/../../output/" + file,  // exe in x64/Release
    };
}

inline std::string FindFile(const std::string& file) {
    for (auto& p : CandidatePaths(file)) {
        std::ifstream f(p, std::ios::binary);
        if (f) return p;
    }
    return {};
}

} // namespace offload
