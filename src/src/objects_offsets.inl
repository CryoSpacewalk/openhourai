static void* FindByondExport(const char* name) { return reinterpret_cast<void*>(GetProcAddress(g_byondcoreModule, name)); }

static std::string ExeDir() {
    char p[MAX_PATH];
    memset(p, 0, MAX_PATH);
    GetModuleFileNameA(nullptr, p, MAX_PATH);
    std::string::size_type pos = std::string(p).find_last_of("\\/");
    return std::string(p).substr(0, pos);
}

// Console and BYOND runtime globals.
HMODULE g_hostModulePtr = GetModuleHandleA("dreamseeker.exe");
HMODULE g_byondcoreModule = GetModuleHandleA("byondcore.dll");
static HMODULE g_byondwinModule = GetModuleHandleA("byondwin.dll");
ByondWorld* g_mapWorld = reinterpret_cast<ByondWorld*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x413d60);
ByondObjRec*** g_objTableA = reinterpret_cast<ByondObjRec***>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414140);
ByondObjRec*** g_objTableB = reinterpret_cast<ByondObjRec***>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414144);
ByondTypeRec*** g_typeTable = reinterpret_cast<ByondTypeRec***>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414190);
int*  g_typeEntryCount = reinterpret_cast<int*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414194);
short* g_selfX = reinterpret_cast<short*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x412b40);
short* g_playerTileY = reinterpret_cast<short*>(reinterpret_cast<char*>(g_byondcoreModule) + 0x412b44);
ByondGameObj** g_gameObjectRef = reinterpret_cast<ByondGameObj**>(reinterpret_cast<char*>(g_byondcoreModule) + 0x414524);

AppConsole g_console;

// BYOND exports and default function pointers (resolved before g_config).
long (__thiscall* g_getByondVersion)(void*) = reinterpret_cast<long (__thiscall*)(void*)>(FindByondExport("?GetByondVersion@ByondLib@@QAEJXZ"));
static long (__thiscall* oReadBuildFn)(void*) = reinterpret_cast<long (__thiscall*)(void*)>(FindByondExport("?GetByondBuild@ByondLib@@QAEJXZ"));
int (__stdcall* oIsByondMemberCmd)(int) = reinterpret_cast<int (__stdcall*)(int)>(FindByondExport("?IsByondMember@DungClient@@QAE_NPAJ@Z"));
void (__stdcall* g_pGetDefaultStatCid)(long long*) = reinterpret_cast<void (__stdcall*)(long long*)>(FindByondExport("?GetDefaultStatCid@DSStat@@QAE?AUCid@@XZ"));
static NameFn g_cidToName = reinterpret_cast<NameFn>(FindByondExport("?GetCidName@DungClient@@QAEPBDUCid@@@Z"));
static char* (*oMd5HexFunc)(const char*) = reinterpret_cast<char* (*)(const char*)>(FindByondExport("?md5@@YAPBDPBD@Z"));
static ClickFn oMouseMovedCommand = reinterpret_cast<ClickFn>(FindByondExport("?GenMouseMoveCommand@DungClient@@QAEHABUMouseParams@@@Z"));
static ClickFn oOnHoverFunc = reinterpret_cast<ClickFn>(FindByondExport("?GenMouseOverCommand@DungClient@@QAEHABUMouseParams@@@Z"));
static ClickFn oGenClickCommand = reinterpret_cast<ClickFn>(FindByondExport("?GenClickCommand@DungClient@@QAEHABUMouseParams@@@Z"));
static ClickFn oGenMouseDownCommand = reinterpret_cast<ClickFn>(FindByondExport("?GenMouseDownCommand@DungClient@@QAEHABUMouseParams@@@Z"));
static ClickFn oGenMouseUp = reinterpret_cast<ClickFn>(FindByondExport("?GenMouseUpCommand@DungClient@@QAEHABUMouseParams@@@Z"));
void* oBlocked = reinterpret_cast<char*>(g_hostModulePtr) + 0x43aa0;
static bool (*oLoadMap)(int, int, int, int) =
    reinterpret_cast<bool (*)(int, int, int, int)>(reinterpret_cast<char*>(g_byondcoreModule) + 0x2e2b0);
static int (__thiscall* oClientWndMsg)(void*, int, int, int) = reinterpret_cast<int (__thiscall*)(void*, int, int, int)>(reinterpret_cast<char*>(g_hostModulePtr) + 0xeba0);

// Type record by index, validated against its own index field.
ByondTypeRec* TypeRecord(int idx) {
    if (idx > *g_typeEntryCount) return nullptr;
    ByondTypeRec** slot = &(*g_typeTable)[idx];
    if (!slot) return nullptr;
    ByondTypeRec* rec = *slot;
    if (!rec) return nullptr;
    if (rec->index != idx) return nullptr;
    return rec;
}

ByondTypeRec* LookupObject(Cid r) {
    int id = r.id;
    switch (r.kind) {
        case 1: { ByondTypeRec* res;
                  if (r.kind != 1) res = nullptr;
                  else if (!id) res = nullptr;
                  else { ByondObjRec* obj = (*g_objTableA)[id];
                         if (!obj) res = nullptr; else { int* typeIdx = &obj->typeIndex; if (!typeIdx) res = nullptr; else res = TypeRecord(*typeIdx); } }
                  return res; }
        case 2: { ByondTypeRec* res;
                  if (r.kind != 2) res = nullptr;
                  else if (!id) res = nullptr;
                  else { ByondObjRec* obj = (*g_objTableB)[id];
                         if (!obj) res = nullptr; else { int* typeIdx = &obj->typeIndex; if (!typeIdx) res = nullptr; else res = TypeRecord(*typeIdx); } }
                  return res; }
        default: return nullptr;
    }
}

// Type record for a wrapper's reference; each branch writes its result through out.
ByondTypeRec* ResolveTypeRecord(Cid r) {
    int id = r.id;
    switch (r.kind) {
        case 1: { ByondTypeRec* res; ByondTypeRec** out = &res;
                  if (r.kind != 1) *out = nullptr;
                  else if (!id) *out = nullptr;
                  else { ByondObjRec* obj = (*g_objTableA)[id];
                         if (!obj) *out = nullptr; else { int* typeIdx = &obj->typeIndex; if (!typeIdx) *out = nullptr; else *out = TypeRecord(*typeIdx); } }
                  return res; }
        case 2: { ByondTypeRec* res; ByondTypeRec** out = &res;
                  if (r.kind != 2) *out = nullptr;
                  else if (!id) *out = nullptr;
                  else { ByondObjRec* obj = (*g_objTableB)[id];
                         if (!obj) *out = nullptr; else { int* typeIdx = &obj->typeIndex; if (!typeIdx) *out = nullptr; else *out = TypeRecord(*typeIdx); } }
                  return res; }
        default: return nullptr;
    }
}

// Name from type record if present, else via DungClient::GetCidName.
const char* ObjectName(Wrapper* e) {
    return !e->typeRec ? g_cidToName(g_gameObjectRef, g_gameObjectRef, e->kind, e->id) : e->typeRec->name;
}

static bool NameHas(Wrapper* e, const char* s) { const char* n = ObjectName(e); return n && strstr(n, s); }

static bool NameIs(Wrapper* e, const char* s) { const char* n = ObjectName(e); return n && strcmp(n, s) == 0; }

static const char* NameFind(Wrapper* e, const char* s) { const char* n = ObjectName(e); return n ? strstr(n, s) : nullptr; }

// Lighting-plane name predicate.
static bool IsLightingPlaneName(Wrapper* e) {
    const char* n;
    return NameFind(e, "lighting_plane") ||
           NameFind(e, "lighting plane master") ||
           NameFind(e, "Lighting plate") ||
           NameFind(e, "Turf Lighting") ||
           ((n = ObjectName(e)) && strcmp(n, "Lighting") == 0);
}

static std::vector<Wrapper*> BuildPlanes() {
    std::vector<Wrapper*> planes;
    short cnt = (short)g_mapWorld->planeCount;
    for (int i = 0; i < cnt; i++) {
        ByondDisplayRec* rec = &g_mapWorld->records[i];
        Wrapper* w = new Wrapper(rec);
        planes.push_back(w);
    }
    return planes;
}

// All 11 patterns must match for the running BYOND build to be supported.
static bool FindOffsets() {
    int n = 0;
    auto grab = [&](void*& dst, const char* mod, const char* pat, int off) {
        auto* p = (uintptr_t*)PatternScan(mod, pat, off);
        if (p) { dst = (void*)*p; ++n; }
    };
    grab(reinterpret_cast<void*&>(g_mapWorld), "byondcore.dll", "C7 05 ?? ?? ?? ?? ?? ?? ?? ?? E8 ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? B9", 2);
    grab(reinterpret_cast<void*&>(g_objTableA), "byondcore.dll", "FF 35 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? FF D7 33 F6", 2);
    grab(reinterpret_cast<void*&>(g_objTableB), "byondcore.dll", "C7 05 ?? ?? ?? ?? ?? ?? ?? ?? C7 05 ?? ?? ?? ?? ?? ?? ?? ?? 85 C9 74 5C", 2);
    grab(reinterpret_cast<void*&>(g_typeTable), "byondcore.dll", "8B 3D ?? ?? ?? ?? 3B CE", 2);
    grab(reinterpret_cast<void*&>(g_typeEntryCount), "byondcore.dll", "8B 35 ?? ?? ?? ?? 8B 3D ?? ?? ?? ?? 3B CE", 2);
    {
        auto* p = (uintptr_t*)PatternScan("byondcore.dll", "66 89 35 ?? ?? ?? ?? 85 C9", 3);
        if (!p) p = (uintptr_t*)PatternScan("byondcore.dll", "A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9", 1);
        if (p) { g_selfX = (short*)*p; ++n; }
    }
    if (auto* p = (uintptr_t*)PatternScan("byondcore.dll", "66 89 35 ?? ?? ?? ?? 66 89 35 ?? ?? ?? ?? 85 C9", 3)) {
        g_playerTileY = (short*)*p; ++n;
    } else if (auto* q = (uintptr_t*)PatternScan("byondcore.dll", "A3 ?? ?? ?? ?? A3 ?? ?? ?? ?? 85 C9", 1)) {
        ++n; g_playerTileY = (short*)(*q + 2);
    }
    grab(reinterpret_cast<void*&>(g_gameObjectRef), "byondcore.dll",
         "8B 0D ?? ?? ?? ?? 85 C9 74 15 8B 09 85 C9 74 0F 8B 01 68 ?? ?? ?? ?? 6A 00 FF 90 ?? ?? ?? ?? 85 DB", 2);
    auto fn = [&](void*& dst, const char* mod, const char* pat) {
        if (uintptr_t a = PatternScan(mod, pat, 0)) { ++n; dst = (void*)a; }
    };
    fn(oBlocked, "dreamseeker.exe", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 81 EC ?? ?? ?? ?? A1 ?? ?? ?? ?? 33 C5 89 45 F0 53 56 57 50 8D 45 F4 64 A3 00 00 00 00 33 DB");
    fn(reinterpret_cast<void*&>(oLoadMap), "byondcore.dll", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 81 EC ?? ?? ?? ?? A1 ?? ?? ?? ?? 33 C5 89 45 F0 56 57 50 8D 45 F4 64 A3 00 00 00 00 8B 7D ?? BE");
    fn(reinterpret_cast<void*&>(oClientWndMsg), "dreamseeker.exe", "55 8B EC 6A FF 68 ?? ?? ?? ?? 64 A1 00 00 00 00 50 51 56 57 A1 ?? ?? ?? ?? 33 C5 50 8D 45 F4 64 A3 00 00 00 00 8B F9 89 7D F0");
    return n == 11;
}

