#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdlib>
#include <ctime>

#include "byond/offsets.h"
#include "core/config.h"
#include "core/console.h"
#include "features/state.h"
#include "hooks/hooks.h"
#include "ui/overlay.h"

extern "C" __declspec(dllexport) void __stdcall ExportFunc() {}

static DWORD WINAPI InitThread(LPVOID) {
    Log("%s Initializing");
    int build = oReadBuildFn(nullptr);
    bool found = FindOffsets();
    bool ok = found;
    if (build < 1667) ok = false;
    LoadConfig();
    Log("%s Hooking");

    InstallByondHooks(ok);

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
