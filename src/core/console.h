// Debug log console adapted from Dear ImGui's ExampleAppConsole.
#pragma once
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "imgui/imgui.h"

// ImGui demo console helper (imgui_demo.cpp ExampleAppConsole::Strdup).
static char* Strdup(const char* s) { size_t len = strlen(s) + 1; void* buf = malloc(len); return (char*)memcpy(buf, (const void*)s, len); }

struct AppConsole {
    char                 InputBuf[256];
    ImVector<char*>      Items;
    ImGuiTextFilter      Filter;
    bool                 AutoScroll;
    bool                 ScrollToBottom;

    // Defined in console.cpp.
    AppConsole();
    ~AppConsole() { ClearLog(); }

    void ClearLog();
    void AddLog(const char* fmt, ...);
    void Draw(const char* title, bool* p_open);
};

extern AppConsole g_console;

void DrawConsole(bool* open);

// Returns the current local time as "[HH:MM:SS.mmm]".
const char* Timestamp();

#define Log(fmt, ...) g_console.AddLog(fmt, Timestamp(), __VA_ARGS__)
