// Debug log console adapted from Dear ImGui's ExampleAppConsole.
#pragma once

#include <imgui.h>
#include <mutex>

struct AppConsole {
    ImVector<char*> Items;
    ImGuiTextFilter Filter;
    bool            AutoScroll;
    bool            ScrollToBottom;
    std::mutex      Mutex;

    AppConsole();
    ~AppConsole() { ClearLog(); }

    void ClearLog();
    void AddLog(const char* fmt, ...);
    void Draw(const char* title, bool* p_open);
};

extern AppConsole g_console;

void DrawConsole(bool* open);

// Returns the current local time as "[HH:MM:SS.mmm]" in a thread-local buffer.
const char* Timestamp();

#define Log(fmt, ...) g_console.AddLog(fmt, Timestamp(), ##__VA_ARGS__)
