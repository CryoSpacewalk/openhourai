// BYOND / DreamSeeker Detours hooks.

int __stdcall hkIsByondMember(int) { return 1; }

char __fastcall hkGenMouseMove(int ec, int ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return origMouseMoveCmd(ec, ed, e);
}

char __fastcall hkGenMouseOver(int ec, int ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return oEnterTileTarget(ec, ed, e);
}

int __fastcall hkGenMouseDown(int ec, int ed, ClickEvent* e) {
    ByondClickParams* c = AsClick(e);
    if (g_targetSelectEnabled) {
        bool hit;
        if (g_altLmbSelectEnabled) hit = !(c->mods & 0x1c) && (c->mods & 0x20);
        else hit = !(c->mods & 0x38) && (c->mods & 0x04);
        if (hit) {
            ObjRef sel;
            if ((char)c->kind != 1) {
                if (!(g_lastSelId | g_lastSelKind)) goto pass;
                sel = ObjRef{};
            } else {
                long long me = 0;
                ReadPlayerCid(&me);
                if ((unsigned long long)me >> 32 == AsCidU64(c) >> 32) goto pass;
                sel = AsObjRef(c);
            }
            AsObjRefMut(&g_lastSelKind) = sel;
            g_didRedirect = true; return 0;
        }
    }
pass:
    if (g_autoAim && (!g_holdSideMouseReq || g_mouse45Held) && c->x != -1 && c->y != -1) {
        g_didRedirect = RedirectClick(c->x, c->y, false, c->mods, AsCidU64(c));
        if (g_didRedirect) return 0;
    }
    short x = c->x, y = c->y; ObjRef r = AsObjRef(c);
    g_didRedirect = false;
    g_clickedXCoord = x; g_recentClickYCell = y; AsObjRefMut(&g_lastClick) = r;
    if (x != -1 && y != -1) g_haveCursor = true;
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oGenMouseDownFn(ec, ed, e);
}

int __fastcall hkGenMouseUp(int ec, int ed, ClickEvent* e) {
    g_haveCursor = false;
    if (g_didRedirect) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oGenMouseUp(ec, ed, e);
}

int __fastcall hkGenClick(int ec, int ed, ClickEvent* e) {
    if (g_didRedirect) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return oMouseClick(ec, ed, e);
}

bool hk_loadMap(int a, int b, int c, int d) {
    bool r = orig_loadMapHook(a, b, c, d);
    if ((char)d == 1 && b != 0) FramePass();
    return r;
}

char* hk_getIdString(void* a) {
    char* d = oGetIdStringCmd(a);
    if (g_enableSpoof) strncpy_s(d, 0x21, g_activeHashStr, 0x21);
    return d;
}

int hk_stub() { return 0; }

int __fastcall hk_wndMsg(void* self, void* edx, int msg, int a, int b) {
    int r = orig_wndMsg(self, msg, a, b);
    if (msg == 1000 && g_uiAutoStart) {
        g_gameClientPtr = (int*)self;
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)UiThread, nullptr, 0, nullptr);
    }
    return r;
}

