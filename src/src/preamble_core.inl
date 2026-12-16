// Core utility functions: FileExists (10004130), SubclassProc (10008210), Timestamp (100028a0).
#include <windows.h>
#include <chrono>
#include <cstdio>
#include <ctime>
namespace std { namespace filesystem { class path; } }   // <filesystem> is included late in config_impl.inl
#include <iomanip>
#include <sstream>
#include <string>
#include "imgui/imgui.h"
#include "timers.h"


// (100036c0 is the STL's std::filesystem::_Convert_narrow_to_wide, reached through path(const char*); the former
// draft Widen() helper was removed.)

// ---- 10008210 --------------------------------------------------------------------------------------
// Subclassed game-window procedure. On WM_SETFOCUS(7)/WM_KILLFOCUS(8) it clears ImGui's key/modifier state
// (so keys do not stick after alt-tab), then always forwards to the original procedure.
extern WNDPROC g_bOrigWndProc;                          // DAT_1005c1cc


// ---- 10008700 --------------------------------------------------------------------------------------
// Feeds ImGui's IO directly from the low-level hook data (same logic as ImGui_ImplWin32_WndProcHandler).
//   isMouse == 0: `data` is a KBDLLHOOKSTRUCT* (vkCode first), msg is WM_KEY*/WM_SYSKEY*
//   isMouse == 1: `data` is an MSLLHOOKSTRUCT* (mouseData at +8: high word at +10 = XBUTTON index / wheel delta)
// Returns 0 = nothing to do, 1 = processed, 2 = processed and the UI wants the input (visible + WantCapture*).
extern bool g_uiVisible;            // DAT_1005b6c4
extern bool g_mouse45Held;          // DAT_1005c1e0 (XBUTTON1/2 currently held; used by "Hold Mouse4/5 for aimbot")
extern void* g_hwndGameVal;            // DAT_1005be98


// ---- 100028a0 --------------------------------------------------------------------------------------
// "[HH:MM:SS.mmm]". The original builds it with std::ostringstream, std::put_time("%H:%M:%S") and a
// zero-filled width-3 millisecond field; the result is returned by value.
// Read from FUN_100028a0: _Xtime_get_ticks (= system_clock::now), ms = ticks/10000 % 1000, t = ticks/1e7,
// _localtime64_s, then an ostringstream: "[" << put_time(&tm, "%H:%M:%S") << '.' (FUN_10010740, the char
// inserter) << setfill('0') (inlined: ios fill at +0x40) << setw(3) (std::setw import) << ms (operator<<(__int64))
// << "]"; finally oss.str() is copied, destroyed, and its c_str() returned (dangling, as in the original).
const char* Timestamp() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmv;
    localtime_s(&tmv, &t);
    std::ostringstream oss;
    oss << "[" << std::put_time(&tmv, "%H:%M:%S") << '.' << std::setfill('0') << std::setw(3) << ms.count() << "]";
    return oss.str().c_str();
}

// ---- 10002be0 --------------------------------------------------------------------------------------
// RollingAvg::Add: push_back, add to the running sum, drop the oldest sample past maxSamples. Out of line here
// (not in-class in timers.h): the original emits it in this TU right after Timestamp, although only FramePass calls it.
void RollingAvg::Add(double v) {
    samples.push_back(v);
    sum += v;
    if (samples.size() > maxSamples) {
        sum -= samples.front();
        samples.pop_front();
    }
}

// ---- 10002cc0 --------------------------------------------------------------------------------------
// Round 68: out of class (was an in-class inline in console.h); placed after RollingAvg::Add by tu_assemble.py.
void AppConsole::ClearLog() {                  // FUN_10002cc0
    for (int i = 0; i < Items.Size; i++) free(Items[i]);
    Items.clear();
}

// ---- 10002d30 --------------------------------------------------------------------------------------
// Variadic member => __cdecl with `this` pushed on the stack, which is why Ghidra shows the Timestamp() result (still
// in eax) as `this` and 0x1005bf80 as the first argument.
void AppConsole::AddLog(const char* fmt, ...) {  // FUN_10002d30
    char buf[1024];
    va_list args; va_start(args, fmt);
    // The demo's `#define vsnprintf _vsnprintf` (MSVC): the original calls _vsnprintf_l 10001d00 (legacy options |1),
    // the same helper ImGui's ImFormatStringV uses.
    _vsnprintf(buf, sizeof buf, fmt, args); buf[sizeof buf - 1] = 0;
    va_end(args);
    char* dup = Strdup(buf); Items.push_back(dup);          // push_back out of line (1000f640, 4 callers); malloc + memcpy of strlen+1 (inlined; no _strdup import in the original)
}

// AppConsole: trimmed Dear ImGui ExampleAppConsole (Items / Filter / AutoScroll / ScrollToBottom).
// Global instance at 0x1005bf80 (Draw 10002db0, AddLog 10002d30, ClearLog 10002cc0).
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unordered_map>
#include <vector>
#include "imgui/imgui.h"
#include "wrapper.h"
// Round 226 (M3 Phase 1): standard C++11 explicit instantiation declaration retires the round-120 static_assert hack,
// instantiating std::vector<Wrapper*> after timers.h's deque<double> and before config.h's unordered_map<string,string>.
extern template class std::vector<Wrapper*>;

#include "console.h"

// Module-base globals, g_console, and BYOND export lookups (defined in objects_offsets.inl after ExeDir).
extern HMODULE g_dreamseekerModuleVar, g_byondcoreModule;
extern unsigned char* g_curWorld;
extern int **g_objTableA, **g_objTableB, **g_typeTable;
extern int* g_theTypeCount;
extern short *g_theP24, *g_p049;
extern unsigned char** g_gameObjOn;


struct ClickEvent;
static void* FindByondExport(const char* name);
extern void* g_getByondVersion;
// round 92 (internal linkage, console_globals.inc): extern int (*orig_getBuild7)();
extern void* g_myIsByondMember;
// round 92 (internal linkage, console_globals.inc): extern NameFn g_nameOfState;
// round 92 (internal linkage, console_globals.inc): extern char* (*gOrig_getIdString)(void*);
extern void (*g_getPlayerXY1)();
using InitClickFn = int (__fastcall*)(int, int, ClickEvent*);
// round 92 (internal linkage, console_globals.inc): extern InitClickFn mOrig_c1c4, orig_bf78_7, sOrig_bf64, curOrig_bf0c, g_orig_bf08;
extern void* g_lastOrigA;
// round 92 (internal linkage, console_globals.inc): extern bool (*orig_loadMapHook)(int, int, int, int);
// round 92 (internal linkage, console_globals.inc): extern int (__thiscall* orig_wndMsg)(void*, int, int, int);

// Containers and highlight objects (defined in config_impl.inl / hotkey_editor.inl to match template order).
struct Hotkey;
extern std::string gCaptureName;
extern std::unordered_map<std::string, Hotkey*> gHotkeyMap;
extern std::vector<Hotkey*> g_bHotkeyList;
extern std::vector<Wrapper*> g_curMobs, gAllObjs, g_objsFlag, gPlanes;
extern std::vector<unsigned long long> g_friends;
extern std::string g_unusedString;
struct ColorFx;
extern ColorFx *g_colAimbot, *g_colFriendOn, *g_mColSelected;


inline AppConsole::AppConsole() : Filter("-[info]") {
    ClearLog();
    memset(InputBuf, 0, sizeof(InputBuf));
    AutoScroll = true;
    ScrollToBottom = false;
}

static void* FindByondExport(const char* name) { return reinterpret_cast<void*>(GetProcAddress(g_byondcoreModule, name)); }

// Config class preamble (see config.h and config_impl.inl).
#include "config.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <random>

#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)
namespace std { namespace filesystem { class path; } }   // <filesystem> is included late in config_impl.inl
// FUN_10004130. Called as FileExists(buf): the char* converts to a std::filesystem::path temporary (STL
// _Convert_narrow_to_wide 100036c0 with __std_fs_code_page 10046e98; path dtor 10003820). No author "Widen" exists.
bool FileExists(const std::filesystem::path& p);
// Defined in config_impl.inl after MigrateOldSpoofSection (literal pool order); inlined into Config::Load.
static std::string BackupConfigPath(const std::string& dir);


// (Hotkey::Save, FUN_10006520: defined in-class in hotkeyrec.h since round 58)

// Game-object lookup helpers. TU A in the original: 10003460 TypeRecord, 10003490 LookupObject, 100034f0 NameOfOut, right
// after ExeDir (10003250). Callers are all in TU B (click hooks, aimbot search, object map, lighting, menu), so the
// functions have external linkage. Moved here from click_hooks.cpp / lighting.cpp in round 42.
#include <windows.h>
#include "wrapper.h"

extern int** g_objTableA;         // DAT_1005bf5c   [id] -> entry (kind 1)
extern int** g_objTableB;         // DAT_1005bf58   [id] -> entry (kind 2)

extern int*  g_theTypeCount;       // DAT_1005bf10
extern int** g_typeTable;       // DAT_1005bf7c
// round 92 (internal linkage, console_globals.inc): extern NameFn g_nameOfState;         // DAT_1005bf28 (wrapper.h: __fastcall, game object in ecx and edx)
extern unsigned char** g_gameObjOn;   // DAT_1005bf74


// Hotkey loader (10006850) and editor row (100074e0).
// Each hotkey is one INI section named after the action (aimbot, autoclicker, fullbright, sight, ...), with keys
// vk_code / block_input / shift / ctrl / alt (written by Hotkey::Save, FUN_10006520).
// A global table (0x1005c1f0, std::unordered_map<std::string, Hotkey*>) is keyed by
//   to_string(vk) + to_string(shift) + to_string(ctrl) + to_string(alt)
// and a flat std::vector<Hotkey*> (DAT_1005c1e8) lists all records in the order they were loaded.
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
#include "imgui/imgui.h"
#include "config.h"

extern std::unordered_map<std::string, Hotkey*> gHotkeyMap;   // 0x1005c1f0
extern std::vector<Hotkey*> g_bHotkeyList;                       // 0x1005c1e8
extern bool g_bCapturingKey;                                        // DAT_1005be65
extern std::string gCaptureName;                                  // DAT_1005b6d0
const char* __fastcall KeyName(UINT vk);                                      // FUN_100070f0


// UI thread and Direct3D 9 hooks (Kiero 1.2.6, MinHook 1.3.3, ImGui f99fe72c4).
// Sources (Ghidra): 10009600 UI thread, 10042a80 kiero::init, 10043a70 kiero bind (MinHook create+enable),
// 10008280 Reset hook, 10008bb0 Present hook, 10008210 subclassed WndProc, 100086b0 helper thread.
// Library identities (all pinned elsewhere): Kiero 1.2.6 effective (D3D9 config), MinHook 1.3.3, ImGui f99fe72c4.
// Kiero's D3D9 method table is the device vtable copied into a 0x77-entry calloc'd array (DAT_1005c254):
//   +0x40 = index 16 = IDirect3DDevice9::Reset      -> hooked by FUN_10008280  (orig saved at DAT_1005c1dc)
//   +0x44 = index 17 = IDirect3DDevice9::Present    -> hooked by FUN_10008bb0  (orig saved at DAT_1005c234)
#include <windows.h>
#include <d3d9.h>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_dx9.h"
#include "kiero.h"
#include "cozette_font.inc"                 // DAT_1004c230: base85 CozetteVector (tools/extract_font85.py)

#include "console.h"                 // Log(...) = g_console.AddLog(fmt, Timestamp(), ...)
void DrawMainMenu();                    // FUN_1000cb60
extern bool g_uiVisible;                // DAT_1005b6c4
extern bool g_uiAutoStart;              // DAT_1005be43
extern void* g_hwndGameVal;                // DAT_1005be98
extern int*  g_theGameClientObj;           // DAT_1005be54 (offsets +0x200/+0x204 = viewport origin, subtracted from the mouse pos)
LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM);   // FUN_10008210: CallWindowProcA(prev, ...) with a memset prologue
// Round 111: the previous window procedure goes to g_bOrigWndProc (linkage.inc, DAT_1005c1cc), which SubclassProc
// passes to CallWindowProcA. A separate unread static here had let LTCG drop the store (and SubclassProc read null).

typedef HRESULT(__stdcall* Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
typedef HRESULT(__stdcall* Present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
static Reset_t   oReset;                // DAT_1005c1dc
static Present_t oPresent;              // DAT_1005c234
// g_first: function-local static in hkPresent (round 66; the original has it among the local statics, 0x1005b958)


// ---- 10008bb0: Present hook; first call performs all ImGui setup (backends inlined by LTCG) ------------
LRESULT CALLBACK KeyboardHook(int, WPARAM, LPARAM);   // FUN_10008500
LRESULT CALLBACK MouseHook(int, WPARAM, LPARAM);      // FUN_10008460


// Hotkey and low-level Windows input hook layer.
// Sources (Ghidra): 100070f0 key names, 1000c8c0 dispatch, 100082c0 binding lookup, 10008700 ImGui input
// forwarding, 10008460 mouse hook, 10008500 keyboard hook, 1000b830 "sight" state machine.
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


// ---- forward declarations ----
const char* __fastcall KeyName(UINT vk);
bool __fastcall RunHotkey(const Hotkey& h);
LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM);
int ForwardToImGui(int nCode, unsigned msg, void* data, char isMouse);
// FindOffsets (init.cpp, 10003510) is defined in TU A since round 57 (one author TU): its externs
uintptr_t PatternScan(const char* module, const char* pattern, short offset);
extern unsigned char* g_curWorld; extern int **g_objTableA, **g_objTableB, **g_typeTable; extern int* g_theTypeCount; extern short *g_theP24, *g_p049;
extern HMODULE g_dreamseekerModuleVar, g_byondcoreModule;
extern unsigned char** g_gameObjOn;
extern void *g_lastOrigA;
extern bool (*orig_loadMapHook)(int, int, int, int);
extern int (__thiscall* orig_wndMsg)(void*, int, int, int);

