// BYOND / DreamSeeker module handles, resolved runtime globals, exports, and object helpers.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <vector>

#include "byond/byond_types.h"
#include "byond/wrapper.h"

extern HMODULE         g_hostModulePtr;
extern HMODULE         g_byondcoreModule;
extern ByondWorld*     g_mapWorld;
extern ByondObjRec***  g_objTableA;
extern ByondObjRec***  g_objTableB;
extern ByondTypeRec*** g_typeTable;
extern int*            g_typeEntryCount;
extern short*          g_selfX;
extern short*          g_playerTileY;
extern ByondGameObj**  g_gameObjectRef;

extern long(__thiscall* g_getByondVersion)(void*);
extern long(__thiscall* oReadBuildFn)(void*);
extern int(__stdcall* oIsByondMemberCmd)(int);
extern void(__stdcall* g_pGetDefaultStatCid)(long long*);
extern NameFn g_cidToName;
extern char* (*oMd5HexFunc)(const char*);
extern ClickFn oMouseMovedCommand;
extern ClickFn oOnHoverFunc;
extern ClickFn oGenClickCommand;
extern ClickFn oGenMouseDownCommand;
extern ClickFn oGenMouseUp;
extern void* oBlocked;
extern bool (*oLoadMap)(int, int, int, int);
extern int(__thiscall* oClientWndMsg)(void*, int, int, int);

inline void ReadPlayerCid(long long* out) { g_pGetDefaultStatCid(out); }

bool FindOffsets();

ByondTypeRec* TypeRecord(int idx);
ByondTypeRec* LookupObject(Cid r);
const char*   ObjectName(Wrapper* e);
bool          NameHas(Wrapper* e, const char* s);
bool          NameIs(Wrapper* e, const char* s);
const char*   NameFind(Wrapper* e, const char* s);
bool          IsLightingPlaneName(Wrapper* e);

std::vector<Wrapper*> BuildPlanes();
