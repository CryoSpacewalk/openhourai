// FUN_10003250: directory of the host exe (GetModuleFileNameA + find_last_of("\\/") + substr; npos -> whole path).
static std::string ExeDir() {
    char p[MAX_PATH];
    memset(p, 0, MAX_PATH);
    GetModuleFileNameA(nullptr, p, MAX_PATH);
    std::string::size_type pos = std::string(p).find_last_of("\\/");
    return std::string(p).substr(0, pos);
}

// Console and BYOND runtime global definitions (placed right after ExeDir to match literal pool order).

// Early module-base globals: the original's first .CRT$XCU entries (0x10001000..0x100010d0), before g_console's
// initializer. Two GetModuleHandle results, then pointers into byondcore.dll's fixed data image.
HMODULE g_dreamseekerModuleVar = GetModuleHandleA("dreamseeker.exe");  // 0x1005befc
HMODULE g_byondcoreModule = GetModuleHandleA("byondcore.dll");     // 0x1005bf70
static HMODULE g_byondwinModule = (GetModuleHandleA("byondwin.dll"), nullptr); // side-effect at 0x10001040
// Round 66: these five were also defined a second time (zero, never set) in TU B as g_curWorld / g_objTableA / g_objTableB /
// g_typeTable / g_theTypeCount; the original has one variable each (tools/global_map.py: same original address).
unsigned char* g_curWorld = reinterpret_cast<unsigned char*>(g_byondcoreModule) + 0x413d60;           // 0x1005bf1c
int** g_objTableA = reinterpret_cast<int**>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414140); // 0x1005bf5c
int** g_objTableB = reinterpret_cast<int**>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414144); // 0x1005bf58
int** g_typeTable = reinterpret_cast<int**>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414190); // 0x1005bf7c
int*  g_theTypeCount = reinterpret_cast<int*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414194);  // 0x1005bf10
short* g_theP24 = reinterpret_cast<short*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x412b40); // 0x1005bf24 player x (round 58: = the former g_curX)
short* g_p049 = reinterpret_cast<short*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x412b44); // 0x1005bf04 player y (round 58: = the former g_curY)
unsigned char** g_gameObjOn = reinterpret_cast<unsigned char**>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414524); // 0x1005bf74

AppConsole g_console;                          // 0x1005bf80

// The original registers these exports immediately after g_console's initializer and before g_bCfg.
void* g_getByondVersion = (FindByondExport("?GetByondVersion@ByondLib@@QAEJXZ"), nullptr); // call-only initializer
static int (*orig_getBuild7)() = reinterpret_cast<int (*)()>(FindByondExport("?GetByondBuild@ByondLib@@QAEJXZ")); // 0x1005bf00
void* g_myIsByondMember = FindByondExport("?IsByondMember@DungClient@@QAE_NPAJ@Z"); // 0x1005bf54
void (*g_getPlayerXY1)() = reinterpret_cast<void (*)()>(FindByondExport("?GetDefaultStatCid@DSStat@@QAE?AUCid@@XZ")); // 0x1005bf18
static NameFn g_nameOfState = reinterpret_cast<NameFn>(FindByondExport("?GetCidName@DungClient@@QAEPBDUCid@@@Z")); // 0x1005bf28
static char* (*gOrig_getIdString)(void*) = reinterpret_cast<char* (*)(void*)>(FindByondExport("?md5@@YAPBDPBD@Z")); // 0x1005bef8
static InitClickFn mOrig_c1c4 = reinterpret_cast<InitClickFn>(FindByondExport("?GenMouseMoveCommand@DungClient@@QAEHABUMouseParams@@@Z")); // 0x1005c1c4
static InitClickFn orig_bf78_7 = reinterpret_cast<InitClickFn>(FindByondExport("?GenMouseOverCommand@DungClient@@QAEHABUMouseParams@@@Z")); // 0x1005bf78
static InitClickFn sOrig_bf64 = reinterpret_cast<InitClickFn>(FindByondExport("?GenClickCommand@DungClient@@QAEHABUMouseParams@@@Z")); // 0x1005bf64
static InitClickFn curOrig_bf0c = reinterpret_cast<InitClickFn>(FindByondExport("?GenMouseDownCommand@DungClient@@QAEHABUMouseParams@@@Z")); // 0x1005bf0c
static InitClickFn g_orig_bf08 = reinterpret_cast<InitClickFn>(FindByondExport("?GenMouseUpCommand@DungClient@@QAEHABUMouseParams@@@Z")); // 0x1005bf08
void* g_lastOrigA = reinterpret_cast<char*>(g_dreamseekerModuleVar) + 0x43aa0; // 0x1005c1c0
static bool (*orig_loadMapHook)(int, int, int, int) =
    reinterpret_cast<bool (*)(int, int, int, int)>(reinterpret_cast<char*>(g_byondcoreModule) + 0x2e2b0); // 0x1005bf20
static int (__thiscall* orig_wndMsg)(void*, int, int, int) = reinterpret_cast<int (__thiscall*)(void*, int, int, int)>(reinterpret_cast<char*>(g_dreamseekerModuleVar) + 0xeba0); // 0x1005bf2c


// FUN_10003460: type record by index, validated (record[0] must equal the index)
int* TypeRecord(int idx) {   // out of line in the original (40 B)
    // round 125: early returns and a record local (`rec[0] != idx` -> cmovne on the record register): byte-identical
    if (idx > *g_theTypeCount) return nullptr;
    int** slot = (int**)((char*)*g_typeTable + idx * 4);
    if (!slot) return nullptr;
    int* rec = *slot;
    if (!rec) return nullptr;
    if (rec[0] != idx) return nullptr;
    return rec;
}

// FUN_10003490: out of line at every call site except FramePass, which inlines this same function (round 181).
// EMULATION (inline decision file): the 12 other callers' '-' subtrees and FramePass's '+' site are pinned in
// inline_decisions.txt; without noinline the heuristics would inline it elsewhere too.
int* LookupObject(ObjRef r) {           // by-value 8-byte reference: cdecl, as in the original
    // Round 116: the entry pointer stepped in place (`entry += 1`): the original keeps the table entry in ecx and does
    // `add ecx,4` (a separate `idx = &entry[1]` gave `lea ecx,[eax+4]`).
    // Round 181: ObjEntry's checks written out and every failure assigns its own `res = nullptr`: the original has one
    // `xor eax,eax; jmp` per failure (an inlined ObjEntry's `return nullptr`s are threaded into one shared block).
    // Out of line byte-identical (judge 0.853 -> exact); FramePass's inlined copy is the original's up to PRE.
    // Round 197: r.id read once into a local. Inlined in FramePass, each forwarded r.id read otherwise made early CSE
    // copy the 8-byte e->ref load into a dead 8-byte temp with its own stack slot (FramePass sub esp,24h vs 1Ch);
    // out of line the code is unchanged.
    int id = r.id;
    switch (r.kind) {
        case 1: { int* res;
                  if (r.kind != 1) res = nullptr;
                  else if (!id) res = nullptr;
                  else { int* entry = (int*)(*(int**)g_objTableA)[id];
                         if (!entry) res = nullptr; else { entry += 1; if (!entry) res = nullptr; else res = TypeRecord(*entry); } }
                  return res; }
        case 2: { int* res;
                  if (r.kind != 2) res = nullptr;
                  else if (!id) res = nullptr;
                  else { int* entry = (int*)(*(int**)g_objTableB)[id];
                         if (!entry) res = nullptr; else { entry += 1; if (!entry) res = nullptr; else res = TypeRecord(*entry); } }
                  return res; }
        default: return nullptr;
    }
}

// FUN_100034f0 (31 B): name record if present, else the game callback. Round 226 (M3 Phase 1): __declspec(noinline)
// retired — lighting.cpp's NameOf delegates to this single function, so LTCG naturally inlines the first 7 sites in
// FramePass and keeps the 8th ("Lighting") out of line.
const char* NameOfOut(Wrapper* e) {
    // callback path first: the original falls through into it (jne to the name-record return at the end)
    return !e->typeRec ? g_nameOfState(g_gameObjOn, g_gameObjOn, e->kind, e->id) : AsTypeRec(e->typeRec)->name;
}

// Inlined lighting-plane name helpers (placed after NameOfOut so the 5 plane-name literals precede FindOffsets).
static const char* NameOf(Wrapper* e) { return NameOfOut(e); }

// Every name test in the original does its own lookup (7 callback call sites in FramePass), as these inlined helpers do.
static bool NameHas(Wrapper* e, const char* s) { const char* n = NameOf(e); return n && strstr(n, s); }

static bool NameIs(Wrapper* e, const char* s) { const char* n = NameOf(e); return n && strcmp(n, s) == 0; }

// Round 87: the plane-name test of FramePass's fullbright pass. Literals are placed in lexical first-occurrence order
// MSVC places string literals in lexical first-occurrence order: the original has these five right after NameOfOut's position, while FramePass's own
// "Light Mask" / "LIGHTING" come much later, so the names live in a helper defined here (inlined into FramePass).
// The exact "Lighting" compare goes through the out-of-line NameOfOut (FUN_100034f0, 31 B, objects.cpp in TU A).
static bool IsLightingPlaneName(Wrapper* e) {
    // Round 193: each strstr test as `?:` with nullptr on the null-name side (not `n && strstr(...)`): the merge after
    // every strstr gives its block one successor at c2's first SSA CSE, so the e->typeRec load-PRE inserts its reloads
    // (after each callback and each strstr, as the original) without a critical-edge split; a split sets c2's
    // dominance-dirty byte and every later reload of the pass fails (round 192). FramePass 1,279 -> 1,309 B.
    const char* n;
    return ((n = NameOf(e)) ? strstr(n, "lighting_plane") : nullptr) ||
           ((n = NameOf(e)) ? strstr(n, "lighting plane master") : nullptr) ||
           ((n = NameOf(e)) ? strstr(n, "Lighting plate") : nullptr) ||
           ((n = NameOf(e)) ? strstr(n, "Turf Lighting") : nullptr) ||
           ((n = NameOfOut(e)) && strcmp(n, "Lighting") == 0);
}

// 10003510: 11 patterns must all hit, otherwise the build is unsupported.
static bool FindOffsets() {
    int n = 0;
    auto grab = [&](void*& dst, const char* mod, const char* pat, int off) {
        auto* p = (uintptr_t*)PatternScan(mod, pat, off);
        if (p) { dst = (void*)*p; ++n; }
    };
    grab(reinterpret_cast<void*&>(g_curWorld), "byondcore.dll", "C7 05 ?? ?? ?? ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? B9", 2);
    grab(reinterpret_cast<void*&>(g_objTableA), "byondcore.dll", "FF 35 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? FF D7 33 F6", 2);
    grab(reinterpret_cast<void*&>(g_objTableB), "byondcore.dll", "C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 85 C9 74 5C", 2);
    grab(reinterpret_cast<void*&>(g_typeTable), "byondcore.dll", "8B 3D ?? ?? ?? ?? 3B CE", 2);
    grab(reinterpret_cast<void*&>(g_theTypeCount), "byondcore.dll", "8B 35 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 3B CE", 2);
    // round 58 (read from 0x100035b7..0x1000362f): each of these two has a fallback "A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9"
    // (offset 1) when the "66 89 35" form misses; g_p049 then takes the fallback's value + 2. (The draft had no fallbacks.)
    {
        auto* p = (uintptr_t*)PatternScan("byondcore.dll", "66 89 35 ?? ?? ?? ?? 85 C9", 3);
        if (!p) p = (uintptr_t*)PatternScan("byondcore.dll", "A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9", 1);
        if (p) { g_theP24 = (short*)*p; ++n; }
    }
    if (auto* p = (uintptr_t*)PatternScan("byondcore.dll", "66 89 35 ?? ?? ?? ?? 66 89 35 ?? ?? ?? ?? 85 C9", 3)) {
        g_p049 = (short*)*p; ++n;
    } else if (auto* q = (uintptr_t*)PatternScan("byondcore.dll", "A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9", 1)) {
        ++n; g_p049 = (short*)(*q + 2);   // round 69: ++n first (the original increments before the +2)
    }
    grab((void*&)g_gameObjOn, "byondcore.dll",
         "8B 0D ?? ?? ?? ?? 85 C9 74 15 8B 09 85 C9 74 0F 8B 01 68 ?? ?? ?? ?? 6A 00 FF 90 ?? ?? ?? ?? 85 DB", 2);
    // three function entry points (prologue patterns), offset 0
    auto fn = [&](void*& dst, const char* mod, const char* pat) {
        if (uintptr_t a = PatternScan(mod, pat, 0)) { ++n; dst = (void*)a; }   // inc before the store (original)
    };
    fn(g_lastOrigA, "dreamseeker.exe", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 81 EC ?? ?? ?? ?? A1 ?? ?? ?? ?? 33 C5 89 45 F0 53 56 57 50 8D 45 F4 64 A3 00 00 00 00 33 DB");
    fn((void*&)orig_loadMapHook, "byondcore.dll", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 81 EC ?? ?? ?? ?? A1 ?? ?? ?? ?? 33 C5 89 45 F0 56 57 50 8D 45 F4 64 A3 00 00 00 00 8B 7D ?? BE");
    fn((void*&)orig_wndMsg, "dreamseeker.exe", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 51 56 57 A1 ?? ?? ?? ?? 33 C5 50 8D 45 F4 64 A3 00 00 00 00 8B F9 89 7D F0");
    return n == 11;
}

