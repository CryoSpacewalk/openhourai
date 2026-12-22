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

namespace {

DWORD WINAPI InitThread(LPVOID) {
    Log("%s Initializing");
    const int build = oReadBuildFn ? static_cast<int>(oReadBuildFn(nullptr)) : 0;
    const bool ok = FindOffsets() && (build >= 1667);

    LoadConfig();
    Log("%s Hooking");
    InstallByondHooks(ok);

    std::srand(static_cast<unsigned>(_time64(nullptr)));
    (void)std::rand();

    if (!ok) {
        Log("%s [error] Offsets invalid for build %d", build);
        MessageBoxA(nullptr, "Offsets invalid for your build, use 1667 or newer", "hourai.dll", 0);
    }
    if (!g_uiAutoStart) {
        if (HANDLE th = CreateThread(nullptr, 0, UiThread, nullptr, 0, nullptr))
            CloseHandle(th);
    }
    return 1;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        if (HANDLE th = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr))
            CloseHandle(th);
    }
    return TRUE;
}
