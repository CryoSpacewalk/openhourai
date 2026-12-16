// "Safeguard": a target is refused when the type record's byte at +0x38 (as signed char) is greater than the
// byte at gameObj+0x222. Used by every hook below.
static bool SafeguardBlocks() {   // round 168: no __forceinline needed (LTCG inlines it at every site; same SHA)
    // Round 75: the original pushes the last click's two full dwords (no byte truncation of kind) and compares
    // type > game (cmp type, game; jle pass).
    // Round 177: the global is read into a named local here (not passed in by the caller). c2's NColor gives the
    // click's kind and id equal priority and breaks the tie by candidate creation order; this local's syms survive
    // copy coalescing (NColSubsumption keeps the non-temp side) and are created id-first (the LookupObject argument
    // is pushed id first), so id is coloured first: the original's kind/id registers in all five click hooks.
    ObjRef r = *(ObjRef*)&g_lastKind0;
    int* t = LookupObject(r);     // out of line (noinline), as in the original
    return t && (int)AsTypeRec(t)->safeguardLevel > (int)AsGameObj(*g_gameObjOn)->safeguardLimit;
}

static void RememberClick(ClickEvent* e) {                 // common prologue of b380/b410/b620/b6c0
    // Round 177: x, y, then the 8-byte click reference (the order hk_bf0c stores them; the original's c1c4/bf78 store
    // kind after y, with kind's load scheduled first).
    ByondClickParams* c = AsClick(e);
    g_lastX_ = c->x; g_lastYOn = c->y; g_lastKind0 = *(ClickRef*)c;
}

bool IsFriend(int kind, int id) {
    return std::any_of(g_friends.begin(), g_friends.end(), [=](unsigned long long v) {
        const Pt p{(int)(unsigned)v, (int)(unsigned)(v >> 32)};
        return p.a == kind && p.b == id;
    });
}

// FUN_10009960 (60 B, out of line, cdecl): the safeguard's "allowed" test, shared by RedirectClick, PickAimbotTarget and
// DrawMainMenu (one function in the original; round 54). Allowed when the safeguard is off, the type is unknown, or the type's
// signed byte +0x38 is <= the player's byte +0x222.
__declspec(noinline) bool SafeguardAllows(ObjRef r) {
    if (g_safeguard) {
        int* t = LookupObject(r);
        if (t) return AsTypeRec(t)->safeguardLevel <= (int)AsGameObj(*g_gameObjOn)->safeguardLimit;
    }
    return true;
}

// FUN_100099a0 (1746 B, one function in the original: the grid walk, candidate vector, sort and click replay are all inlined).
// Finds the nearest eligible mob around (x, y) and replays the game's five click stages on it with a synthetic click.
bool RedirectClick(int x, int y, bool timed, unsigned char mods, unsigned long long exempt) {
    if (x == -1 || y == -1) return false;
    if ((char)exempt != 1) exempt = 0;
    if (g_needTarget && !(g_lastSelId | g_lastSelKind)) return false;     // original: (!needTarget) || (sel != 0)
    long long player = 0;   // round 75: one 8-byte slot, reused for the sign-extended high dword (original frame)
    reinterpret_cast<void (__stdcall*)(long long*)>(g_getPlayerXY1)(&player);   // callee pops (thiscall member, hidden return slot)
    player >>= 32;
    long long now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    if (!((long long)bLastRedirectTick < now - g_clickDelayMs) && timed) return false;
    std::vector<std::pair<int, Wrapper*>> cands;   // round 65: pair, sorted by its C++20 operator<=>
    for (int i = -g_redirectRadius; i < g_redirectRadius + 1; i++) {
        for (int j = -g_redirectRadius; j < g_redirectRadius + 1; j++) {
            // round 134 (both builds closer): a reference loop variable keeps w in esi and disp in edi (as both builds)
            // round 169: the column map bound to a reference first (frame 0xb8 -> 0xb0, StackPack slots unchanged)
            auto& col = g_grid_3[x + i];
            for (Wrapper* const& w : col[y + j]) {
                int dx = std::abs((short)(!w->disp ? 0 : AsDisplay(w->disp)->x) - x);
                int dy = std::abs((short)(!w->disp ? 0 : AsDisplay(w->disp)->y) - y);
                // round 134: the id as the 64-bit reference shifted right (both builds: two id loads and `sar edx,1Fh`, no cdq)
                if ((char)w->kind == 1 && (*reinterpret_cast<const long long*>(w) >> 32) != player &&
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    // round 169: one 64-bit compare of the wrapper's (kind, id) with exempt (the split form left a dead 8-byte
                    // SSA slot in c2's StackPack: frame 0xb0 vs 0xa8); RedirectClick byte-identical
                    if (exempt != 0 && *reinterpret_cast<const unsigned long long*>(w) == exempt)
                        score = dy + dx;
                    cands.push_back({score, w});
                }
            }
        }
    }
    std::sort(cands.begin(), cands.end());   // three-way compare: score (signed), then the pointer
    for (auto c : cands) {   // round 169: by value (with col: every slot as the original; RedirectClick 6 hunks -> 1)
        Wrapper* w = c.second;
        // round 134: the selection on the left of each compare (both builds: `cmp reg,[esi]`)
        if (!((g_lastSelId | g_lastSelKind) == 0 || (g_lastSelKind == (unsigned)w->kind && g_lastSelId == (unsigned)w->id))) continue;
        if (std::find(g_friends.begin(), g_friends.end(), *reinterpret_cast<const unsigned long long*>(w)) != g_friends.end()) continue;
        if (g_safeguard) {
            int* t = LookupObject(w->ref);
            if (t && !(AsTypeRec(t)->safeguardFlags & 0x30) == 0) continue;
            if (t && !(AsTypeRec(t)->minHealthLevel >= 10 && SafeguardAllows(w->ref))) continue;
        }
        ClickRec ev;
        // Round 118: kind/id read before the rand() calls; ex/ey unsigned-short reads, null branch first; z34..z40 and b17
        // stored where the original stores them.
        int kind = w->kind, id = w->id;
        short ey = !w->disp ? 0 : (unsigned short)AsDisplay(w->disp)->y;
        short ex = !w->disp ? 0 : (unsigned short)AsDisplay(w->disp)->x;
        short r1 = (short)(std::rand() % 9) + 12;
        short r2 = (short)(std::rand() % 9) + 12;
        ev.kind = kind; ev.id = id; ev.f8 = 3; ev.mx = ex; ev.my = ey; ev.f10 = 1;
        ev.mods = 0; ev.b15 = 0; ev.stage = 0; ev.b17 = 0;
        ev.window = "mapwindow.map"; ev.f1c = 0;
        ev.s20 = ex; ev.s22 = ey; ev.s24 = r1; ev.s26 = r2; ev.s28 = r1; ev.s2a = r2;
        ev.s2c = (short)(ex - *g_theP24 + 8); ev.s2e = (short)(ey - *g_p049 + 8); ev.s30 = r1; ev.s32 = r2; ev.z34 = 0; ev.z38 = 0; ev.z3c = 0; ev.z40 = 0;
        // round 92: the replays pass the game object in ecx and 0 in edx (orig 0x10009f80: mov ecx,[1005BF74h]; xor edx,edx)
        auto* e = reinterpret_cast<ClickEvent*>(&ev);
        mOrig_c1c4((int)g_gameObjOn, 0, e);
        orig_bf78_7((int)g_gameObjOn, 0, e);
        ev.mods = mods; ev.b15 = 0; ev.stage = 2; ev.b17 = 0;
        curOrig_bf0c((int)g_gameObjOn, 0, e);
        ev.mx = 0; ev.my = 0; ev.f8 = 0; ev.f10 = 0x10001; ev.stage = 1;
        g_orig_bf08((int)g_gameObjOn, 0, e);
        ev.stage = 3;
        sOrig_bf64((int)g_gameObjOn, 0, e);
        bLastRedirectTick = (unsigned long long)now;
        return true;
    }
    return false;
}

// FUN_1000a080 (1319 B, one function): the same cell-square search as RedirectClick but read-only. Starts from the last click
// position (short x/y, -1 = none); the last clicked object is the "exempt" bias target only when it was a mob (kind 1).
// Returns the chosen target as one 64-bit value (kind in the low dword, id in the high dword), or 0.
// Round 92: an unused 8-byte parameter (RedirectClick's `exempt`): the original's caller reserves it with `sub esp,8` /
// `add esp,8` around the call (0x1000af24) and the body never reads it.
unsigned long long PickAimbotTarget(unsigned long long last) {
    // Round 207: `last` IS the unused 8-byte parameter (round 92), overwritten here: as a parameter its home is never
    // packed with another element (c2 StackPack), which gives the original's own slot for the `last = 0` store and the
    // 0x68 frame (byte-identical with the three loop / compare forms below).
    // Round 118: last as one 64-bit value (as RedirectClick's exempt); offsets read at use, null branch first (short); the
    // result is the wrapper's own 8 bytes.
    last = *reinterpret_cast<const unsigned long long*>(&g_lastKind0);
    short y = g_lastYOn;   // round 148: y declared before x (DISTANCE -6; same loads)
    short x = g_lastX_;
    if ((short)x == -1 || (short)y == -1) return 0;
    if ((char)last != 1) last = 0;
    if (!(!g_needTarget || (g_lastSelId | g_lastSelKind))) return 0;
    long long player = 0;   // round 75: one 8-byte slot, reused for the sign-extended high dword (original frame)
    reinterpret_cast<void (__stdcall*)(long long*)>(g_getPlayerXY1)(&player);   // callee pops (thiscall member, hidden return slot)
    player >>= 32;
    std::vector<std::pair<int, Wrapper*>> cands;   // round 65: pair, sorted by its C++20 operator<=>
    for (int i = -g_redirectRadius; i < g_redirectRadius + 1; i++) {
        for (int j = -g_redirectRadius; j < g_redirectRadius + 1; j++) {
            for (Wrapper* w : g_grid_3[(short)x + i][(short)y + j]) {   // round 207: by value (4.7.1662 and 4.15)
                int dx = std::abs((short)(!w->disp ? 0 : AsDisplay(w->disp)->x) - (int)(short)x);
                int dy = std::abs((short)(!w->disp ? 0 : AsDisplay(w->disp)->y) - (int)(short)y);
                if ((char)w->kind == 1 && (*reinterpret_cast<const long long*>(w) >> 32) != player &&   // round 134: as RedirectClick
                    (!g_aliveOnly || (w->disp && HpInRange(w->disp)))) {
                    int score = dy + dx + 1;
                    // round 189/204: both halves compared as 64 bits (branch, not cmove; confirmed by 4.7.1662)
                    if (last != 0 && (unsigned long long)(unsigned)w->kind == (last & 0xffffffffu) && (unsigned long long)(unsigned)w->id == (last >> 32)) score = dy + dx;
                    cands.push_back({score, w});
                }
            }
        }
    }
    std::sort(cands.begin(), cands.end());   // three-way compare: score (signed), then the pointer
    for (auto c : cands) {   // round 169/204: by value, as RedirectClick
        Wrapper* w = c.second;
        if (!((g_lastSelId | g_lastSelKind) == 0 || (g_lastSelKind == (unsigned)w->kind && g_lastSelId == (unsigned)w->id))) continue;
        if (std::find(g_friends.begin(), g_friends.end(), *reinterpret_cast<const unsigned long long*>(w)) != g_friends.end()) continue;
        if (g_safeguard) {
            int* t = LookupObject(w->ref);
            if (t && !(AsTypeRec(t)->safeguardFlags & 0x30) == 0) continue;
            if (t && !(AsTypeRec(t)->minHealthLevel >= 10 && SafeguardAllows(w->ref))) continue;
        }
        return *reinterpret_cast<const unsigned long long*>(w);
    }
    return 0;
}

void BuildFrameObjects() {                              // FUN_1000a5b0
    unsigned nPlanesU = AsWorld(g_curWorld)->planeCount;
    g_curMobs.clear(); g_objsFlag.clear();                     // c22c = c228, c220 = c21c
    for (Wrapper* w : gPlanes) if (w) { --g_wrapperCount_2; delete w; }
    gPlanes.clear();
    // The original empties every cell vector of the per-cell index (in place) before destroying the tree.
    for (auto& col : g_grid_3) for (auto& cell : col.second) cell.second.clear();
    g_grid_3.clear();                                     // tree destroyed (FUN_10010b30), size reset
    for (Wrapper* w : gAllObjs) if (w) { --g_wrapperCount_2; delete w; }
    gAllObjs.clear();

    // 1. planes: the first nPlanes records, wrapped; built in a vector that is then move-assigned over gPlanes
    // Round 90: built by an immediately-invoked lambda that returns the vector by value (NRVO). The original's frame has
    // the NRVO "constructed" flag of that inlined return ([ebp-0x2c] = 0 in the prologue, 1 once the vector exists; the
    // slot is reused for poff later) and re-reads the plane count right there; a plain local + move did neither.
    gPlanes = [] {
    std::vector<Wrapper*> planes;
    short cnt = (short)AsWorld(g_curWorld)->planeCount;
    for (int i = 0, off = 0; i < cnt; i++, off += 0x36) {
        unsigned char* rec = (unsigned char*)AsWorld(g_curWorld)->records + off * 4;
        Wrapper* w = new Wrapper(rec);   // round 215: the constructor counts it
        planes.push_back(w);
    }
    return planes;
    }();

    // 2. objects: for every plane, the records in [first, last) of the same array
    std::unordered_set<unsigned long long> seen;        // key = (kind,id): FNV hash FUN_100122f0, find FUN_10012360
    // round 132 (two-version oracle, both builds closer): no explicit guard and no poff variable; the plane record as a
    // pointer (`plane + 0xae`): p is zeroed before the `np > 0` test and the compiler's offset induction variable after it.
    // round 215: p declared before np (the original stores p = 0 before np ahead of the loop test)
    for (int p = 0, np = (short)nPlanesU; p < np; p++) {
        ByondDisplayRec* plane = &AsWorld(g_curWorld)->records[p];
        short first = plane->firstObj;
        short last  = plane->lastObj;
        for (int i = first; i < last; i++) {
            Wrapper* w = new Wrapper((unsigned char*)&AsWorld(g_curWorld)->records[i]);   // round 215: the constructor counts it
            // round 224: original byte test reloaded from w->kind after Wrapper::SetRef(ObjRef).
            if (((char)w->kind == 1 || (char)w->kind == 2) && !w->typeRec) { --g_wrapperCount_2; delete w; continue; }  // dangling reference
            gAllObjs.push_back(w);
            if ((char)w->kind < 3) {
                if ((char)w->kind == 1) g_curMobs.push_back(w);
                else if ((char)w->kind == 2) g_objsFlag.push_back(w);
                unsigned long long key = *reinterpret_cast<unsigned long long*>(w);
                if (seen.insert(key).second) {   // round 117: a local key copy (the original hashes and finds through its address and fills the node from it); first sighting: index by cell
                    // round 224: Wrapper::GetX()/GetY() member getters (same idiom as Wrapper::GetAlpha()); replacing the
                    // local X/Y lambdas avoids synthetic closure locals that previously split `hash & _Mask` in seen.insert.
                    if (w->GetX() == -1 || w->GetY() == -1) continue;
                    g_grid_3[w->GetX()][w->GetY()].push_back(w);
                }
            }
        }
    }
    if (g_sortMobs_)                                     // FUN_100120a0 = std::sort (introsort, read in full)
        std::sort(g_curMobs.begin(), g_curMobs.end(), [](Wrapper* a, Wrapper* b) {   // {kind,id} as one int64 (round 65): id signed, then kind unsigned
            return *reinterpret_cast<long long*>(a) < *reinterpret_cast<long long*>(b);
        });
    // FUN_1000adc0: destroys `seen`
}

void FramePass() {                                   // FUN_1000ae50
    // steady_clock::now() is the out-of-line FUN_10002040 (three calls); the deltas are in ns, stored as microseconds.
    auto tStart = std::chrono::steady_clock::now();              // whole pass ("avg mmi")
    auto tBuild = std::chrono::steady_clock::now();
    BuildFrameObjects();
    auto tBuilt = std::chrono::steady_clock::now();
    s_stTimer.Add((double)(tBuilt - tBuild).count() / 1000.0);   // FUN_100485b0 (int64 -> double) / 1000.0, FUN_10002be0(&s_stTimer)
    uint64_t aimTarget = 0;
    if (g_curAutoclick && (!g_holdLmbVal || g_haveCursor) && (!g_needTarget || (g_lastSelId | g_lastSelKind)))
        RedirectClick(*g_theP24, *g_p049, true, 1, 0);
    if (g_aimbot5 && (!g_holdMouse45Flag || g_mouse45Held) && g_hlAimbotEnabled)
        aimTarget = PickAimbotTarget(0);

    if (fullbright || g_sightState != -1) {
        // pass 1: every plane whose name contains "Light Mask": clear a field (+0xa8 = [0x2a]) on its type record
        // Round 227 (M3 Phase 2): using NameHas() reduces pre-inline branch depth from 2 to 1, so LTCG naturally
        // inlines LookupObject(e->ref) here — retiring ?FramePass@@YAXXZ from inline_decisions.txt and deleting objects.h.
        for (Entry* e : gPlanes) {
            if (NameHas(e, "Light Mask"))
                if (int* t = LookupObject(e->ref)) AsTypeRec(t)->lightMaskField = 0;
        }
        // pass 2 (fullbright only): force lighting planes opaque-ish and the "LIGHTING" overlay to a fixed value
        if (fullbright) {
            for (Entry* e : gPlanes) {
                // empty name (strcmp with "" at 0x1004a6e6, inlined) + kind 2, or one of the lighting names, or exactly
                // "Lighting" (that last lookup is the out-of-line FUN_100034f0)
                bool lightingPlane =
                    (NameIs(e, "") && e->disp && AsDisplay(e->disp)->planeKind == 2) || IsLightingPlaneName(e);
                if (lightingPlane && e->disp) AsDisplay(e->disp)->alpha = 0x7f;          // alpha 127
                if (NameHas(e, "LIGHTING") && e->disp && AsDisplay(e->disp)->planeKind == 4)
                    AsDisplay(e->disp)->colorMatrix = g_lightingValue_;
            }
        }
    }

    bool anyHighlight = g_bUncloak || (g_lastSelId | g_lastSelKind) || aimTarget || g_hlFriends;  // round 183: `||` (the original tests lo|hi, then cmp g_hlFriends,al)
    if (anyHighlight) {
        // Round 110: m->disp is re-read for every test (the original reloads [esi+8] after each store), the uncloak test is
        // `<= 0x7f` (cmp 7Fh / ja) and the aimbot test is one 64-bit load of the entry's (kind, id), as the friends test.
        for (Entry* m : g_curMobs) {
            if (m->GetAlpha() <= 0x7f && g_bUncloak) m->SetAlpha(0x8c);                        // round 223: Wrapper::GetAlpha/SetAlpha -> m->disp in edx (FramePass byte-identical)
            if (g_lastSelKind == (unsigned)m->kind && g_lastSelId == (unsigned)m->id && m->disp)
                AsDisplay(m->disp)->colorFx = g_mColSelected;                                  // selected target
            if (*reinterpret_cast<const unsigned long long*>(m) == aimTarget && m->disp)
                AsDisplay(m->disp)->colorFx = g_colAimbot;                                     // aimbot candidate
            if (g_hlFriends && std::find(g_friends.begin(), g_friends.end(), *reinterpret_cast<const unsigned long long*>(m)) != g_friends.end() && m->disp)
                AsDisplay(m->disp)->colorFx = g_colFriendOn;                                   // friends
        }
    }
    auto tEnd = std::chrono::steady_clock::now();
    g_curMmiTimer.Add((double)(tEnd - tStart).count() / 1000.0);   // FUN_10002be0(&g_curMmiTimer, 0x1005c1a0)
}

