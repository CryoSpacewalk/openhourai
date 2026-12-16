// Remaining author modules not in TU A (console + helpers + config + hotkey_editor + ui_thread).
// The globals below replace glue.cpp; they were originally in .data at 0x1005xxxx.
#include <windows.h>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "config.h"
#include "hotkeyrec.h"
#include "timers.h"
#include "wrapper.h"

struct ClickEvent;

// The module-base globals (g_dreamseekerModuleVar, g_byondcoreModule, g_p*, g_gameObjOn) are defined in TU A
// (console.cpp, ahead of g_console): the original runs them first, and TU A's initializers run before this TU's.
extern HMODULE g_dreamseekerModuleVar, g_byondcoreModule;
extern unsigned char** g_gameObjOn;

// ---- config / hotkey tables -------------------------------------------------------------------------
// gCaptureName, gHotkeyMap, g_bHotkeyList, the object lists, g_grid_3, g_friends and the three highlight objects are
// defined in TU A (console.cpp): their initializers run between the export lookups and g_bCfg in the original.
extern std::unordered_map<std::string, Hotkey*> gHotkeyMap;
extern std::vector<Hotkey*> g_bHotkeyList;
bool g_bCapturingKey; extern std::string gCaptureName;

// ---- flags / state used across modules --------------------------------------------------------------
bool g_cheatEnabled = true, bSpoofEnabled = true, g_uiAutoStart, g_pClickRedirected, g_haveCursor;   // g_mouse45Held: linkage.inc (static)
char g_curSpoofHash[0x21];
signed char g_sightState = -1;
ClickRef g_lastKind0;   // DAT_1005bec8 kind, +4 id (round 75: one object; was g_lastKind0 + m_lastId)
short g_lastX_, g_lastYOn;
unsigned g_lastSelKind, g_lastSelId;
// g_lightingValue_ (DAT_1005bf50, a ColorMatrix*) is defined in TU A (tu_a_tail.inc), initializer after g_slogans4.
long long g_wrapperCount_2;
alignas(8) void* g_hwndGameVal;   // EMULATION (round 66): the original has an unreferenced 4-byte slot at 0x1005be94 before it
 int* g_theGameClientObj;

// ---- game memory pointers (found by signature scan in the real DLL) ---------------------------------
// g_curWorld / g_objTableA / g_objTableB / g_typeTable / g_theTypeCount: defined (startup-initialized) in console.cpp, round 66.
extern int** g_objTableA; extern int** g_objTableB; extern int** g_typeTable; extern int* g_theTypeCount;
extern unsigned char* g_curWorld;
// (g_curX / g_curY removed in round 58: they are g_theP24 / g_p049, console.cpp)
// round 92 (internal linkage, console_globals.inc): extern NameFn g_nameOfState;         // DAT_1005bf28 (initialized after g_console)

// ---- object lists -----------------------------------------------------------------------------------
extern std::vector<Wrapper*> gPlanes, gAllObjs, g_curMobs, g_objsFlag;   // defined in console.cpp (TU A)
extern std::map<int, std::map<int, std::vector<Wrapper*>>> g_grid_3;

// ---- hook trampolines -------------------------------------------------------------------------------
using ClickFn = int (__fastcall*)(int, int, ClickEvent*);
// round 92 (internal linkage, console_globals.inc): extern ClickFn mOrig_c1c4, orig_bf78_7, curOrig_bf0c, g_orig_bf08, sOrig_bf64;
// round 92 (internal linkage, console_globals.inc): extern int (*orig_getBuild7)();
void FramePass();
void LightingPlaneHook() { FramePass(); }
// hk_small: click_hooks.cpp since round 84 (the original places it at 0x1000b370, right before hk_c1c4)

// g_bOrigWndProc: linkage.inc (static, round 66)

char g_lastCachedHash[0x21];


// Main menu window (FUN_1000cb60, 0x1000cb60; ImGui 1.84 WIP f99fe72c4).
#include <windows.h>
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "config.h"
#include <vector>
#include <string>
#include <unordered_set>
#include <algorithm>
#include <bit>
#include "wrapper.h"
#include "timers.h"

extern Config g_bCfg;                       // 0x1005b700
extern BYTE** g_gameObjOn;                   // DAT_1005bf74
void SightToggle();                        // FUN_1000b830
#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)
// DAT_1005bf28 is g_nameOfState (DungClient::GetCidName, wrapper.h NameFn); round 58 removed the duplicate
// g_getSelectedTargetName global the draft had at the same address. Every name line is Text("%s", g_nameOfState(...)).
extern short *g_theP24, *g_p049;               // DAT_1005bf24 / bf04: player x / y (pointers found by FindOffsets)
extern void (*g_getPlayerXY1)();            // DAT_1005bf18 (initialized after g_console)

// ---- UI-state globals (hourai.dll addresses) ------------------------------------------------------
bool  g_aliveOnly = true;  // DAT_1005b0a1  "Non-Alive target restriction"
bool  g_safeguard;      // DAT_1005be44  "Safeguard" (persisted: [settings] safeguard=0/1)
bool  g_sortMobs_ = true;       // DAT_1005b0a2  "Sort mobs"
bool  g_aimbot5;         // DAT_1005be52  "Redirect click to nearest mob (aka aimbot)"
int   g_redirectRadius = 1;      // DAT_1005b4b0  slider 0..7
bool  g_hlAimbotEnabled = true;       // DAT_1005b0a0
bool  g_curAutoclick;      // DAT_1005be67
int   g_clickDelayMs = 250;   // DAT_1005b0a4  slider 50..1500
bool  g_holdLmbVal;        // DAT_1005be53  "Hold-LMB autoclicker activation"
bool  g_needTarget;     // DAT_1005be42  "Require target for aimbot/clicker"
bool  g_holdMouse45Flag;    // DAT_1005be40  "Hold Mouse4/5 for aimbot"
bool  g_bTargetSelect = true;   // DAT_1005b0aa  "Enable target select"
bool  g_bAltLmbSelect;   // DAT_1005be64  "Alt+LMB target select"
bool  fullbright;     // DAT_1005be66
BYTE  g_savedLightByteVar; // DAT_1005be47
bool  g_bUncloak;        // DAT_1005be46  "Uncloak mobs"
bool  g_bMobsList;       // DAT_1005be41  "Mobs/Friends list"
bool  g_showHelpVal;       // DAT_1005be68
bool  g_editHotkeys_9;    // DAT_1005be69
bool  g_hlFriends = true;      // DAT_1005b0ab
float g_fontScale = 1.0f;      // DAT_1005b0ac  applied to the window font scale each frame (+0x44 of current window)
// (round 60: initial values of the globals above read from the original .data at 0x1005b0a0..0x1005b0b0 / 0x1005b4b0)
// CID tables (round 60). The original holds the same 256 values (CRC-32 with polynomial 0xAF, MSB first; every value fits in
// 16 bits) twice: as 32-bit words in .data at 0x1005b0b0 (between g_fontScale and g_redirectRadius, never referenced: no code
// or data points into it) and as 16-bit words in .rdata at 0x10052320 (right after the Cozette font), which LoadConfig's
// inlined CidOf reads. Tested: a single writable unsigned int table is moved whole to .rdata (32-bit, no narrowing, nothing
// left in .data); a writable unsigned short table lands at the original's .rdata spot (a const one does not); an
// unreferenced table is dropped by LTCG. The /INCLUDE below keeps the unreferenced 32-bit copy, an EMULATION: what kept
// it alive in the original is unknown.
unsigned int g_cidTable5[256] = {
    0x0000, 0x00af, 0x015e, 0x01f1, 0x02bc, 0x0213, 0x03e2, 0x034d,
    0x0578, 0x05d7, 0x0426, 0x0489, 0x07c4, 0x076b, 0x069a, 0x0635,
    0x0af0, 0x0a5f, 0x0bae, 0x0b01, 0x084c, 0x08e3, 0x0912, 0x09bd,
    0x0f88, 0x0f27, 0x0ed6, 0x0e79, 0x0d34, 0x0d9b, 0x0c6a, 0x0cc5,
    0x15e0, 0x154f, 0x14be, 0x1411, 0x175c, 0x17f3, 0x1602, 0x16ad,
    0x1098, 0x1037, 0x11c6, 0x1169, 0x1224, 0x128b, 0x137a, 0x13d5,
    0x1f10, 0x1fbf, 0x1e4e, 0x1ee1, 0x1dac, 0x1d03, 0x1cf2, 0x1c5d,
    0x1a68, 0x1ac7, 0x1b36, 0x1b99, 0x18d4, 0x187b, 0x198a, 0x1925,
    0x2bc0, 0x2b6f, 0x2a9e, 0x2a31, 0x297c, 0x29d3, 0x2822, 0x288d,
    0x2eb8, 0x2e17, 0x2fe6, 0x2f49, 0x2c04, 0x2cab, 0x2d5a, 0x2df5,
    0x2130, 0x219f, 0x206e, 0x20c1, 0x238c, 0x2323, 0x22d2, 0x227d,
    0x2448, 0x24e7, 0x2516, 0x25b9, 0x26f4, 0x265b, 0x27aa, 0x2705,
    0x3e20, 0x3e8f, 0x3f7e, 0x3fd1, 0x3c9c, 0x3c33, 0x3dc2, 0x3d6d,
    0x3b58, 0x3bf7, 0x3a06, 0x3aa9, 0x39e4, 0x394b, 0x38ba, 0x3815,
    0x34d0, 0x347f, 0x358e, 0x3521, 0x366c, 0x36c3, 0x3732, 0x379d,
    0x31a8, 0x3107, 0x30f6, 0x3059, 0x3314, 0x33bb, 0x324a, 0x32e5,
    0x5780, 0x572f, 0x56de, 0x5671, 0x553c, 0x5593, 0x5462, 0x54cd,
    0x52f8, 0x5257, 0x53a6, 0x5309, 0x5044, 0x50eb, 0x511a, 0x51b5,
    0x5d70, 0x5ddf, 0x5c2e, 0x5c81, 0x5fcc, 0x5f63, 0x5e92, 0x5e3d,
    0x5808, 0x58a7, 0x5956, 0x59f9, 0x5ab4, 0x5a1b, 0x5bea, 0x5b45,
    0x4260, 0x42cf, 0x433e, 0x4391, 0x40dc, 0x4073, 0x4182, 0x412d,
    0x4718, 0x47b7, 0x4646, 0x46e9, 0x45a4, 0x450b, 0x44fa, 0x4455,
    0x4890, 0x483f, 0x49ce, 0x4961, 0x4a2c, 0x4a83, 0x4b72, 0x4bdd,
    0x4de8, 0x4d47, 0x4cb6, 0x4c19, 0x4f54, 0x4ffb, 0x4e0a, 0x4ea5,
    0x7c40, 0x7cef, 0x7d1e, 0x7db1, 0x7efc, 0x7e53, 0x7fa2, 0x7f0d,
    0x7938, 0x7997, 0x7866, 0x78c9, 0x7b84, 0x7b2b, 0x7ada, 0x7a75,
    0x76b0, 0x761f, 0x77ee, 0x7741, 0x740c, 0x74a3, 0x7552, 0x75fd,
    0x73c8, 0x7367, 0x7296, 0x7239, 0x7174, 0x71db, 0x702a, 0x7085,
    0x69a0, 0x690f, 0x68fe, 0x6851, 0x6b1c, 0x6bb3, 0x6a42, 0x6aed,
    0x6cd8, 0x6c77, 0x6d86, 0x6d29, 0x6e64, 0x6ecb, 0x6f3a, 0x6f95,
    0x6350, 0x63ff, 0x620e, 0x62a1, 0x61ec, 0x6143, 0x60b2, 0x601d,
    0x6628, 0x6687, 0x6776, 0x67d9, 0x6494, 0x643b, 0x65ca, 0x6565,
};
unsigned short g_cidTable16[256] = {
    0x0000, 0x00af, 0x015e, 0x01f1, 0x02bc, 0x0213, 0x03e2, 0x034d,
    0x0578, 0x05d7, 0x0426, 0x0489, 0x07c4, 0x076b, 0x069a, 0x0635,
    0x0af0, 0x0a5f, 0x0bae, 0x0b01, 0x084c, 0x08e3, 0x0912, 0x09bd,
    0x0f88, 0x0f27, 0x0ed6, 0x0e79, 0x0d34, 0x0d9b, 0x0c6a, 0x0cc5,
    0x15e0, 0x154f, 0x14be, 0x1411, 0x175c, 0x17f3, 0x1602, 0x16ad,
    0x1098, 0x1037, 0x11c6, 0x1169, 0x1224, 0x128b, 0x137a, 0x13d5,
    0x1f10, 0x1fbf, 0x1e4e, 0x1ee1, 0x1dac, 0x1d03, 0x1cf2, 0x1c5d,
    0x1a68, 0x1ac7, 0x1b36, 0x1b99, 0x18d4, 0x187b, 0x198a, 0x1925,
    0x2bc0, 0x2b6f, 0x2a9e, 0x2a31, 0x297c, 0x29d3, 0x2822, 0x288d,
    0x2eb8, 0x2e17, 0x2fe6, 0x2f49, 0x2c04, 0x2cab, 0x2d5a, 0x2df5,
    0x2130, 0x219f, 0x206e, 0x20c1, 0x238c, 0x2323, 0x22d2, 0x227d,
    0x2448, 0x24e7, 0x2516, 0x25b9, 0x26f4, 0x265b, 0x27aa, 0x2705,
    0x3e20, 0x3e8f, 0x3f7e, 0x3fd1, 0x3c9c, 0x3c33, 0x3dc2, 0x3d6d,
    0x3b58, 0x3bf7, 0x3a06, 0x3aa9, 0x39e4, 0x394b, 0x38ba, 0x3815,
    0x34d0, 0x347f, 0x358e, 0x3521, 0x366c, 0x36c3, 0x3732, 0x379d,
    0x31a8, 0x3107, 0x30f6, 0x3059, 0x3314, 0x33bb, 0x324a, 0x32e5,
    0x5780, 0x572f, 0x56de, 0x5671, 0x553c, 0x5593, 0x5462, 0x54cd,
    0x52f8, 0x5257, 0x53a6, 0x5309, 0x5044, 0x50eb, 0x511a, 0x51b5,
    0x5d70, 0x5ddf, 0x5c2e, 0x5c81, 0x5fcc, 0x5f63, 0x5e92, 0x5e3d,
    0x5808, 0x58a7, 0x5956, 0x59f9, 0x5ab4, 0x5a1b, 0x5bea, 0x5b45,
    0x4260, 0x42cf, 0x433e, 0x4391, 0x40dc, 0x4073, 0x4182, 0x412d,
    0x4718, 0x47b7, 0x4646, 0x46e9, 0x45a4, 0x450b, 0x44fa, 0x4455,
    0x4890, 0x483f, 0x49ce, 0x4961, 0x4a2c, 0x4a83, 0x4b72, 0x4bdd,
    0x4de8, 0x4d47, 0x4cb6, 0x4c19, 0x4f54, 0x4ffb, 0x4e0a, 0x4ea5,
    0x7c40, 0x7cef, 0x7d1e, 0x7db1, 0x7efc, 0x7e53, 0x7fa2, 0x7f0d,
    0x7938, 0x7997, 0x7866, 0x78c9, 0x7b84, 0x7b2b, 0x7ada, 0x7a75,
    0x76b0, 0x761f, 0x77ee, 0x7741, 0x740c, 0x74a3, 0x7552, 0x75fd,
    0x73c8, 0x7367, 0x7296, 0x7239, 0x7174, 0x71db, 0x702a, 0x7085,
    0x69a0, 0x690f, 0x68fe, 0x6851, 0x6b1c, 0x6bb3, 0x6a42, 0x6aed,
    0x6cd8, 0x6c77, 0x6d86, 0x6d29, 0x6e64, 0x6ecb, 0x6f3a, 0x6f95,
    0x6350, 0x63ff, 0x620e, 0x62a1, 0x61ec, 0x6143, 0x60b2, 0x601d,
    0x6628, 0x6687, 0x6776, 0x67d9, 0x6494, 0x643b, 0x65ca, 0x6565,
};
extern long long g_wrapperCount_2;
extern long long fcc;                     // DAT_1005be58 (glue.cpp)
extern std::vector<unsigned long long> g_friends;           // DAT_1005c210, defined in console.cpp (TU A)
extern std::vector<Wrapper*> g_curMobs;                    // DAT_1005c228
extern std::vector<Hotkey*> g_bHotkeyList;            // DAT_1005c1e4
extern unsigned g_lastSelKind, g_lastSelId;                     // DAT_1005be48 / be4c
int* LookupObject(ObjRef r);
bool SafeguardAllows(ObjRef r);                  // FUN_10009960, shared with the aimbot search (aimbot_search.cpp)
// g_friends: DAT_1005c210..c214, 8-byte records (two ints); stored/looked up through an unordered_set

void DrawConsole(bool* open);        // inlined into DrawMainMenu -> FUN_10002db0


// Click / target hooks and target-lookup helpers (1000b380..1000b6c0, 10003460..100034f0, 100099a0).
// ClickEvent layout is defined in byond_types.h (ByondClickParams).
#include <windows.h>
#include <cstdint>
#include <cstdlib>

struct ClickEvent;                                 // game structure, layout as above
using ClickFn = int (__fastcall*)(int, int, ClickEvent*);
// round 92 (internal linkage, console_globals.inc): extern ClickFn mOrig_c1c4, orig_bf78_7, curOrig_bf0c, g_orig_bf08, sOrig_bf64;

// ---- globals ---------------------------------------------------------------------------------------
extern bool g_safeguard;        // DAT_1005be44  skip targets the safeguard rejects
extern bool g_aimbot5;           // DAT_1005be52
extern bool g_holdMouse45Flag;      // DAT_1005be40
extern bool g_mouse45Held;      // DAT_1005c1e0
extern bool g_bTargetSelect;     // DAT_1005b0aa
extern bool g_bAltLmbSelect;     // DAT_1005be64
extern bool g_pClickRedirected;  // DAT_1005be6a  last click was replaced by the aimbot (so later hooks drop it)
extern bool g_haveCursor;       // DAT_1005be45
extern ClickRef g_lastKind0;     // DAT_1005bec8, DAT_1005becc   last click's object
extern short g_lastX_, g_lastYOn;        // DAT_1005be6c, DAT_1005be50
extern unsigned g_lastSelKind, g_lastSelId;   // DAT_1005be48, DAT_1005be4c   selected target (0,0 = none)
extern BYTE** g_gameObjOn;              // DAT_1005bf74
extern void (*g_getPlayerXY1)();         // DAT_1005bf18 (DSStat::GetDefaultStatCid)

// game tables found by signature scan (see init.cpp)
extern int** g_objTableA;       // DAT_1005bf5c   [id] -> entry (kind 1)
extern int** g_objTableB;       // DAT_1005bf58   [id] -> entry (kind 2)
extern int*  g_theTypeCount;       // DAT_1005bf10
extern int** g_typeTable;       // DAT_1005bf7c
extern int (*g_getCoords)(int, int);   // DAT_1005bf28 (used by 100034f0)

int* LookupObject(ObjRef r);   // FUN_10003490 (objects.cpp, TU A)


// ---- 100099a0: find the nearest eligible mob around map cell (x,y) and fire a synthetic click on it ----
bool RedirectClick(int x, int y, bool autoclickTimed, unsigned char modifiers, uint64_t currentTarget);
extern int g_redirectRadius;          // DAT_1005b4b0 (N, scans the (2N+1)x(2N+1) square)


// RedirectClick (FUN_100099a0) summary, from the decompile:
//  1. Bails out if x/y are -1, or if "require target" is on and nothing is selected.
//  2. For every cell in the (2N+1)x(2N+1) square around (x,y) it walks the game's per-cell object lists
//     (a std::map<int, std::map<int, vector<Obj*>>> at DAT_1005bf68, built lazily) and collects each object of
//     kind 1 (mob) that is not the player, optionally restricted to a size/state window when "Non-Alive target
//     restriction" is on. Candidate score = |dx| + |dy| + 1, minus 1 for the already-selected target.
//  3. std::sort by score, then the first candidate that is (a) the selected target when one is selected,
//     (b) not in the friends vector (DAT_1005c210..214), and (c) passes the Safeguard test (type flags &0x30 == 0,
//     visibility byte > 9, and FUN_10009960) is chosen.
//  4. Builds a click record for it (position from the object, random sub-cell offsets 12..20 via rand()%9+12,
//     map-window name "mapwindow.map") and replays it through the original handlers in the order
//     c1c4 -> bf78 -> bf0c -> bf08 -> bf64, then stamps the time (DAT_1005bed8) for the autoclicker rate limit.

// Hotkey and low-level input hook layer (100070f0, 100082c0, 10008460, 10008500, 10008700, 1000b830, 1000c8c0).
#include <windows.h>
#include <string>
#include <unordered_map>
#include "config.h"
#include "imgui/imgui.h"

#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)

// ---- globals (addresses in hourai.dll) -------------------------------------------------------
// fullbright, g_savedLightByteVar, g_aimbot5, g_curAutoclick: defined in menu.cpp (same DAT addresses).
// g_uiVisible, g_sightState, g_gameObjOn: defined in the TU-B globals preamble.
extern bool  fullbright;        // DAT_1005be66  (menu.cpp: fullbright)
extern BYTE  g_savedLightByteVar;    // DAT_1005be47
extern bool  g_aimbot5;            // DAT_1005be52  (menu.cpp: g_aimbot5)
extern bool  g_curAutoclick;         // DAT_1005be67  (menu.cpp: g_curAutoclick)
extern bool  g_uiVisible;         // DAT_1005b6c4
extern bool g_bCapturingKey;       // DAT_1005be65  true while the "Press a key..." dialog waits
extern std::string gCaptureName; // DAT_1005b6d0  name of the binding being edited
extern unsigned char** g_gameObjOn; // DAT_1005bf74  pointer to pointer to the game's client object
extern signed char g_sightState;        // DAT_1005b0a8 (0..3, 0xff = start)
extern unsigned g_theSightCur, g_sightSavedFlag;   // defined in linkage.inc (round 66: extern zero-init block)                    // DAT_1005be60, DAT_1005bed0
void SightToggle();


// ---- 100082c0: look up the binding for a key-down message -------------------------------------
// Read from the disassembly (0x100082c0..0x10008328): sprintf (FUN_10001db0) into a 256-byte buffer with
// vk, io.KeyShift (GImGui+0xfd), io.KeyCtrl (+0xfc), io.KeyAlt (+0xfe) -- bools promoted by movzx, no casts.
// Then gHotkeyMap.contains(std::string(buf)) (FUN_10010ad0, C++20) and gHotkeyMap[std::string(buf)]
// (FUN_1000e990 = operator[](key_type&&) on the map at 0x1005c1f0; the editor's lvalue form is FUN_1000e850).
extern std::unordered_map<std::string, Hotkey*> gHotkeyMap;   // 0x1005c1f0

// ---- 10008700: feed ImGui's IO directly from hook messages (ImGuiIO at DAT_1005bee0 = GImGui) ---
// Returns 0 = ignore, 1 = handled/pass, 2 = swallow (UI visible and ImGui wants the keyboard).
// (Body: sets KeysDown[0x100+vk], KeyCtrl/Shift/Alt at +0xfc/+0xfd/+0xfe, ToUnicodeEx ->
//  AddInputCharacter, mouse buttons/wheel via SetCapture/ReleaseCapture; see decomp for the full switch.)

// ---- 10008500: WH_KEYBOARD_LL-style callback (code==0 means HC_ACTION) -------------------------
LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp);
LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp);
int ForwardToImGui(int nCode, unsigned msg, void* data, char isMouse);   // FUN_10008700 (nCode unused)


// Aimbot cell searches (RedirectClick 100099a0 and PickAimbotTarget 1000a080).
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <cstdlib>
#include <map>
#include <vector>
#include "wrapper.h"

extern std::map<int, std::map<int, std::vector<Wrapper*>>> g_grid_3;
extern int g_redirectRadius;
extern int g_clickDelayMs;
extern bool g_needTarget, g_safeguard, g_aliveOnly;
extern std::vector<unsigned long long> g_friends;
extern bool IsFriend(int kind, int id);
extern int* LookupObject(ObjRef r);
extern BYTE** g_gameObjOn;
extern short* g_theP24;   // DAT_1005bf24 player x (round 58: was a duplicate g_curX)
extern short* g_p049;   // DAT_1005bf04 player y
extern ClickRef g_lastKind0;
extern short g_lastX_, g_lastYOn;
extern unsigned g_lastSelKind, g_lastSelId;
using ClickFn = int (__fastcall*)(int, int, struct ClickEvent*);
using ClickFnC = int (__cdecl*)(struct ClickEvent*);
// round 92 (internal linkage, console_globals.inc): extern ClickFn mOrig_c1c4, orig_bf78_7, curOrig_bf0c, g_orig_bf08, sOrig_bf64;

// DAT_1005bf18 returns the local player's identity in the high dword.
extern void (*g_getPlayerXY1)();

unsigned long long bLastRedirectTick;   // DAT_1005bed8 (ms, system clock); extern linkage (round 66: extern zero-init block)
namespace {
struct Candidate { unsigned score; Wrapper* object; };

std::vector<Candidate> FindCandidates(int x, int y, int playerId) {
    std::vector<Candidate> out;
    const int radius = (std::max)(0, (std::min)(g_redirectRadius, 64));
    for (int cx = x - radius; cx <= x + radius; ++cx) {
        auto xi = g_grid_3.find(cx);
        if (xi == g_grid_3.end()) continue;
        for (int cy = y - radius; cy <= y + radius; ++cy) {
            auto yi = xi->second.find(cy);
            if (yi == xi->second.end()) continue;
            for (Wrapper* w : yi->second) {
                if (!w || w->kind != 1 || !w->disp) continue;
                if (w->id == playerId) continue;
                if (g_aliveOnly) {
                    const float state = *reinterpret_cast<float*>(w->disp + 0x14);
                    if (static_cast<int>(state * 100.0f) - 0x17c < 0 ||
                        static_cast<int>(state * 100.0f) - 0x17c >= 0x79) continue;
                }
                const int ox = *reinterpret_cast<short*>(w->disp + 0x6c);
                const int oy = *reinterpret_cast<short*>(w->disp + 0x6e);
                unsigned score = std::abs(ox - x) + std::abs(oy - y) + 1;
                out.push_back({score, w});
            }
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Candidate& a, const Candidate& b) {
        return a.score < b.score;
    });
    return out;
}

uint64_t PlayerIdentity() {
    uint64_t identity = 0;
    if (g_getPlayerXY1) reinterpret_cast<void (__stdcall*)(uint64_t*)>(g_getPlayerXY1)(&identity);
    return identity;
}

bool Eligible(Wrapper* w) {
    if (g_needTarget && (w->kind != static_cast<int>(g_lastSelKind) || w->id != static_cast<int>(g_lastSelId))) return false;
    if (IsFriend(w->kind, w->id)) return false;
    if (g_safeguard) {
        int* type = w->typeRec ? w->typeRec : LookupObject(w->ref);
        if (type && ((reinterpret_cast<unsigned char*>(type)[0x41] & 0x30) != 0 ||
                     reinterpret_cast<unsigned char*>(type)[0x97] <= 9)) return false;
        if (type && g_gameObjOn && *g_gameObjOn &&
            static_cast<int>(static_cast<signed char>(type[0xe])) > (*g_gameObjOn)[0x222]) return false;
    }
    return true;
}

Wrapper* Choose(int x, int y, int playerId, int biasKind, int biasId) {
    auto candidates = FindCandidates(x, y, playerId);
    if (biasKind || biasId) for (Candidate& c : candidates)
        if (c.object->kind == biasKind && c.object->id == biasId) --c.score;
    std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        return a.score < b.score;
    });
    for (const Candidate& c : candidates) if (Eligible(c.object)) return c.object;
    return nullptr;
}
}


// Synthetic click record handed to the five click stages (offsets from the decompile of FUN_100099a0; 0x44 bytes).
struct ClickRec {
    int kind, id, f8;           // +0x00 +0x04 +0x08 (3)
    short mx, my;               // +0x0c +0x0e
    int f10;                    // +0x10 (1)
    unsigned char mods, b15, stage, b17;   // +0x14 modifier byte, +0x16 stage number (2, 1, 3)
    const char* window;         // +0x18 "mapwindow.map"
    int f1c;                    // +0x1c
    short s20, s22, s24, s26, s28, s2a, s2c, s2e, s30, s32;   // +0x20..+0x33
    int z34, z38, z3c, z40;     // +0x34..+0x43 zeroed
};


// Per-frame object map rebuild (BuildFrameObjects, 1000a5b0). Layouts in byond_types.h.
//
#include <windows.h>
#include <algorithm>
#include <map>
#include <unordered_set>
#include <vector>
//
// Game side (all read from byondcore.dll memory, address found by signature scan, DAT_1005bf1c = `world`):
//   world+4  -> base of an array of 0xd8-byte records ("planes" first, then objects, same array)
//   world+8  -> int16 count of planes
//   record+0x0c int kind (1 = mob, 2 = obj/other), +0x10 int id, +0x6c int16 map x, +0x6e int16 map y
//   plane record: +0xae int16 first object index, +0xb0 int16 one-past-last object index
// Author side (wrapper allocated with operator new(0x10)):
#include "wrapper.h"

extern BYTE* g_curWorld;                                   // DAT_1005bf1c
extern std::vector<Wrapper*> gPlanes;                  // DAT_1005c238..c23c, rebuilt every frame
extern std::vector<Wrapper*> gAllObjs;                 // DAT_1005c1d0..c1d4
extern std::vector<Wrapper*> g_curMobs;                    // DAT_1005c228..c22c (kind 1)
extern std::vector<Wrapper*> g_objsFlag;                    // DAT_1005c21c..c220 (kind 2)
// per-cell index: x -> y -> wrappers standing on that cell (std::map nodes at DAT_1005bf68; size at bf6c)
extern std::map<int, std::map<int, std::vector<Wrapper*>>> g_grid_3;
extern bool g_sortMobs_;                                 // DAT_1005b0a2
extern long long g_wrapperCount_2;               // DAT_1005bec0/bec4: live wrapper counter (debug "fcc"); signed (round 124: `--` is sub/sbb as in the original)
int* LookupObject(ObjRef r);

// Round 90: the former FreeAll(v) helper is written out at its two call sites (the original has no such function, and
// with the planes lambda LTCG kept the helper out of line): delete each wrapper, decrement the 64-bit counter, clear.


// FUN_1000a080 (1319 bytes) - same cell-square search as RedirectClick (see click_hooks.cpp) but read-only:
//   * starts from the last click position (DAT_1005be6c / be50) when its object is a mob (kind 1),
//   * honours "require target", scans the (2N+1)^2 cells with N = aimbot radius,
//   * scores candidates |dx|+|dy|+1 (minus one for the selected target), sorts,
//   * returns the first candidate that is the selected target (or any when none is selected), not a friend,
//     and passes the Safeguard predicate; otherwise returns 0.
// The result (kind,id as one 64-bit value) is what lighting.cpp's FramePass tints with the aimbot colour.

// Per-frame pass (FramePass, 1000ae50) run from hk_loadMap (1000b750): object rebuild, autoclicker,
// aimbot target highlight, fullbright/sight lighting overrides, and uncloak/color highlights.
#include <windows.h>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <vector>
#include "timers.h"

#include "wrapper.h"
using Entry = Wrapper;   // same object as object_map.cpp's Wrapper (nameRec == typeRec)

extern std::vector<Entry*> gPlanes;   // DAT_1005c238..c23c  (display-plane list)
extern std::vector<Entry*> g_curMobs;     // DAT_1005c228..c22c  (mobs on screen)
extern bool fullbright, g_curAutoclick, g_holdLmbVal, g_haveCursor, g_needTarget, g_aimbot5, g_holdMouse45Flag, g_mouse45Held;
extern bool g_hlAimbotEnabled, g_bUncloak, g_hlFriends;
extern signed char g_sightState;              // DAT_1005b0a8 (0xff = "off")
extern unsigned g_lastSelKind, g_lastSelId;    // DAT_1005be48 / be4c
struct ColorFx;                                                  // 0x48-byte highlight object (console.cpp)
extern ColorFx *g_mColSelected, *g_colAimbot, *g_colFriendOn;      // DAT_1005bf60, c1c8, bf14 (heap objects, not colours)
struct ColorMatrix;
extern ColorMatrix* g_lightingValue_;                             // DAT_1005bf50 (heap colour matrix, tu_a_tail.inc)
extern short *g_theP24, *g_p049;         // DAT_1005bf24 / bf04 (cursor map cell)
// round 92 (internal linkage, console_globals.inc): extern NameFn g_nameOfState;                              // DAT_1005bf28 (wrapper.h)
extern unsigned char** g_gameObjOn;                    // DAT_1005bf74
extern bool RedirectClick(int x, int y, bool timed, unsigned char mods, uint64_t target);
extern uint64_t PickAimbotTarget(uint64_t exempt);                  // FUN_1000a080
extern std::vector<unsigned long long> g_friends;                     // DAT_1005c210..c214
void BuildFrameObjects();                            // FUN_1000a5b0


// Config load (1000bfa0) and default hotkey creation (1000b9e0).
// NOTE: the decompile contains no CID "reverser": the help text says it only exists when enabled at compile
// time, but in this binary target-cid/cached-hash are only read and never used to reverse or validate a hash.
// The forward direction exists: the "Current hash" log line prints CidOf(g_curSpoofHash, 32) (round 60).
#include <windows.h>
#include <cstdio>
#include <random>
#include <string>
#include <vector>
#include "config.h"


#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)
extern Config g_bCfg;                                     // 0x1005b700
extern bool g_cheatEnabled, bSpoofEnabled, g_uiAutoStart, g_safeguard;
extern float g_fontScale;                                // DAT_1005b0ac
extern char g_curSpoofHash[0x21];                           // DAT_1005be70
extern char g_lastCachedHash[0x21];  // DAT_1005be9c                         // read from "cached-hash"

// CID of the spoof hash (inlined into LoadConfig at 0x1000c84d, round 60): a CRC-32 with polynomial 0xAF ("CRC-32/XFER"
// polynomial), MSB first, init 0xFFFFFFFF, no final xor, over all 32 bytes of g_curSpoofHash. The original's table is 256
// entries; see g_cidTable5 (menu.cpp).
extern unsigned short g_cidTable16[256];                 // read through 0x10052320 (menu.cpp)

// FUN_1000b9e0: builds the five default hotkey records and loads each from the INI (LoadHotkey writes the
// defaults first if the section is missing). Record layout: Hotkey (config.h); name = INI section.
extern std::vector<Hotkey*> g_bHotkeyList;


// DllMain (1000e490), InitThread (1000e2d0), signature scan (10003510), and Detours hook installation.
#include <windows.h>
#include <psapi.h>
#include <detours.h>
#include <ctime>
#include <cstdlib>
#include <cstring>

#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)
void LoadConfig();                    // FUN_1000bfa0
DWORD UiThread(LPVOID);               // FUN_10009600 (cdecl; cast at CreateThread)
void LightingPlaneHook();             // FUN_1000ae50 (not yet reconstructed)

// ---- pattern scanner (100440b0): "AA BB ?? CC" text pattern, scans a loaded module's image -----------
// Returns the address of the first match + `offset`; if offset != 0 on the C7-style patterns the caller
// dereferences it to get the operand (a global pointer inside the game). Returns 0 if the module is missing.
uintptr_t PatternScan(const char* module, const char* pattern, short offset);   // scan.cpp (offset is a short)

// ---- game addresses found at startup (all inside byondcore.dll / dreamseeker.exe) -------------------
extern unsigned char* g_curWorld; extern int **g_objTableA, **g_objTableB, **g_typeTable; extern int* g_theTypeCount;
extern short *g_theP24, *g_p049;  // startup-initialized pointers at DAT_1005bf1c/5c/58/7c/10/24/04
extern HMODULE g_dreamseekerModuleVar, g_byondcoreModule;
extern unsigned char** g_gameObjOn;                                    // startup-initialized at DAT_1005bf74
extern void *g_lastOrigA;                                                   // DAT_1005c1c0, initialized after g_console
// round 92 (internal linkage, console_globals.inc): extern bool (*orig_loadMapHook)(int, int, int, int);                   // DAT_1005bf20
// round 92 (internal linkage, console_globals.inc): extern int (__thiscall* orig_wndMsg)(void*, int, int, int);     // DAT_1005bf2c (thiscall target)


// ---- hook bodies (1000b3xx..1000b7xx). `orig_*` are the Detours trampolines. ---------------------------
// round 92 (internal linkage, console_globals.inc): extern int  (*orig_getBuild7)();        // DAT_1005bf00, called to get the BYOND build number
struct ClickEvent; using ClickFn = int (__fastcall*)(int, int, ClickEvent*);
// round 92 (internal linkage, console_globals.inc): extern ClickFn mOrig_c1c4, orig_bf78_7, curOrig_bf0c, g_orig_bf08, sOrig_bf64;
char __fastcall hk_c1c4(int, int, ClickEvent*); char __fastcall hk_bf78(int, int, ClickEvent*); int __fastcall hk_bf0c(int, int, ClickEvent*); int __fastcall hk_bf08(int, int, ClickEvent*); int __fastcall hk_bf64(int, int, ClickEvent*);
extern bool g_cheatEnabled;            // DAT_1005b0a3 (config "cheat_enabled")
extern bool bSpoofEnabled;            // DAT_1005b0a9 (config "spoofer-enabled")
extern bool g_uiAutoStart;             // DAT_1005be43 (config flag; selects the delayed UI-thread path)
extern char g_curSpoofHash[0x21];         // DAT_1005be70 (the 32-hex-digit value from config / auto-generated)


// FUN_1000b7e0: hooks a thiscall method of the game client (ret 0Ch). Round 66: written as __fastcall (self in ecx, edx
// unused) like the click hooks; the original pointer is __thiscall (self stays in ecx). On message 1000 it saves the client
// object (DAT_1005be54 = g_theGameClientObj, whose +0x200/+0x204 the UI thread subtracts from the mouse position) and starts
// the UI thread. Behaviour fix: the draft's cdecl version left 12 bytes on the caller's stack and never set the object.
extern int* g_theGameClientObj;                    // DAT_1005be54 (was also declared here as an unused g_uiOwner)
// The other hooks (b380/b410/b4a0/b620/b6c0) wrap click / target-selection handlers: they record the last
// click (DAT_1005bec8/becc/be6c/be50), skip clicks on blocked targets (lookup FUN_10003490) and, when the
// aimbot flag is on, call FUN_100099a0 to adjust the target. Not reconstructed here.


// ---- 10009600: UI thread (shown here only as far as it was read) --------------------------------------
// Logs "Created UI thread"; if g_uiAutoStart is false shows MessageBox "click OK once fully loaded and in
// fullscreen" (title "load") else Sleep(8000); then shows the same box again, and loops calling
// FUN_10042a80(1) (Kiero/MinHook init) until it succeeds, showing "uierror" on failure; on success binds
// two D3D9 vtable slots (+0x40 EndScene? / +0x44 ...) through FUN_10043a70 -> hooks 10008280 / 10008bb0.


// ---- forward declarations ----
const char* __fastcall KeyName(UINT vk);
bool RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt);
unsigned long long PickAimbotTarget();
void BuildFrameObjects();
void SightToggle();

