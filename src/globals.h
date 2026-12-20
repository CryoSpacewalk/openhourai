// Shared types, global extern declarations, and forward declarations for hourai.dll.
#pragma once

struct ClickEvent;
struct ColorFx;
struct ColorMatrix;
struct Hotkey;
struct AppConsole;
struct Config;
struct RollingAvg;

using ClickFn     = int (__fastcall*)(void*, void*, ClickEvent*);

// ---- core globals (defined in objects_offsets.inl / config_impl.inl / input_dx9.inl / state_globals.inl) ----
extern HMODULE g_hostModulePtr;
extern HMODULE g_byondcoreModule;
extern ByondWorld*     g_mapWorld;
extern ByondObjRec***  g_objTableA;
extern ByondObjRec***  g_objTableB;
extern ByondTypeRec*** g_typeTable;
extern int*            g_typeEntryCount;
extern short*          g_selfX;
extern short*          g_playerTileY;
extern ByondGameObj** g_gameObjectRef;

extern long (__thiscall* g_getByondVersion)(void*);
extern int (__stdcall* oIsByondMemberCmd)(int);
extern void (__stdcall* g_pGetDefaultStatCid)(long long*);
inline void ReadPlayerCid(long long* out) { g_pGetDefaultStatCid(out); }
extern void* oBlocked;

extern std::string g_captureKeyName;
extern std::unordered_map<std::string, Hotkey*> g_hotkeyLookup;
extern std::vector<Hotkey*> g_allHotkeys;
extern std::vector<Wrapper*> g_curMobs;
extern std::vector<Wrapper*> g_wrappers;
extern std::vector<Wrapper*> g_curObjVec;
extern std::vector<Wrapper*> g_framePlanes;
extern std::vector<unsigned long long> g_friends;
extern std::string g_unusedString;
extern ColorFx* g_colAimbot;
extern ColorFx* g_highlightFriend;
extern ColorFx* g_selectHighlightTint;
extern ColorMatrix* g_darkMatrixPtr;

extern Config g_config;
extern long long g_effectsCreated;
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
extern ClickRef g_selected;
extern void* g_clientWindowMain;
extern ByondClientView* g_gameClientPtr;
extern char g_cachedHashHex[0x21];

extern bool g_aliveOnly;
extern bool g_safeguard;
extern bool g_sortMobsByIdFlag;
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
extern const unsigned short g_cidTable16[256];
extern unsigned long g_spoofTargetCidCfg;
extern unsigned long g_savedCid;

// ---- forward declarations ----
void DrawConsole(bool* open);
void DrawMainMenu();
void FramePass();
void BuildFrameObjects();
void LoadConfig();
void SightToggle();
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
char __fastcall hkGenMouseMove(void*, void*, ClickEvent*);
char __fastcall hkGenMouseOver(void*, void*, ClickEvent*);
int  __fastcall hkGenMouseDown(void*, void*, ClickEvent*);
int  __fastcall hkGenMouseUp(void*, void*, ClickEvent*);
int  __fastcall hkGenClick(void*, void*, ClickEvent*);
