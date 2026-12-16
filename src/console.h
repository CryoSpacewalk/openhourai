// Author console: a trimmed copy of Dear ImGui's demo "ExampleAppConsole" (Items / Filter / AutoScroll /
// ScrollToBottom, no command line). Console object at 0x1005bf80.
#pragma once
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "imgui/imgui.h"

// ImGui demo console helper (imgui_demo.cpp ExampleAppConsole::Strdup).
static char* Strdup(const char* s) { size_t len = strlen(s) + 1; void* buf = malloc(len); return (char*)memcpy(buf, (const void*)s, len); }

struct AppConsole {
    char                 InputBuf[256];       // +0x00..0xff  (unused by the author's build as far as read)
    ImVector<char*>      Items;               // +0x100 Size, +0x104 Capacity, +0x108 Data
    ImGuiTextFilter      Filter;              // +0x10c (0x1005c08c)
    bool                 AutoScroll;          // +0x21c (0x1005c19c), default true
    bool                 ScrollToBottom;      // +0x21d (0x1005c19d)

    // FUN_100010d0 (dynamic initializer of g_console, atexit dtor FUN_10049650): ImGuiTextFilter("-[info]")
    // (strncpy 0xff + Build), ClearLog (inlined, incl. ImVector free), memset(InputBuf), AutoScroll/ScrollToBottom.
    // Round 86: defined out of class in console.cpp, right before g_console (the original's literal pool has "-[info]"
    // after Timestamp's literals, not ahead of the TU's STL literals).
    AppConsole();
    ~AppConsole() { ClearLog(); }

    // Round 68: ClearLog / AddLog are declared here and defined in console.cpp (after RollingAvg::Add, like the
    // original's 10002cc0 / 10002d30); the in-class ctor/dtor above define ~ImGuiTextFilter / ~ImVector<char*> where
    // this header is included (the original emits them right after the stdio helpers, 0x10001e30 / 0x10001e80).
    void ClearLog();                           // FUN_10002cc0
    void AddLog(const char* fmt, ...);         // FUN_10002d30
    void Draw(const char* title, bool* p_open);    // round 111: the demo signature; LTCG folds both constants but keeps the slots (caller `sub esp,8`, `ret 8`)
};

extern AppConsole g_console;

// FUN_100028a0. Returns oss.str().c_str() of a temporary: dangling in the original too (the 14-char stamp
// lives in the SSO buffer of a dead stack temporary). Kept as-is for code-shape fidelity.
const char* Timestamp();

// Every log line in the original is `g_console.AddLog("<fmt starting with %s>", Timestamp(), ...)`.
#define Log(fmt, ...) g_console.AddLog(fmt, Timestamp(), __VA_ARGS__)
