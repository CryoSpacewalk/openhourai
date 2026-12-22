// Shared runtime feature flags, world caches, highlight effects, and CID tables.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <map>
#include <string>
#include <vector>

#include "byond/byond_types.h"
#include "byond/wrapper.h"

extern bool          g_cheatEnabled;
extern bool          g_enableSpoof;
extern bool          g_uiAutoStart;
extern bool          g_didRedirect;
extern bool          g_haveCursor;
extern char          g_activeHashStr[0x21];
extern signed char   g_sightState;
extern ClickRef      g_lastClick;
extern short         g_clickedXCoord;
extern short         g_recentClickYCell;
extern ClickRef      g_selected;
extern void*         g_clientWindowMain;
extern ByondClientView* g_gameClientPtr;
extern char          g_cachedHashHex[0x21];
extern unsigned long g_spoofTargetCidCfg;
extern unsigned long g_savedCid;
extern unsigned long long g_nextClickBase;

extern bool  g_aliveOnly;
extern bool  g_safeguard;
extern bool  g_sortMobsByIdFlag;
extern bool  g_autoAim;
extern int   g_redirectRadius;
extern bool  g_hlAimbotEnabled;
extern bool  g_autoClickMode;
extern int   g_clickDelayMs;
extern bool  g_holdPrimaryEnabled;
extern bool  g_needTarget;
extern bool  g_holdSideMouseReq;
extern bool  g_targetSelectEnabled;
extern bool  g_altLmbSelectEnabled;
extern bool  g_fullBright;
extern BYTE  g_storedLightByte;
extern bool  g_disableCloak;
extern bool  g_showMobListPanel;
extern bool  g_showHelpOpen;
extern bool  g_hotkeyEditorUi;
extern bool  g_hlFriends;
extern float g_fontScale;

extern std::vector<Wrapper*>                          g_curMobs;
extern std::vector<Wrapper*>                          g_wrappers;
extern std::vector<Wrapper*>                          g_curObjVec;
extern std::vector<Wrapper*>                          g_framePlanes;
extern std::map<int, std::map<int, std::vector<Wrapper*>>> g_spatialGrid;
extern std::vector<unsigned long long>                g_friends;

extern long long    g_effectsCreated;
extern ColorFx*     g_colAimbot;
extern ColorFx*     g_highlightFriend;
extern ColorFx*     g_selectHighlightTint;
extern ColorMatrix* g_darkMatrixPtr;

extern unsigned int         g_cidTableWide[256];
extern const unsigned short g_cidTable16[256];

extern std::string              g_unusedString;
extern std::vector<std::string> g_strings;

void SightToggle();
