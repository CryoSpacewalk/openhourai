#include "core/hotkeys.h"

#include <cstdio>
#include <cstring>

#include "byond/offsets.h"
#include "core/console.h"
#include "features/state.h"
#include "ui/overlay.h"

bool g_recordingKey;
// Name of the key being captured by the hotkey editor.
std::string g_captureKeyName = "";

// Hotkey registry.
std::unordered_map<std::string, Hotkey*> g_hotkeyLookup;
std::vector<Hotkey*> g_allHotkeys;

// Loads one hotkey from the INI, saving defaults if missing.
void Hotkey::Load(const char* ini) {
    FILE* f = fopen(ini, "r");
    if (!f) Save(ini);
    char buf[12];
    GetPrivateProfileStringA(section.c_str(), "vk_code", "-1", buf, sizeof buf, ini);
    if (strcmp(buf, "-1") == 0) Save(ini);              // section missing: write defaults, then read normally
    sprintf(buf, "");
    GetPrivateProfileStringA(section.c_str(), "vk_code", "0", buf, sizeof buf, ini);
    vk_code = std::stoi(buf);
    GetPrivateProfileStringA(section.c_str(), "block_input", "0", buf, sizeof buf, ini);
    block_input = std::stoi(buf);
    GetPrivateProfileStringA(section.c_str(), "shift", "0", buf, sizeof buf, ini);
    shift = std::stoi(buf);
    GetPrivateProfileStringA(section.c_str(), "ctrl", "0", buf, sizeof buf, ini);
    ctrl = std::stoi(buf);
    GetPrivateProfileStringA(section.c_str(), "alt", "0", buf, sizeof buf, ini);
    alt = std::stoi(buf);
    key = std::to_string(vk_code) + std::to_string(shift) + std::to_string(ctrl) + std::to_string(alt);
    g_hotkeyLookup[key] = this;
    g_allHotkeys.push_back(this);
}

const char* __fastcall KeyName(UINT vk) {
    switch (vk) {
    case VK_LBUTTON:  return "Mouse 1"; case VK_RBUTTON:  return "Mouse 2"; case VK_MBUTTON:  return "Mouse 3";
    case VK_XBUTTON1: return "Mouse 4"; case VK_XBUTTON2: return "Mouse 5";
    case VK_BACK: case VK_TAB: return "Tab";  case VK_RETURN:  return "Enter";   case VK_PAUSE:  return "Pause";
    case VK_CAPITAL: return "Caps Lock";      case VK_ESCAPE:  return "Escape";  case VK_SPACE:  return "Space";
    case VK_PRIOR:   return "Page Up";        case VK_NEXT:    return "Page Down";
    case VK_END:     return "End";            case VK_HOME:    return "Home";
    case VK_LEFT: return "Left"; case VK_UP: return "Up"; case VK_RIGHT: return "Right"; case VK_DOWN: return "Down";
    case VK_SNAPSHOT: return "Print Screen";  case VK_INSERT:  return "Insert";  case VK_DELETE: return "Delete";
    case VK_LWIN: case VK_RWIN: return "Right Win"; case VK_APPS: return "Menu";
    case VK_NUMPAD0: return "Num 0"; case VK_NUMPAD1: return "Num 1"; case VK_NUMPAD2: return "Num 2"; case VK_NUMPAD3: return "Num 3";
    case VK_NUMPAD4: return "Num 4"; case VK_NUMPAD5: return "Num 5"; case VK_NUMPAD6: return "Num 6"; case VK_NUMPAD7: return "Num 7";
    case VK_NUMPAD8: return "Num 8"; case VK_NUMPAD9: return "Num 9";
    case VK_MULTIPLY: return "Num *"; case VK_ADD: return "Num +"; case VK_SEPARATOR: return "Separator";
    case VK_SUBTRACT: return "Num -"; case VK_DECIMAL: return "Num ."; case VK_DIVIDE: return "Num /";
    case VK_NUMLOCK: return "Num Lock";
    case VK_F1: return "F1"; case VK_F2: return "F2"; case VK_F3: return "F3"; case VK_F4: return "F4";
    case VK_F5: return "F5"; case VK_F6: return "F6"; case VK_F7: return "F7"; case VK_F8: return "F8";
    case VK_F9: return "F9"; case VK_F10: return "F10"; case VK_F11: return "F11"; case VK_F12: return "F12";
    case VK_LSHIFT:   return "Left Shift"; case VK_RSHIFT:   return "Right Shift";
    case VK_LCONTROL: return "Left Ctrl";  case VK_RCONTROL: return "Right Ctrl";
    case VK_LMENU:    return "Left Alt";   case VK_RMENU:    return "Right Alt";
    case VK_VOLUME_MUTE: return "Vol Mute"; case VK_VOLUME_DOWN: return "Vol Down"; case VK_VOLUME_UP: return "Vol Up";
    case VK_MEDIA_NEXT_TRACK: return "Next Track"; case VK_MEDIA_PREV_TRACK: return "Prev Track";
    case VK_MEDIA_STOP: return "Media Stop"; case VK_MEDIA_PLAY_PAUSE: return "Play/Pause";
    default: break;
    }
    static char buf[256];
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    if (!GetKeyNameTextA(sc << 16, buf, sizeof buf))
        _snprintf(buf, sizeof buf, "Key 0x%X", vk);
    return buf;
}

void Hotkey::DrawEditor(const char* ini) {
    if (ImGui::TreeNode(section.c_str())) {
        if (ImGui::Button(g_recordingKey && g_captureKeyName == key
                              ? "Press a key..."
                              : (std::string(KeyName(vk_code)) + "##" + key).c_str())) {
            g_recordingKey = true;
            g_captureKeyName = key;
        }
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Shift") + "##" + key).c_str(), &shift);
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Ctrl") + "##" + key).c_str(), &ctrl);
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Alt") + "##" + key).c_str(), &alt);
        ImGui::TreePop();
    }
    std::string nk = std::to_string(vk_code) + std::to_string(shift) + std::to_string(ctrl) + std::to_string(alt);
    if (!g_recordingKey) {
        if (nk != key) {
            g_hotkeyLookup.erase(key);
            g_hotkeyLookup[nk] = this;
            key = nk;
            Save(ini);
        }
    }
}

void CreateDefaultHotkeys(const char* iniPath) {
    std::vector<Hotkey> recs = {
        Hotkey(std::string("fullbright"),  VK_INSERT, true, false),
        Hotkey(std::string("sight"),       VK_PAUSE,  true, false),
        Hotkey(std::string("autoclicker"), VK_SCROLL, true, false),
        Hotkey(std::string("showui"),      VK_HOME,   true, true),
        Hotkey(std::string("aimbot"),      VK_HOME,   true, false),
    };
    for (Hotkey h : recs) {
        Hotkey* p = new Hotkey(h);
        p->Load(iniPath);
    }
}

static inline bool IsName(const char* s, const char* lit) { if (s) return strcmp(s, lit) == 0; return false; }

bool __fastcall RunHotkey(const Hotkey& h) {
    Log("%s [info] Parsing key %s, hotkey: %s", KeyName(h.vk_code), h.section.c_str());
    if (IsName(h.section.c_str(), "fullbright")) {
        ByondGameObj* o = *g_gameObjectRef;
        if (!g_fullBright) { g_storedLightByte = o->GetLight(); o->SetLight(100); }
        else if (o->GetLight() == 'd') o->SetLight(g_storedLightByte);
        g_fullBright = !g_fullBright;
        Log("%s [info] HK Fullbright toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "aimbot")) {
        g_autoAim = !g_autoAim;                Log("%s [info] HK Aimbot toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "autoclicker")) {
        g_autoClickMode = !g_autoClickMode;          Log("%s [info] HK Autoclicker toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "showui")) {
        g_uiVisible = !g_uiVisible;          Log("%s [info] HK UI toggled");
        return h.block_input;
    }
    if (IsName(h.section.c_str(), "sight")) {
        SightToggle();                       Log("%s [info] HK sight toggled");
        return h.block_input;
    }
    return false;
}
