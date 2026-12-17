extern "C" __declspec(dllexport) void __stdcall ExportFunc() {}

static DWORD WINAPI InitThread(LPVOID) {
    Log("%s Initializing");
    int build = ((long (__thiscall*)(void*))oReadBuildFn)(nullptr);
    bool found = FindOffsets();
    bool ok = found;
    if (build < 1667) ok = false;
    LoadConfig();
    Log("%s Hooking");

    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach((PVOID*)&oIsByondMemberCmd, (PVOID)hkIsByondMember);
    DetourAttach((PVOID*)&oGetIdStringCmd, (PVOID)hk_getIdString);
    if (ok) {
        DetourAttach((PVOID*)&g_stubTargetFunc, (PVOID)hk_stub);
        if (g_cheatEnabled) {
            DetourAttach((PVOID*)&origMouseMoveCmd, (PVOID)hkGenMouseMove);
            DetourAttach((PVOID*)&oEnterTileTarget, (PVOID)hkGenMouseOver);
            DetourAttach((PVOID*)&oGenMouseDownFn, (PVOID)hkGenMouseDown);
            DetourAttach((PVOID*)&oGenMouseUp, (PVOID)hkGenMouseUp);
            DetourAttach((PVOID*)&oMouseClick, (PVOID)hkGenClick);
            DetourAttach((PVOID*)&orig_loadMapHook, (PVOID)hk_loadMap);
            DetourAttach((PVOID*)&orig_wndMsg, (PVOID)hk_wndMsg);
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

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH: CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr); break;
    }
    return TRUE;
}
