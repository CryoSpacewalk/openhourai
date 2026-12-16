// Signature scanner (FUN_100440b0). Its own translation unit: in the original it is laid out after MinHook and just
// before the Detours library (0x100440b0..0x100441c3), i.e. it was linked after kiero/ + MinHook, unlike the other
// author TUs which precede ImGui. Generic utility; used by init.cpp to find per-build offsets.
#include <windows.h>
#include <psapi.h>
#include <cstdint>

// ---- 100440b0 --------------------------------------------------------------------------------------
// Pattern is text: two hex digits per byte, '?' = wildcard byte, separated by single spaces ("8B 3D ?? ?? 3B CE").
// Scans the whole image of `module` (GetModuleInformation SizeOfImage) and returns match address + offset, or 0.
// (The original inlines a hand-written hex parser; non-hex characters count as 0.)
// Hex digit as the original computes it: on a signed char ((int)(char)c & ~0x20) - 0x37 for A-F/a-f.
static int HexVal(char c) {
    if ((c & ~0x20) >= 'A' && (c & ~0x20) <= 'F') return (c & ~0x20) - 'A' + 10;
    if (c >= '0' && c <= '9') return c - '0';
    return 0;
}

// Shape from the decompile: offset is a short; MODULEINFO is not zero-initialised; the inner loop runs while p[2] != 0
// (so the final token is never compared - kept as in the original); "AB " steps 3, "? " steps 2.
// Round 150 (PatternScan byte-exact): the scan loop is its own helper, inlined into PatternScan. With the loop written
// inline, MSVC pushed esi at entry and shared one epilogue; as a helper it pushes esi after the null-module test and the
// early return gets its own epilogue, as in the original. `p` is declared before `cur` (the original's mov order).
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
    GetModuleInformation(GetCurrentProcess(), mod, &mi, sizeof(mi));    // K32GetModuleInformation
    return ScanImage((BYTE*)mod, mi.SizeOfImage, pattern, offset);
}
