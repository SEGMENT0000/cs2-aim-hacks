#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>

class Memory {
public:
    DWORD pid = 0;
    HANDLE hProcess = nullptr;
    uintptr_t clientBase = 0;

    bool Attach(const std::wstring& procName) {
        PROCESSENTRY32W pe{ sizeof(pe) };
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;
        bool found = false;
        if (Process32FirstW(snap, &pe)) {
            do {
                if (procName == pe.szExeFile) { pid = pe.th32ProcessID; found = true; break; }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        if (!found) return false;
        hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
        return hProcess != nullptr;
    }

    uintptr_t GetModuleBase(const std::wstring& modName) {        MODULEENTRY32W me{ sizeof(me) };
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap == INVALID_HANDLE_VALUE) return 0;
        uintptr_t base = 0;
        if (Module32FirstW(snap, &me)) {
            do {
                if (modName == me.szModule) { base = (uintptr_t)me.modBaseAddr; break; }
            } while (Module32NextW(snap, &me));
        }
        CloseHandle(snap);
        return base;
    }

    uint32_t GetModuleSize(const std::wstring& modName) {
        MODULEENTRY32W me{ sizeof(me) };
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap == INVALID_HANDLE_VALUE) return 0;
        uint32_t size = 0;
        if (Module32FirstW(snap, &me)) {
            do {
                if (modName == me.szModule) { size = me.modBaseSize; break; }
            } while (Module32NextW(snap, &me));
        }
        CloseHandle(snap);
        return size;
    }

    template<typename T>
    T Read(uintptr_t addr) {
        T buf{};
        SIZE_T out = 0;
        ReadProcessMemory(hProcess, (LPCVOID)addr, &buf, sizeof(T), &out);
        return buf;
    }

    bool ReadBuf(uintptr_t addr, void* dst, SIZE_T size) {
        SIZE_T out = 0;
        return ReadProcessMemory(hProcess, (LPCVOID)addr, dst, size, &out) && out == size;
    }

    void Detach() {
        if (hProcess) CloseHandle(hProcess);
        hProcess = nullptr; pid = 0; clientBase = 0;
    }
};
