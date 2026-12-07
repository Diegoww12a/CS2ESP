#pragma once
#include <windows.h>
#include <string>
#include <vector>

class Scanner {
public:
    Scanner(uintptr_t moduleBase);
    uintptr_t ScanPattern(const std::string& moduleName, const std::string& pattern);

private:
    uintptr_t base;
    size_t size;
    std::vector<uint8_t> buffer;
};
