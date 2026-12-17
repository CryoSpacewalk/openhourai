// Byte-pattern signature scanner (linked in its own TU after MinHook).
#include <windows.h>
#include <psapi.h>
#include <cstdint>

static int HexVal(char c) {
    if ((c & ~0x20) >= 'A' && (c & ~0x20) <= 'F') return (c & ~0x20) - 'A' + 10;
    if (c >= '0' && c <= '9') return c - '0';
    return 0;
}

// Scans a module image for a space-separated hex/wildcard pattern ("AB ?? CD").
// Note: loop checks p[2] != 0 (preserving the original binary's trailing-token behavior).
static uintptr_t ScanImage(BYTE* start, DWORD size, const char* pattern, short offset) {
    for (DWORD i = 0; i < size; i++, start++) {
        const char* p = pattern;
        BYTE* cur = start;
        while (p[2] != 0) {
            if (*p != '?') {
                if (*cur != (HexVal(p[0]) << 4 | HexVal(p[1]))) goto next;
            }
            cur++;
            p += (p[1] != ' ') + 2;
        }
        if (p[2] == 0) return (uintptr_t)start + offset;
    next:;
    }
    return 0;
}

uintptr_t PatternScan(const char* module, const char* pattern, short offset) {
    HMODULE mod = GetModuleHandleA(module);
    if (!mod) return 0;
    MODULEINFO mi;
    GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof(mi));
    return ScanImage((BYTE*)mod, mi.SizeOfImage, pattern, offset);
}
