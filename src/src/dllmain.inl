// ---- 1000e2c0: the DLL's only export, a stub (`ret`, 0 args) -> decorated name _ExportFunc@0 ----------------
extern "C" __declspec(dllexport) void __stdcall ExportFunc() {}

// ---- 1000e2d0: init thread ---------------------------------------------------------------------------
static DWORD WINAPI InitThread(LPVOID) {
    Log("%s Initializing");
    // Round 84 (from the bytes): thiscall with this = null and no pointer check; ok cleared afterwards (cmovge); the error log
    // passes the build; DllMain switches on the reason.
    int build = ((long (__thiscall*)(void*))orig_getBuild7)(nullptr);   // ByondLib::GetByondBuild, this = null
    bool found = FindOffsets();
    bool ok = found;
    if (build < 0x683) ok = false;
    LoadConfig();
    Log("%s Hooking");

    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    extern void* g_myIsByondMember /* DAT_1005bf54, IsByondMember export (console.cpp) */;
    extern int __stdcall hk_small(int) /* LAB_1000b370: returns 1 */;
    DetourAttach((PVOID*)&g_myIsByondMember, (PVOID)hk_small);
    DetourAttach((PVOID*)&gOrig_getIdString, (PVOID)hk_getIdString);
    if (ok) {
        DetourAttach((PVOID*)&g_lastOrigA, (PVOID)hk_stub);                   // 1005c1c0
        if (g_cheatEnabled) {
            DetourAttach((PVOID*)&mOrig_c1c4, (PVOID)hk_c1c4);             // c1c4 -> 1000b380
            DetourAttach((PVOID*)&orig_bf78_7, (PVOID)hk_bf78);             // bf78 -> 1000b410
            DetourAttach((PVOID*)&curOrig_bf0c, (PVOID)hk_bf0c);             // bf0c -> 1000b4a0
            DetourAttach((PVOID*)&g_orig_bf08, (PVOID)hk_bf08);             // bf08 -> 1000b620
            DetourAttach((PVOID*)&sOrig_bf64, (PVOID)hk_bf64);             // bf64 -> 1000b6c0
            DetourAttach((PVOID*)&orig_loadMapHook, (PVOID)hk_loadMap);   // bf20 -> 1000b750
            DetourAttach((PVOID*)&orig_wndMsg, (PVOID)hk_wndMsg);         // bf2c -> 1000b7e0
        }
    }
    DetourTransactionCommit();

    srand((unsigned)_time64(nullptr)); rand();
    if (!ok) {
        Log("%s [error] Offsets invalid for build %d", build);
        MessageBoxA(nullptr, "Offsets invalid for your build, use 1667 or newer", "hourai.dll", 0);
    }
    if (!g_uiAutoStart) CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)UiThread, nullptr, 0, nullptr);
    return 1;
}

// ---- 1000e490: DllMain ---------------------------------------------------------------------------------
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH: CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr); break;
    }
    return TRUE;
}
