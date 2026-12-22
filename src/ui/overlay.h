// D3D9 / Kiero overlay hook, Win32 input hooks, and ImGui lifecycle.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

extern bool g_uiVisible;
extern bool g_mouse45Held;

DWORD WINAPI UiThread(LPVOID);
