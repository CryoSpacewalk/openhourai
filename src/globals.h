// Shared types, global extern declarations, and forward declarations for hourai.dll.
#pragma once

struct ClickEvent;
struct ColorFx;
struct ColorMatrix;
struct Hotkey;
struct AppConsole;
struct Config;
struct RollingAvg;

using ClickFn     = int (__fastcall*)(int, int, ClickEvent*);

// ---- core globals (defined in objects_offsets.inl / config_impl.inl / input_dx9.inl / state_globals.inl) ----
extern HMODULE g_hostModulePtr;
extern HMODULE g_byondcoreModule;
extern unsigned char*  g_mapWorld;
extern int**           g_objTableA;
extern int**           g_objTableB;
extern int**           g_typeTable;
extern int*            g_typeEntryCount;
extern short*          g_selfX;
extern short*          g_playerTileY;
extern unsigned char** g_gameObjectRef;

extern void* g_getByondVersion;
extern void* oIsByondMemberCmd;
extern void (*getPlayerCid)();
using GetPlayerCidFn = void (__stdcall*)(long long*);
inline void ReadPlayerCid(long long* out) { reinterpret_cast<GetPlayerCidFn>(getPlayerCid)(out); }
extern void* g_stubTargetFunc;

extern std::string g_captureKeyName;
extern std::unordered_map<std::string, Hotkey*> gHotkeyMap;
extern std::vector<Hotkey*> g_bHotkeyList;
extern std::vector<Wrapper*> g_curMobs;
extern std::vector<Wrapper*> gAllObjs;
extern std::vector<Wrapper*> g_objsFlag;
extern std::vector<Wrapper*> gPlanes;
extern std::vector<unsigned long long> g_friends;
extern std::string g_unusedString;
extern ColorFx* g_colAimbot;
extern ColorFx* g_highlightFriend;
extern ColorFx* gSelectedFxTint;
extern ColorMatrix* g_darkMatrixPtr;

extern Config g_config;
extern long long g_freeCountTotal;
extern long long g_trackedWrappersLive;

extern bool g_recordingKey;
extern bool g_cheatEnabled;
extern bool g_enableSpoof;
extern bool g_uiAutoStart;
extern bool g_didRedirect;
extern bool g_haveCursor;
extern char g_activeHashStr[0x21];
extern signed char g_sightState;
extern ClickRef g_lastClick;
extern short g_clickedXCoord, g_recentClickYCell;
extern unsigned g_lastSelKind, g_lastSelId;
extern void* g_clientWindowMain;
extern int* g_gameClientPtr;
extern char g_cachedHashHex[0x21];

extern bool g_aliveOnly;
extern bool g_safeguard;
extern bool gMobSortActive;
extern bool g_autoAim;
extern int  g_redirectRadius;
extern bool g_hlAimbotEnabled;
extern bool g_autoClickMode;
extern int  g_clickDelayMs;
extern bool g_holdPrimaryEnabled;
extern bool g_needTarget;
extern bool g_holdSideMouseReq;
extern bool g_targetSelectEnabled;
extern bool g_altLmbSelectEnabled;
extern bool g_fullBright;
extern BYTE g_storedLightByte;
extern bool g_disableCloak;
extern bool g_showMobListPanel;
extern bool g_showHelpOpen;
extern bool g_hotkeyEditorUi;
extern bool g_hlFriends;
extern float g_fontScale;

extern unsigned int g_cidTableWide[256];
extern unsigned short g_cidTable16[256];
extern unsigned long savedCidTarget;
extern unsigned long g_savedCid;

// ---- forward declarations ----
void DrawConsole(bool* open);
void DrawMainMenu();
void FramePass();
void BuildFrameObjects();
void LoadConfig();
void SightToggle();
bool IsFriend(int kind, int id);
bool RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt);
unsigned long long PickAimbotTarget(unsigned long long exempt);

const char* __fastcall KeyName(UINT vk);
bool __fastcall RunHotkey(const Hotkey& h);
LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK KeyboardHook(int code, WPARAM wp, LPARAM lp);
LRESULT CALLBACK MouseHook(int code, WPARAM wp, LPARAM lp);
int ForwardToImGui(int nCode, unsigned msg, void* data, char isMouse);
DWORD UiThread(LPVOID);

uintptr_t PatternScan(const char* module, const char* pattern, short offset);

int  __stdcall  hkIsByondMember(int);
char __fastcall hkGenMouseMove(int, int, ClickEvent*);
char __fastcall hkGenMouseOver(int, int, ClickEvent*);
int  __fastcall hkGenMouseDown(int, int, ClickEvent*);
int  __fastcall hkGenMouseUp(int, int, ClickEvent*);
int  __fastcall hkGenClick(int, int, ClickEvent*);
