// Loads one hotkey from the INI, saving defaults if missing (FILE* intentionally unclosed, matching original).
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
    gHotkeyMap[key] = this;
    g_bHotkeyList.push_back(this);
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
            gHotkeyMap.erase(key);
            gHotkeyMap[nk] = this;
            key = nk;
            Save(ini);
        }
    }
}

#include <map>
std::map<int, std::map<int, std::vector<Wrapper*>>> g_spatialGrid;
std::vector<unsigned long long> g_friends;
std::string g_unusedString;

// Highlight effect written to a display record's colorFx slot by FramePass.
struct ColorFx {
    unsigned char type;
    unsigned char state;
    int kind;
    float scale;
    char pad0[0x18];
    unsigned color;
    char pad1[0x20];
    ColorFx(int k, float sc, unsigned c) {
        memset(this, 0, sizeof(*this));
        type = 3;
        state = 1;
        ++g_freeCountTotal;
        kind = k;
        scale = sc;
        color = c;
    }
};
static_assert(sizeof(ColorFx) == 0x48, "ColorFx size");
ColorFx* g_colAimbot = new ColorFx(0x1f, 2.0f, 0xff0000ff);
ColorFx* g_highlightFriend = new ColorFx(0x1f, 2.0f, 0xff00ff00);
ColorFx* gSelectedFxTint = new ColorFx(0x1f, 2.0f, 0xffff00ff);


