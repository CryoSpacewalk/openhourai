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

namespace {

bool PickSelection(ByondClickParams* c, ClickRef& sel) {
    if (static_cast<char>(c->cid.kind) != 1) {
        if (!(g_selected.id | g_selected.kind)) return false;
        sel = ClickRef{};
    } else {
        long long me = 0;
        ReadPlayerCid(&me);
        if ((static_cast<unsigned long long>(me) >> 32) == (c->cid.CidU64() >> 32)) return false;
        sel = c->cid;
    }
    return true;
}

int __stdcall hkIsByondMember(int) { return 1; }

char __fastcall hkGenMouseMove(void* ec, void* ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return static_cast<char>(oMouseMovedCommand(ec, ed, e));
}

char __fastcall hkGenMouseOver(void* ec, void* ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return static_cast<char>(oOnHoverFunc(ec, ed, e));
}

int __fastcall hkGenMouseDown(void* ec, void* ed, ClickEvent* e) {
    ByondClickParams* c = AsClick(e);
    if (g_targetSelectEnabled) {
        const bool hit = g_altLmbSelectEnabled
                             ? (!(c->mods & 0x1c) && (c->mods & 0x20))
                             : (!(c->mods & 0x38) && (c->mods & 0x04));
        if (hit) {
            ClickRef sel{};
            if (PickSelection(c, sel)) {
                g_selected = sel;
                g_didRedirect = true;
                return 0;
            }
        }
    }
    if (g_autoAim && (!g_holdSideMouseReq || g_mouse45Held) && c->x != -1 && c->y != -1) {
        g_didRedirect = RedirectClick(c->x, c->y, false, c->mods, c->cid.CidU64());
        if (g_didRedirect) return 0;
    }

    g_didRedirect = false;
    g_clickedXCoord = c->x;
    g_recentClickYCell = c->y;
    g_lastClick = c->cid;
    if (c->x != -1 && c->y != -1) g_haveCursor = true;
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
    const bool r = oLoadMap(a, b, c, d);
    if (static_cast<char>(d) == 1 && b != 0) FramePass();
    return r;
}

char* hkMd5(const char* a) {
    char* d = oMd5HexFunc(a);
    if (g_enableSpoof) strncpy_s(d, 0x21, g_activeHashStr, 0x21);
    return d;
}

int hkNoOp() { return 0; }

int __fastcall hkWndMsg(void* self, void* /*edx*/, int msg, int a, int b) {
    const int r = oClientWndMsg(self, msg, a, b);
    if (msg == 1000 && g_uiAutoStart) {
        g_gameClientPtr = static_cast<ByondClientView*>(self);
        CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(UiThread), nullptr, 0, nullptr);
    }
    return r;
}

} // namespace

void InstallByondHooks(bool offsetsValid) {
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(reinterpret_cast<PVOID*>(&oIsByondMemberCmd), reinterpret_cast<PVOID>(hkIsByondMember));
    DetourAttach(reinterpret_cast<PVOID*>(&oMd5HexFunc), reinterpret_cast<PVOID>(hkMd5));
    if (offsetsValid) {
        DetourAttach(reinterpret_cast<PVOID*>(&oBlocked), reinterpret_cast<PVOID>(hkNoOp));
        if (g_cheatEnabled) {
            DetourAttach(reinterpret_cast<PVOID*>(&oMouseMovedCommand), reinterpret_cast<PVOID>(hkGenMouseMove));
            DetourAttach(reinterpret_cast<PVOID*>(&oOnHoverFunc), reinterpret_cast<PVOID>(hkGenMouseOver));
            DetourAttach(reinterpret_cast<PVOID*>(&oGenMouseDownCommand), reinterpret_cast<PVOID>(hkGenMouseDown));
            DetourAttach(reinterpret_cast<PVOID*>(&oGenMouseUp), reinterpret_cast<PVOID>(hkGenMouseUp));
            DetourAttach(reinterpret_cast<PVOID*>(&oGenClickCommand), reinterpret_cast<PVOID>(hkGenClick));
            DetourAttach(reinterpret_cast<PVOID*>(&oLoadMap), reinterpret_cast<PVOID>(hkLoadMap));
            DetourAttach(reinterpret_cast<PVOID*>(&oClientWndMsg), reinterpret_cast<PVOID>(hkWndMsg));
        }
    }
    DetourTransactionCommit();
}
