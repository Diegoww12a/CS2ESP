#include "memory.h"

HANDLE Memory::hProcess = nullptr;
DWORD Memory::pid = 0;

bool Memory::Attach(const wchar_t* processName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32W pe = { sizeof(PROCESSENTRY32W) };
    if (Process32FirstW(snapshot, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, processName) == 0) {
                pid = pe.th32ProcessID;
                hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
                break;
            }
        } while (Process32NextW(snapshot, &pe));
    }
    CloseHandle(snapshot);
    return hProcess != nullptr;
}

uintptr_t Memory::GetModuleBase(const wchar_t* moduleName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32W me = { sizeof(MODULEENTRY32W) };
    uintptr_t base = 0;
    if (Module32FirstW(snapshot, &me)) {
        do {
            if (_wcsicmp(me.szModule, moduleName) == 0) {
                base = (uintptr_t)me.modBaseAddr;
                break;
            }
        } while (Module32NextW(snapshot, &me));
    }
    CloseHandle(snapshot);
    return base;
}

void Memory::Detach() {
    if (hProcess) CloseHandle(hProcess);
    hProcess = nullptr;
    pid = 0;
}

uintptr_t Memory::ResolveRIP(uintptr_t instructionAddress, int offsetPos, int instructionLen) {
    if (!hProcess) return 0;
    int32_t offset = 0;
    ReadProcessMemory(hProcess, (LPCVOID)(instructionAddress + offsetPos), &offset, sizeof(offset), nullptr);
    return instructionAddress + instructionLen + offset;
}
