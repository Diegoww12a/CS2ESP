#pragma once
#define WIN32_LEAN_AND_MEAN

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <cstdint>
#include <cstddef>
#include <algorithm>

#pragma comment(lib, "Psapi.lib")

#include "Offsets.h"

// ============================================================
//  Memory — acesso read/write ao processo do CS2
// ============================================================
class Memory
{
public:
    DWORD pid{};
    HANDLE process{};
    uintptr_t client{}; // base da client.dll
    uintptr_t engine{}; // base da engine2.dll (reservado)

    ~Memory()
    {
        if (process)
        {
            CloseHandle(process);
            process = nullptr;
        }
    }

    // Sem cópia — handle é recurso único
    Memory() = default;
    Memory(const Memory &) = delete;
    Memory &operator=(const Memory &) = delete;

    // Move — permite retornar de factory
    Memory(Memory &&other) noexcept
        : pid(other.pid), process(other.process), client(other.client), engine(other.engine)
    {
        other.process = nullptr;
        other.pid = 0;
        other.client = 0;
        other.engine = 0;
    }

    Memory &operator=(Memory &&other) noexcept
    {
        if (this != &other)
        {
            if (process)
                CloseHandle(process);
            pid = other.pid;
            process = other.process;
            client = other.client;
            engine = other.engine;
            other.process = nullptr;
            other.pid = 0;
            other.client = 0;
            other.engine = 0;
        }
        return *this;
    }

    // ------------------------------------------------------------
    //  Attach — abre o processo e resolve as bases dos módulos
    // ------------------------------------------------------------
    bool Attach(const wchar_t *procName,
                const wchar_t *moduleClient,
                const wchar_t *moduleEngine = L"engine2.dll")
    {
        pid = GetProcess(procName);
        if (!pid)
            return false;

        // PROCESS_QUERY_LIMITED_INFORMATION é mais permissivo que
        // PROCESS_QUERY_INFORMATION em builds modernas do Windows.
        process = OpenProcess(
            PROCESS_VM_READ |
                PROCESS_VM_WRITE |
                PROCESS_VM_OPERATION |
                PROCESS_QUERY_INFORMATION |
                PROCESS_QUERY_LIMITED_INFORMATION,
            FALSE, pid);
        if (!process)
            return false;

        client = GetModule(pid, moduleClient);
        engine = GetModule(pid, moduleEngine); // opcional

        if (!client)
        {
            CloseHandle(process);
            process = nullptr;
            return false;
        }
        return true;
    }

    // ------------------------------------------------------------
    //  LEITURA
    // ------------------------------------------------------------
    template <typename T>
    bool TryRead(uintptr_t address, T &value) const
    {
        if (!process || !address)
            return false;
        SIZE_T bytes{};
        const BOOL ok = ReadProcessMemory(
            process,
            reinterpret_cast<const void *>(address),
            &value, sizeof(T), &bytes);
        return ok && bytes == sizeof(T);
    }

    bool TryReadRaw(uintptr_t address, void *destination, std::size_t size) const
    {
        if (!process || !address || !destination || !size)
            return false;
        SIZE_T bytes{};
        const BOOL ok = ReadProcessMemory(
            process,
            reinterpret_cast<const void *>(address),
            destination, size, &bytes);
        return ok && bytes == size;
    }

    template <typename T>
    T Read(uintptr_t address) const
    {
        T value{};
        TryRead(address, value);
        return value;
    }

    // ------------------------------------------------------------
    //  ESCRITA
    // ------------------------------------------------------------
    template <typename T>
    bool TryWrite(uintptr_t address, const T &value) const
    {
        if (!process || !address)
            return false;
        SIZE_T bytes{};
        const BOOL ok = WriteProcessMemory(
            process,
            reinterpret_cast<void *>(address),
            &value, sizeof(T), &bytes);
        return ok && bytes == sizeof(T);
    }

    bool TryWriteRaw(uintptr_t address, const void *source, std::size_t size) const
    {
        if (!process || !address || !source || !size)
            return false;
        SIZE_T bytes{};
        const BOOL ok = WriteProcessMemory(
            process,
            reinterpret_cast<void *>(address),
            source, size, &bytes);
        return ok && bytes == size;
    }

    template <typename T>
    void Write(uintptr_t address, const T &value) const
    {
        TryWrite(address, value);
    }

    // ------------------------------------------------------------
    //  Utilidade
    // ------------------------------------------------------------
    bool IsAttached() const { return process != nullptr && client != 0; }

private:
    // ------------------------------------------------------------
    //  Resolução de PID
    // ------------------------------------------------------------
    static DWORD GetProcess(const wchar_t *name)
    {
        if (!name)
            return 0;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return 0;

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        DWORD result = 0;

        if (Process32FirstW(snap, &entry))
        {
            do
            {
                if (_wcsicmp(entry.szExeFile, name) == 0)
                {
                    result = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &entry));
        }
        CloseHandle(snap);
        return result;
    }

    // ------------------------------------------------------------
    //  Resolução de base de módulo
    // ------------------------------------------------------------
    static uintptr_t GetModule(DWORD targetPid, const wchar_t *name)
    {
        if (!targetPid || !name)
            return 0;

        HANDLE proc = OpenProcess(
            PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
            FALSE, targetPid);
        if (!proc)
            return 0;

        HMODULE modules[1024]{};
        DWORD needed{};
        uintptr_t result = 0;

        if (EnumProcessModulesEx(proc, modules, sizeof(modules),
                                 &needed, LIST_MODULES_ALL))
        {
            // Guarda contra truncamento silencioso
            if (needed > sizeof(modules))
            {
                CloseHandle(proc);
                return 0;
            }

            const DWORD count = needed / static_cast<DWORD>(sizeof(HMODULE));
            for (DWORD i = 0; i < count; ++i)
            {
                wchar_t module[MAX_PATH]{};
                if (GetModuleBaseNameW(proc, modules[i], module, MAX_PATH) &&
                    _wcsicmp(module, name) == 0)
                {
                    result = reinterpret_cast<uintptr_t>(modules[i]);
                    break;
                }
            }
        }
        CloseHandle(proc);
        return result;
    }
};