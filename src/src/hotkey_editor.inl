// FUN_10006850: load one record; write its defaults if the file or the section is missing. A Hotkey member
// (thiscall). Shape read from the decompile/disassembly: the FILE* from the existence probe is never closed; the
// section test is an inlined strcmp against "-1"; buf is then cleared with sprintf(buf, "") (FUN_10001db0, literal
// 0x1004a6e6); every field is stoi(std::string(buf)) inline; the key is built in place (no helper) and move-assigned.
void Hotkey::Load(const char* ini) {
    FILE* f = fopen(ini, "r");
    if (!f) Save(ini);                                   // no INI at all: write this record's defaults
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
    gHotkeyMap[key] = this;                             // FUN_1000e850 operator[]
    g_bHotkeyList.push_back(this);                        // FUN_100126b0
}

// ---- 100070f0: virtual-key code -> display name -----------------------------------------------
const char* __fastcall KeyName(UINT vk) {
    switch (vk) {
    case 1: return "Mouse 1";  case 2: return "Mouse 2";  case 4: return "Mouse 3";
    case 5: return "Mouse 4";  case 6: return "Mouse 5";
    case 8: case 9: return "Tab";           case 0x0d: return "Enter";   case 0x13: return "Pause";
    case 0x14: return "Caps Lock";          case 0x1b: return "Escape";  case 0x20: return "Space";
    case 0x21: return "Page Up";            case 0x22: return "Page Down";
    case 0x23: return "End";                case 0x24: return "Home";
    case 0x25: return "Left"; case 0x26: return "Up"; case 0x27: return "Right"; case 0x28: return "Down";
    case 0x2c: return "Print Screen";       case 0x2d: return "Insert";  case 0x2e: return "Delete";
    case 0x5b: case 0x5c: return "Right Win"; case 0x5d: return "Menu";
    case 0x60: return "Num 0"; case 0x61: return "Num 1"; case 0x62: return "Num 2"; case 0x63: return "Num 3";
    case 0x64: return "Num 4"; case 0x65: return "Num 5"; case 0x66: return "Num 6"; case 0x67: return "Num 7";
    case 0x68: return "Num 8"; case 0x69: return "Num 9";
    case 0x6a: return "Num *"; case 0x6b: return "Num +"; case 0x6c: return "Separator";
    case 0x6d: return "Num -"; case 0x6e: return "Num ."; case 0x6f: return "Num /";
    case 0x90: return "Num Lock";            // before F1 in the original's case-block order (byte_score.py, round 43)
    case 0x70: return "F1"; case 0x71: return "F2"; case 0x72: return "F3"; case 0x73: return "F4";
    case 0x74: return "F5"; case 0x75: return "F6"; case 0x76: return "F7"; case 0x77: return "F8";
    case 0x78: return "F9"; case 0x79: return "F10"; case 0x7a: return "F11"; case 0x7b: return "F12";
    case 0xa0: return "Left Shift"; case 0xa1: return "Right Shift";
    case 0xa2: return "Left Ctrl";  case 0xa3: return "Right Ctrl";
    case 0xa4: return "Left Alt";   case 0xa5: return "Right Alt";
    case 0xad: return "Vol Mute"; case 0xae: return "Vol Down"; case 0xaf: return "Vol Up";
    case 0xb0: return "Next Track"; case 0xb1: return "Prev Track";
    case 0xb2: return "Media Stop"; case 0xb3: return "Play/Pause";
    default: break;   // remaining codes: GetKeyNameTextA(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC) << 16, ...)
    }
    static char buf[256];                                                    // DAT_1005c278
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);                        // own statement (call before the pushes)
    if (!GetKeyNameTextA(sc << 16, buf, sizeof buf))
        _snprintf(buf, sizeof buf, "Key 0x%X", vk);   // FUN_10001df0 -> _vsnprintf_l 10001d00 (legacy options |1, not snprintf's |2)
    return buf;
}

// FUN_100074e0: one editor row, a Hotkey member (thiscall), called per record by the menu's "Hotkeys" window.
// Shape from the decompile: the button label is a single ?: full expression (conditional temporaries, flag bits in
// the EH state), the row has Shift/Ctrl/Alt checkboxes only (no block_input checkbox), and the lookup key is rebuilt
// inline after the tree node (to_string 10002820 x4, operator+ 10011610 x3).
void Hotkey::DrawEditor(const char* ini) {
    if (ImGui::TreeNode(section.c_str())) {              // 1003fdd0
        if (ImGui::Button(g_bCapturingKey && gCaptureName == key
                              ? "Press a key..."
                              : (std::string(KeyName(vk_code)) + "##" + key).c_str())) {
            g_bCapturingKey = true;                       // DAT_1005be65
            gCaptureName = key;                         // DAT_1005b6d0 (assign with self check, 1000fb90)
        }
        // "Shift" from .rdata 0x1004b3f0, "Ctrl" built inline (0x6c727443), "Alt" from 0x1004b3f8; "##" = 0x1004a704.
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Shift") + "##" + key).c_str(), &shift);   // +0x39
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Ctrl") + "##" + key).c_str(), &ctrl);     // +0x3a
        ImGui::SameLine();
        ImGui::Checkbox((std::string("Alt") + "##" + key).c_str(), &alt);       // +0x3b
        ImGui::TreePop();                                // 10040450
    }
    // Every call: rebuild the key; when no capture is active and it changed, move the map entry and persist.
    std::string nk = std::to_string(vk_code) + std::to_string(shift) + std::to_string(ctrl) + std::to_string(alt);
    if (!g_bCapturingKey) {
        if (nk != key) {
            gHotkeyMap.erase(key);                      // inlined FNV-1a find + bucket unlink
            gHotkeyMap[nk] = this;                      // FUN_1000e850
            key = nk;
            Save(ini);                                   // FUN_10006520
        }
    }
}

// Round 69: the second half of the global containers, defined right before SubclassProc (10008210) with the TU's
// first #include <map>: the original emits _Throw_tree_length_error (a non-template inline of <xtree>, placed at its
// header position) at 0x10008200, after Hotkey::DrawEditor. Definition order (= initializer order) unchanged.
#include <map>
std::map<int, std::map<int, std::vector<Wrapper*>>> g_grid_3;  // 0x1005bf68 per-cell index
std::vector<unsigned long long> g_friends;                    // 0x1005c210: kind | (id << 32) per friend (round 54)
std::string g_unusedString;                                  // DAT_1005b6e8: never read in the original, only destroyed

// Highlight objects written to a display record's +0x30 by FramePass. 0x48 bytes, zeroed, then flags 0x103,
// 0x1f, 2.0f and an ABGR colour at +0x24; each creation bumps the debug "fcc" counter (DAT_1005be58).
extern long long fcc;
struct ColorFx {
    unsigned char type;    // +0x00 (3)
    unsigned char state;   // +0x01 (1)
    int kind;              // +0x04
    float scale;           // +0x08
    char pad0[0x18];       // +0x0c
    unsigned color;        // +0x24
    char pad1[0x20];       // +0x28
    // Round 226 (M3 Phase 1): 3-arg constructor (kind, scale, color) retires __forceinline — LTCG naturally inlines
    // all 3 startup allocations via constant-argument benefit bonus.
    ColorFx(int k, float sc, unsigned c) {
        memset(this, 0, sizeof(*this));
        type = 3;
        state = 1;
        ++fcc;
        kind = k;
        scale = sc;
        color = c;
    }
};
static_assert(sizeof(ColorFx) == 0x48, "ColorFx size");
ColorFx* g_colAimbot = new ColorFx(0x1f, 2.0f, 0xff0000ff);              // 0x1005c1c8 red
ColorFx* g_colFriendOn = new ColorFx(0x1f, 2.0f, 0xff00ff00);              // 0x1005bf14 green
ColorFx* g_mColSelected = new ColorFx(0x1f, 2.0f, 0xffff00ff);            // 0x1005bf60 magenta


