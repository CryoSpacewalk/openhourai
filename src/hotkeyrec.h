// Hotkey (moved out of config.h in round 58). Included by tu_a.cpp right after Config::MigrateOldSpoofSection.
#pragma once
#include <windows.h>
#include <string>

// Hotkey record (FUN_10006520 writes it; FUN_10006850 reads it). Section name at +4.
struct Hotkey {
    // vtable at +0 (original: vtable 0x10056548 holds only the scalar-deleting destructor 0x10006720; dtor 0x10006750)
    virtual ~Hotkey() = default;
    std::string section;      // +0x04  (hotkey name, e.g. "aimbot")
    std::string key;          // +0x1c  lookup key = to_string(vk)+to_string(shift)+to_string(ctrl)+to_string(alt)
    int         vk_code;      // +0x34
    bool        block_input;  // +0x38
    bool        shift;        // +0x39
    bool        ctrl;         // +0x3a
    bool        alt;          // +0x3b
    Hotkey() : vk_code(0), block_input(false), shift(false), ctrl(false), alt(false) {}
    // Default-table ctor (FUN_1000b9e0): name copied from a std::string, key empty, ctrl/alt clear.
    // Round 111: key("") (a possibly-throwing construction) gives section its own EH state: three states per record in
    // FUN_1000b9e0 (0, 3, 6, 9, 0xc), as the original's unwind map; key() made two per record (.rdata -426 B).
    Hotkey(const std::string& name, int vk, bool block, bool sh)
        : section(name), key(""), vk_code(vk), block_input(block), shift(sh), ctrl(false), alt(false) {}
    // FUN_10006520, defined in the class (round 58): the original emits the implicit ??_G (10006720) and ~Hotkey
    // (10006750) right after Save, i.e. at the end of this class definition.
    void Save(const char* iniPath) const {
        // FUN_10006520
        // Five straight-line writes (no helper): to_string(int) 10002820 temp, section.c_str(), temp freed after each call.
        WritePrivateProfileStringA(section.c_str(), "vk_code", std::to_string(vk_code).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "block_input", std::to_string(block_input).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "shift", std::to_string(shift).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "ctrl", std::to_string(ctrl).c_str(), iniPath);
        WritePrivateProfileStringA(section.c_str(), "alt", std::to_string(alt).c_str(), iniPath);
    }
    void Load(const char* iniPath);         // FUN_10006850 (thiscall member, hotkey_editor.cpp)
    void DrawEditor(const char* iniPath);   // FUN_100074e0 (thiscall member, hotkey_editor.cpp)
};
