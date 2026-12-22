// Hotkey binding record, key name formatting, editor UI, and dispatch.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct Hotkey {
    std::string section;     // hotkey name (e.g. "aimbot")
    std::string key;         // to_string(vk)+to_string(shift)+to_string(ctrl)+to_string(alt)
    int         vk_code = 0;
    bool        block_input = false;
    bool        shift = false;
    bool        ctrl = false;
    bool        alt = false;

    Hotkey() = default;
    Hotkey(const std::string& name, int vk, bool block, bool sh)
        : section(name), vk_code(vk), block_input(block), shift(sh) {}

    void Save(const char* iniPath) const;
    void Load(const char* iniPath);
    void DrawEditor(const char* iniPath);
};

extern bool                                    g_recordingKey;
extern std::string                             g_captureKeyName;
extern std::unordered_map<std::string, Hotkey*> g_hotkeyLookup;
extern std::vector<std::unique_ptr<Hotkey>>    g_allHotkeys;

const char* KeyName(UINT vk);
void        CreateDefaultHotkeys(const char* iniPath);
bool        RunHotkey(const Hotkey& h);
