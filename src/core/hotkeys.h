// Hotkey record type used by Config.
#pragma once
#include <windows.h>
#include <string>
#include <unordered_map>
#include <vector>

// Hotkey binding record, stored in the config INI.
struct Hotkey {
    virtual ~Hotkey() = default;
    std::string section;      // hotkey name (e.g. "aimbot")
    std::string key;          // to_string(vk)+to_string(shift)+to_string(ctrl)+to_string(alt)
    int         vk_code;
    bool        block_input;
    bool        shift;
    bool        ctrl;
    bool        alt;
    Hotkey() : vk_code(0), block_input(false), shift(false), ctrl(false), alt(false) {}
    Hotkey(const std::string& name, int vk, bool block, bool sh)
        : section(name), key(""), vk_code(vk), block_input(block), shift(sh), ctrl(false), alt(false) {}
    void Save(const char* iniPath) const {
        WritePrivateProfileStringA(section.c_str(), "vk_code", std::to_string(vk_code).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "block_input", std::to_string(block_input).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "shift", std::to_string(shift).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "ctrl", std::to_string(ctrl).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "alt", std::to_string(alt).c_str(), iniPath);
    }
    void Load(const char* iniPath);
    void DrawEditor(const char* iniPath);
};

extern bool                                     g_recordingKey;
extern std::string                              g_captureKeyName;
extern std::unordered_map<std::string, Hotkey*> g_hotkeyLookup;
extern std::vector<Hotkey*>                     g_allHotkeys;

const char* __fastcall KeyName(UINT vk);
void CreateDefaultHotkeys(const char* iniPath);
bool __fastcall RunHotkey(const Hotkey& h);
