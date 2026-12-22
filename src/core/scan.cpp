// Byte-pattern signature scanner.
#include "core/scan.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <psapi.h>

#include <cstddef>
#include <vector>

namespace {

int HexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

struct PatternByte {
    BYTE value;
    bool wildcard;
};

std::vector<PatternByte> ParsePattern(const char* pattern) {
    std::vector<PatternByte> out;
    if (!pattern) return out;
    const char* p = pattern;
    while (*p) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (*p == '?') {
            out.push_back({ 0, true });
            while (*p == '?') ++p;
        } else {
            int hi = HexVal(p[0]);
            int lo = p[1] ? HexVal(p[1]) : -1;
            if (hi < 0 || lo < 0) return {};
            out.push_back({ static_cast<BYTE>((hi << 4) | lo), false });
            p += 2;
        }
    }
    return out;
}

uintptr_t ScanImage(const BYTE* start, DWORD size, const char* pattern, short offset) {
    std::vector<PatternByte> pat = ParsePattern(pattern);
    if (pat.empty() || size < pat.size()) return 0;

    const size_t patLen = pat.size();
    const size_t limit = static_cast<size_t>(size) - patLen;
    for (size_t i = 0; i <= limit; ++i) {
        bool matched = true;
        for (size_t j = 0; j < patLen; ++j) {
            if (!pat[j].wildcard && start[i + j] != pat[j].value) {
                matched = false;
                break;
            }
        }
        if (matched)
            return reinterpret_cast<uintptr_t>(start + i) + offset;
    }
    return 0;
}

} // namespace

uintptr_t PatternScan(const char* module, const char* pattern, short offset) {
    HMODULE mod = GetModuleHandleA(module);
    if (!mod) return 0;
    MODULEINFO mi{};
    if (!GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof(mi)))
        return 0;
    return ScanImage(reinterpret_cast<const BYTE*>(mod), mi.SizeOfImage, pattern, offset);
}
