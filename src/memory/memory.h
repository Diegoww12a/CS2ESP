#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <string>

class Memory {
public:
    static bool Attach(const wchar_t* processName);
    static uintptr_t GetModuleBase(const wchar_t* moduleName);
    static void Detach();

    template<typename T>
    static T Read(uintptr_t address) {
        T buffer = {};
        if (hProcess) {
            ReadProcessMemory(hProcess, (LPCVOID)address, &buffer, sizeof(T), nullptr);
        }
        return buffer;
    }

    template<typename T>
    static bool ReadRaw(uintptr_t address, T* buffer, size_t size) {
        if (!hProcess) return false;
        return ReadProcessMemory(hProcess, (LPCVOID)address, buffer, size, nullptr) != 0;
    }

    static uintptr_t ResolveRIP(uintptr_t instructionAddress, int offsetPos, int instructionLen);

private:
    static HANDLE hProcess;
    static DWORD pid;
};
