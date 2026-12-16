// ---- 1000b380 / 1000b410: pass-through with safeguard (return 0x00/0x.. like a refused click) -------------
// LAB_1000b370 (round 84: placed here, as in the original): the build-member hook, always 1
int __stdcall hk_small(int) { return 1; }

char __fastcall hk_c1c4(int ec, int ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return mOrig_c1c4(ec, ed, e);
}

char __fastcall hk_bf78(int ec, int ed, ClickEvent* e) {
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks())
        return 0;
    return orig_bf78_7(ec, ed, e);
}

// ---- 1000b4a0: the main click hook ------------------------------------------------------------------------
int __fastcall hk_bf0c(int ec, int ed, ClickEvent* e) {
    // Round 75: rewritten from the bytes. Fields are read at each use (no cached flags / x / y); a click on a mob
    // asks the game for the local player's Cid (DAT_1005bf18, __stdcall, zeroed 8-byte slot) so you cannot select
    // yourself; select and clear share one 8-byte store; the safeguard gets the last click as an 8-byte ObjRef.
    ByondClickParams* c = AsClick(e);
    if (g_bTargetSelect) {                                    // selection by mouse
        bool hit;
        if (g_bAltLmbSelect) hit = !(c->mods & 0x1c) && (c->mods & 0x20);
        else hit = !(c->mods & 0x38) && (c->mods & 0x04);
        if (hit) {
            ObjRef sel;
            if ((char)c->kind != 1) {
                if (!(g_lastSelId | g_lastSelKind)) goto pass;
                sel = ObjRef{};
            } else {                                           // clicked on a mob
                long long me = 0;
                reinterpret_cast<void (__stdcall*)(long long*)>(g_getPlayerXY1)(&me);
                if (!((unsigned long long)me >> 32 != *(unsigned long long*)c >> 32)) goto pass;
                sel = *(ObjRef*)c;
            }
            *(ObjRef*)&g_lastSelKind = sel;
            g_pClickRedirected = true; return 0;
        }
    }
pass:
    if (g_aimbot5 && (!g_holdMouse45Flag || g_mouse45Held) && c->x != -1 && c->y != -1) {
        g_pClickRedirected = RedirectClick(c->x, c->y, false, c->mods, *(uint64_t*)c);
        if (g_pClickRedirected) return 0;                     // the redirected click replaces this one
    }
    short x = c->x, y = c->y; ObjRef r = *(ObjRef*)c;
    g_pClickRedirected = false;
    g_lastX_ = x; g_lastYOn = y; *(ObjRef*)&g_lastKind0 = r;
    if (x != -1 && y != -1) g_haveCursor = true;
    if (g_safeguard && SafeguardBlocks()) return 0;
    return curOrig_bf0c(ec, ed, e);
}

// ---- 1000b620 / 1000b6c0: later stages of a click; dropped when the aimbot already redirected it --------
int __fastcall hk_bf08(int ec, int ed, ClickEvent* e) {
    g_haveCursor = false;
    if (g_pClickRedirected) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return g_orig_bf08(ec, ed, e);
}

int __fastcall hk_bf64(int ec, int ed, ClickEvent* e) {
    if (g_pClickRedirected) return 0;
    RememberClick(e);
    if (g_safeguard && SafeguardBlocks()) return 0;
    return sOrig_bf64(ec, ed, e);
}

// orig_loadMapHook (DAT_1005bf20) is defined and startup-initialized in console.cpp (byondcore + 0x2e2b0).
bool hk_loadMap(int a, int b, int c, int d) {   // FUN_1000b750: after the original runs, rebuild lighting-plane state
    bool r = orig_loadMapHook(a, b, c, d);
    if ((char)d == 1 && b != 0) FramePass();
    return r;
}

// round 92 (internal linkage, console_globals.inc): extern char* (*gOrig_getIdString)(void*); // DAT_1005bef8 (initialized after g_console)
char* hk_getIdString(void* a) {        // FUN_1000b790: returns the game's 32-char identifier, overridden by the config value
    char* d = gOrig_getIdString(a);
    if (bSpoofEnabled) strncpy_s(d, 0x21, g_curSpoofHash, 0x21);
    return d;
}

int hk_stub() { return 0; }            // FUN_1000b7d0: replaces a dreamseeker.exe function with "return 0"

int __fastcall hk_wndMsg(void* self, void* edx, int msg, int a, int b) {
    int r = orig_wndMsg(self, msg, a, b);
    if (msg == 1000 && g_uiAutoStart) {
        g_theGameClientObj = (int*)self;
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)UiThread, nullptr, 0, nullptr);
    }
    return r;
}

