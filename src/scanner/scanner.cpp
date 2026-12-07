#include "scanner.h"
#include "memory/memory.h"
#include <psapi.h>

Scanner::Scanner(uintptr_t moduleBase) : base(moduleBase), size(0) {}

uintptr_t Scanner::ScanPattern(const std::string& moduleName, const std::string& pattern) {
    // Obt?m o tamanho do m?dulo
    MODULEINFO mi = {0};
    HMODULE hMod = GetModuleHandleA(moduleName.c_str());
    if (!hMod) return 0;
    GetModuleInformation(GetCurrentProcess(), hMod, &mi, sizeof(mi));
    size = mi.SizeOfImage;

    // L? a mem?ria do m?dulo do processo alvo
    std::vector<uint8_t> buffer(size);
    if (!Memory::ReadRaw(base, buffer.data(), size)) return 0;

    // Converte padr?o para bytes e m?scara
    std::vector<uint8_t> bytes;
    std::vector<bool> mask;
    size_t pos = 0;
    while (pos < pattern.size()) {
        if (pattern[pos] == ' ') { pos++; continue; }
        if (pattern[pos] == '?') {
            bytes.push_back(0);
            mask.push_back(false);
            pos++;
            if (pos < pattern.size() && pattern[pos] == '?') pos++;
        } else {
            uint8_t byte = (uint8_t)strtoul(pattern.substr(pos, 2).c_str(), nullptr, 16);
            bytes.push_back(byte);
            mask.push_back(true);
            pos += 2;
        }
    }

    // Varredura
    for (size_t i = 0; i <= size - bytes.size(); ++i) {
        bool found = true;
        for (size_t j = 0; j < bytes.size(); ++j) {
            if (mask[j] && buffer[i + j] != bytes[j]) {
                found = false;
                break;
            }
        }
        if (found) return base + i;
    }
    return 0;
}
