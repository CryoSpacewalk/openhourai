#include "hooks/hooks.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <detours.h>

#include <cstring>

#include "byond/byond_types.h"
#include "byond/offsets.h"
#include "features/aimbot.h"
#include "features/state.h"
#include "ui/overlay.h"

// BYOND / DreamSeeker Detours hooks.

int __stdcall hkIsByondMember(int) { return 1; }

char __fastcall hkGenMouseMove(void* ec, void* ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return oMouseMovedCommand(ec, ed, e);
}

char __fastcall hkGenMouseOver(void* ec, void* ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return oOnHoverFunc(ec, ed, e);
}

// New selection for a select-click on c; false when the click would not change it.
static bool PickSelection(ByondClickParams* c, ClickRef& sel) {
    if ((char)c->cid.kind != 1) {
        if (!(g_selected.id | g_selected.kind)) return false;
        sel = ClickRef{};
    } else {
        long long me = 0;
        ReadPlayerCid(&me);
        if ((unsigned long long)me >> 32 == c->cid.CidU64() >> 32) return false;
        sel = c->cid;
    }
    return true;
}

int __fastcall hkGenMouseDown(void* ec, void* ed, ClickEvent* e) {
    ByondClickParams* c = AsClick(e);
    if (g_targetSelectEnabled) {
        bool hit;
        if (g_altLmbSelectEnabled) hit = !(c->mods & 0x1c) && (c->mods & 0x20);
        else hit = !(c->mods & 0x38) && (c->mods & 0x04);
        if (hit) {
            ClickRef sel;
            if (PickSelection(c, sel)) {
                g_selected = sel;
                g_didRedirect = true; return 0;
            }
        }
    }
    if (g_autoAim && (!g_holdSideMouseReq || g_mouse45Held) && c->x != -1 && c->y != -1) {
        g_didRedirect = RedirectClick(c->x, c->y, false, c->mods, c->cid.CidU64());
        if (g_didRedirect) return 0;
    }
    short x = c->x, y = c->y; ClickRef r = c->cid;
    g_didRedirect = false;
    g_clickedXCoord = x; g_recentClickYCell = y; g_lastClick = r;
    if (x != -1 && y != -1) g_haveCursor = true;
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oGenMouseDownCommand(ec, ed, e);
}

int __fastcall hkGenMouseUp(void* ec, void* ed, ClickEvent* e) {
    g_haveCursor = false;
    if (g_didRedirect) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oGenMouseUp(ec, ed, e);
}

int __fastcall hkGenClick(void* ec, void* ed, ClickEvent* e) {
    if (g_didRedirect) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oGenClickCommand(ec, ed, e);
}

bool hkLoadMap(int a, int b, int c, int d) {
    bool r = oLoadMap(a, b, c, d);
    if ((char)d == 1 && b != 0) FramePass();
    return r;
}

char* hkMd5(const char* a) {
    char* d = oMd5HexFunc(a);
    if (g_enableSpoof) strncpy_s(d, 0x21, g_activeHashStr, 0x21);
    return d;
}

int hkNoOp() { return 0; }

int __fastcall hkWndMsg(void* self, void* edx, int msg, int a, int b) {
    int r = oClientWndMsg(self, msg, a, b);
    if (msg == 1000 && g_uiAutoStart) {
        g_gameClientPtr = (ByondClientView*)self;
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)UiThread, nullptr, 0, nullptr);
    }
    return r;
}

void InstallByondHooks(bool ok) {
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach((PVOID*)&oIsByondMemberCmd, (PVOID)hkIsByondMember);
    DetourAttach((PVOID*)&oMd5HexFunc, (PVOID)hkMd5);
    if (ok) {
        DetourAttach((PVOID*)&oBlocked, (PVOID)hkNoOp);
        if (g_cheatEnabled) {
            DetourAttach((PVOID*)&oMouseMovedCommand, (PVOID)hkGenMouseMove);
            DetourAttach((PVOID*)&oOnHoverFunc, (PVOID)hkGenMouseOver);
            DetourAttach((PVOID*)&oGenMouseDownCommand, (PVOID)hkGenMouseDown);
            DetourAttach((PVOID*)&oGenMouseUp, (PVOID)hkGenMouseUp);
            DetourAttach((PVOID*)&oGenClickCommand, (PVOID)hkGenClick);
            DetourAttach((PVOID*)&oLoadMap, (PVOID)hkLoadMap);
            DetourAttach((PVOID*)&oClientWndMsg, (PVOID)hkWndMsg);
        }
    }
    DetourTransactionCommit();
}
